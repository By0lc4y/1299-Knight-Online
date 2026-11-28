using System;
using System.Collections.Generic;
using System.Drawing;
using System.Globalization;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    // "Droplar" sekmesi: moblarin parasini ve drop listelerini gosterir / duzenler.
    // Hicbir sey otomatik degismez; sadece KAYDET'e basinca, kontrol edilmis degerler yazilir.
    public class DropsTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);
        static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

        Db _db;
        DropDb _drops;
        readonly Dictionary<int, string> _names = new Dictionary<int, string>();

        MobRow _mob;
        DropTable _table;      // ekrandaki (duzenlenen) liste
        int _groupNum;         // asagida gosterilen esya grubu (0 = yok)
        int[] _group;          // ekrandaki grup icerigi
        bool _groupDirty, _dirty, _loading;

        TextBox tbMob, tbItem;
        ListView lvMobs;
        ListBox lbItems;
        Label lblMob, lblMoney, lblShared, lblGroup, lblInfo;
        NumericUpDown nMoney, nTable;
        DataGridView gSlots, gGroup;
        Button btnSave, btnCopy, btnRestore;

        // Sade gorunum: bu mobdan dusebilecek her esya tek listede (resim, ad, olum basina sans)
        public Func<int, Bitmap> IconOf = id => null;
        ListView lvSum;
        ImageList ilSum;
        NumericUpDown nSumChance;
        CheckBox chkAdvanced;
        Panel advPanel;
        Label lblSumInfo;
        readonly Dictionary<int, int[]> _groupCache = new Dictionary<int, int[]>();

        class SumEntry
        {
            public int Slot, ItemId, Count; // Count: grupta kac yuvada var (0 = dogrudan satir)
            public int Group;               // 0 = dogrudan esya
            public double Pct;
            public bool Produced;
        }

        public DropsTab() : base("  Droplar  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;
            Controls.Add(BuildDetail());
            Controls.Add(BuildMobList());
            Controls.Add(BuildTop());
            SetEnabled(false);
        }

        public void SetDb(Db db)
        {
            _db = db;
            _drops = db == null ? null : new DropDb(db.ConnectionString);
            _names.Clear();
            ClearDetail();
            if (_drops != null) SearchMobs();
        }

        // ================= yerlesim =================
        Control BuildTop()
        {
            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 38, Padding = new Padding(6, 6, 6, 0), BackColor = PanelBg, WrapContents = false };
            top.Controls.Add(new Label { Text = "Mob ara (isim veya no):", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            tbMob = new TextBox { Width = 180 };
            tbMob.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; SearchMobs(); } };
            top.Controls.Add(tbMob);
            var b = Btn("Ara", 60);
            b.Click += (s, e) => SearchMobs();
            top.Controls.Add(b);
            btnRestore = Btn("Tum droplari orijinale dondur", 210);
            btnRestore.Margin = new Padding(30, 0, 0, 0);
            btnRestore.Click += (s, e) => RestoreAll();
            top.Controls.Add(btnRestore);
            return top;
        }

        Control BuildMobList()
        {
            lvMobs = new ListView { Dock = DockStyle.Left, Width = 340, ShowItemToolTips = true, View = View.Details, FullRowSelect = true, HideSelection = false,
                MultiSelect = false, BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvMobs.Columns.Add("Mob", 120);
            lvMobs.Columns.Add("Kod", 70);
            lvMobs.Columns.Add("Sv", 44);
            lvMobs.Columns.Add("Para", 46);
            lvMobs.Columns.Add("Liste", 42);
            lvMobs.SelectedIndexChanged += (s, e) => {
                if (lvMobs.SelectedItems.Count == 0) return;
                var m = (MobRow)lvMobs.SelectedItems[0].Tag;
                if (_mob != null && m.Sid == _mob.Sid && m.Codes == _mob.Codes) return;
                if (!ConfirmDiscard()) return;
                LoadMob(m);
            };
            return lvMobs;
        }

        Control BuildDetail()
        {
            var p = new Panel { Dock = DockStyle.Fill, Padding = new Padding(10, 6, 6, 6) };

            // en alt: kaydet + bilgi
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 44 };
            btnSave = new Button { Text = "DROPLARI KAYDET", Dock = DockStyle.Right, Width = 190, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 10.5f, FontStyle.Bold) };
            btnSave.FlatAppearance.BorderColor = Gold;
            btnSave.Click += (s, e) => Save();
            lblInfo = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft, ForeColor = Color.Gainsboro,
                Text = "Soldan bir mob sec. Degisiklikler sunucuyu yeniden baslatinca gecerli olur." };
            bottom.Controls.Add(lblInfo);
            bottom.Controls.Add(btnSave);

            // sag: esya arama
            var right = new Panel { Dock = DockStyle.Right, Width = 230, Padding = new Padding(8, 0, 0, 0) };
            var rTop = new Panel { Dock = DockStyle.Top, Height = 50 };
            rTop.Controls.Add(new Label { Text = "ESYA ARA (Enter, cift tik = ekle)", Dock = DockStyle.Top, Height = 20, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) });
            tbItem = new TextBox { Dock = DockStyle.Bottom };
            tbItem.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; SearchItems(); } };
            rTop.Controls.Add(tbItem);
            lbItems = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lbItems.DoubleClick += (s, e) => { if (chkAdvanced.Checked) PutSelectedItem(); else SumAdd(); };
            ItemHover.DrawIcons(lbItems, o => o is ItemRow ? ((ItemRow)o).Num : 0);
            ItemHover.Attach(lbItems, o => o is ItemRow ? ((ItemRow)o).Num : 0);
            var bPut = Btn("Secili satira koy (gelismis)", 120);
            bPut.Dock = DockStyle.Bottom;
            bPut.Click += (s, e) => PutSelectedItem();
            right.Controls.Add(lbItems);
            right.Controls.Add(bPut);
            right.Controls.Add(rTop);

            // orta: mob bilgisi, 5 satir, grup
            var mid = new Panel { Dock = DockStyle.Fill };

            lblMob = new Label { Dock = DockStyle.Top, Height = 28, Font = new Font("Segoe UI", 12.5f, FontStyle.Bold), ForeColor = Gold, Text = "Mob secilmedi" };

            var row1 = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 32, WrapContents = false };
            row1.Controls.Add(new Label { Text = "Para (iMoney):", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            nMoney = new NumericUpDown { Minimum = 0, Maximum = DropDb.MoneyMax, Width = 80 };
            nMoney.ValueChanged += (s, e) => { UpdateMoneyLabel(); MarkDirty(); if (!_loading) RefreshSummary(); };
            row1.Controls.Add(nMoney);
            lblMoney = new Label { AutoSize = true, Margin = new Padding(8, 6, 0, 0), ForeColor = Color.Silver };
            row1.Controls.Add(lblMoney);

            var row2 = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 32, WrapContents = false };
            row2.Controls.Add(new Label { Text = "Drop listesi no (sItem):", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            nTable = new NumericUpDown { Minimum = 0, Maximum = short.MaxValue, Width = 70 };
            row2.Controls.Add(nTable);
            var bLoad = Btn("Bu listeyi ac", 100);
            bLoad.Click += (s, e) => { if (_mob != null) LoadTable((short)nTable.Value, true); };
            row2.Controls.Add(bLoad);
            btnCopy = Btn("Bu moba ozel kopya yap", 170);
            btnCopy.Click += (s, e) => MakePrivateCopy();
            row2.Controls.Add(btnCopy);

            lblShared = new Label { Dock = DockStyle.Top, Height = 48, ForeColor = Color.FromArgb(230, 170, 90) };

            gSlots = MakeGrid();
            gSlots.Dock = DockStyle.Top;
            gSlots.Height = 150;
            gSlots.Columns.Add(Col("Satir", 42, true));
            gSlots.Columns.Add(Col("Tur", 105, true));
            gSlots.Columns.Add(Col("No", 80, false));
            gSlots.Columns.Add(Col("Ad", 170, true));
            gSlots.Columns.Add(Col("Sans %", 64, false));
            var cDesc = Col("Ne olur", 200, true);
            cDesc.AutoSizeMode = DataGridViewAutoSizeColumnMode.Fill;
            gSlots.Columns.Add(cDesc);
            gSlots.CellEndEdit += (s, e) => SlotEdited(e.RowIndex, e.ColumnIndex);
            gSlots.SelectionChanged += (s, e) => ShowGroupForSelectedSlot();

            lblGroup = new Label { Dock = DockStyle.Top, Height = 40, ForeColor = Gold, Padding = new Padding(0, 10, 0, 0),
                Text = "Esya grubu: grup olan bir satir (1 veya 2) secince icindeki 30 esya burada gorunur." };

            gGroup = MakeGrid();
            gGroup.Dock = DockStyle.Fill;
            gGroup.Columns.Add(Col("Yuva", 42, true));
            gGroup.Columns.Add(Col("Esya no", 80, false));
            gGroup.Columns.Add(Col("Ad", 170, true));
            var cOne = Col("Olum basina bu esyanin sansi", 200, true);
            cOne.AutoSizeMode = DataGridViewAutoSizeColumnMode.Fill;
            gGroup.Columns.Add(cOne);
            gGroup.CellEndEdit += (s, e) => GroupEdited(e.RowIndex, e.ColumnIndex);

            // Gelismis: drop listesi satirlari + esya grubu (eski gorunum)
            advPanel = new Panel { Dock = DockStyle.Fill, Visible = false };
            advPanel.Controls.Add(gGroup);
            advPanel.Controls.Add(lblGroup);
            advPanel.Controls.Add(gSlots);
            advPanel.Controls.Add(lblShared);
            advPanel.Controls.Add(row2);

            // Sade: tek liste
            var sumPanel = new Panel { Dock = DockStyle.Fill };
            ilSum = new ImageList { ImageSize = new Size(32, 32), ColorDepth = ColorDepth.Depth32Bit };
            lvSum = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, MultiSelect = false, HideSelection = false,
                SmallImageList = ilSum, BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvSum.Columns.Add("Esya", 230);
            lvSum.Columns.Add("Olum basina sans", 120);
            lvSum.Columns.Add("Nereden", 330);
            lvSum.SelectedIndexChanged += (s, e) => { var se = SelectedSum(); if (se != null && se.Group == 0 && !se.Produced) nSumChance.Value = (decimal)Math.Min(100, se.Pct); };
            ItemHover.Attach(lvSum, li => li.Tag is SumEntry ? ((SumEntry)li.Tag).ItemId : 0);
            var sumAct = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 36, WrapContents = false, Padding = new Padding(0, 4, 0, 0) };
            sumAct.Controls.Add(new Label { Text = "Sans %:", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            nSumChance = new NumericUpDown { Minimum = 0.01m, Maximum = 100, DecimalPlaces = 2, Increment = 0.5m, Value = 5, Width = 70 };
            sumAct.Controls.Add(nSumChance);
            var bAdd = Btn("Sagdaki esyayi EKLE", 150); bAdd.Click += (s, e) => SumAdd(); sumAct.Controls.Add(bAdd);
            var bCh = Btn("Secilenin sansini yaz", 150); bCh.Click += (s, e) => SumSetChance(); sumAct.Controls.Add(bCh);
            var bRm = Btn("Secileni CIKAR", 120); bRm.Click += (s, e) => SumRemove(); sumAct.Controls.Add(bRm);
            lblSumInfo = new Label { Dock = DockStyle.Bottom, Height = 34, ForeColor = Color.Silver,
                Text = "Bu liste, mob olunce neyin hangi ihtimalle dusecegini gosterir. Ekle: sagdan esya sec, sansi yaz, EKLE. " +
                       "Bitince DROPLARI KAYDET." };
            sumPanel.Controls.Add(lvSum);
            sumPanel.Controls.Add(sumAct);
            sumPanel.Controls.Add(lblSumInfo);

            chkAdvanced = new CheckBox { Text = "Gelismis gorunum (drop listesi satirlari ve esya gruplari)", AutoSize = true, Margin = new Padding(16, 6, 0, 0) };
            chkAdvanced.CheckedChanged += (s, e) => { advPanel.Visible = chkAdvanced.Checked; sumPanel.Visible = !chkAdvanced.Checked; if (!chkAdvanced.Checked) RefreshSummary(); };
            row1.Controls.Add(chkAdvanced);

            var lower = new Panel { Dock = DockStyle.Fill };
            lower.Controls.Add(advPanel);
            lower.Controls.Add(sumPanel);
            lower.Controls.Add(right);
            mid.Controls.Add(lower);
            mid.Controls.Add(row1);
            mid.Controls.Add(lblMob);

            p.Controls.Add(mid);
            p.Controls.Add(bottom);
            return p;
        }

        DataGridView MakeGrid()
        {
            var g = new DataGridView
            {
                AllowUserToAddRows = false, AllowUserToDeleteRows = false, AllowUserToResizeRows = false,
                RowHeadersVisible = false, SelectionMode = DataGridViewSelectionMode.FullRowSelect, MultiSelect = false,
                BackgroundColor = GridBg, BorderStyle = BorderStyle.FixedSingle, EditMode = DataGridViewEditMode.EditOnKeystrokeOrF2,
                ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode.AutoSize, EnableHeadersVisualStyles = false
            };
            g.DefaultCellStyle.BackColor = GridBg;
            g.DefaultCellStyle.ForeColor = Color.White;
            g.DefaultCellStyle.SelectionBackColor = Color.FromArgb(90, 72, 40);
            g.ColumnHeadersDefaultCellStyle.BackColor = PanelBg;
            g.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            g.CellDoubleClick += (s, e) => { if (e.RowIndex >= 0) g.BeginEdit(true); };
            return g;
        }

        static DataGridViewTextBoxColumn Col(string header, int width, bool readOnly)
        {
            var c = new DataGridViewTextBoxColumn { HeaderText = header, Width = width, ReadOnly = readOnly, SortMode = DataGridViewColumnSortMode.NotSortable };
            if (!readOnly) c.DefaultCellStyle.BackColor = Color.FromArgb(40, 52, 40);
            return c;
        }

        Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        void SetEnabled(bool on)
        {
            nMoney.Enabled = nTable.Enabled = gSlots.Enabled = gGroup.Enabled = btnSave.Enabled = btnCopy.Enabled = on;
            if (lvSum != null) lvSum.Enabled = nSumChance.Enabled = on;
        }

        void Info(string s) { lblInfo.Text = s; }

        void Fail(Exception ex, string what)
        {
            MessageBox.Show(what + "\r\n\r\n" + ex.Message, "Droplar", MessageBoxButtons.OK, MessageBoxIcon.Error);
            Info("HATA: " + what);
        }

        // ================= yukleme =================
        void SearchMobs()
        {
            if (_drops == null) { Info("Once ustten 'Baglan' tusuna bas."); return; }
            try
            {
                lvMobs.BeginUpdate();
                lvMobs.Items.Clear();
                foreach (var m in _drops.SearchMobs(tbMob.Text.Trim()))
                    lvMobs.Items.Add(new ListViewItem(new[] { m.Name, m.Codes, m.Level == m.LevelMax ? m.Level.ToString() : m.Level + "-" + m.LevelMax, m.Money.ToString(), m.DropTable.ToString() }) { Tag = m, ToolTipText = "Oyundaki kodlar: " + m.Codes });
                lvMobs.EndUpdate();
                Info(lvMobs.Items.Count + " mob bulundu (en fazla 500 gosterilir).");
            }
            catch (Exception ex) { lvMobs.EndUpdate(); Fail(ex, "Mob listesi okunamadi."); }
        }

        void SearchItems()
        {
            if (_db == null) return;
            try
            {
                lbItems.BeginUpdate();
                lbItems.Items.Clear();
                foreach (var it in _db.SearchItems(tbItem.Text.Trim(), null)) { lbItems.Items.Add(it); _names[it.Num] = it.Name; }
                lbItems.EndUpdate();
            }
            catch (Exception ex) { lbItems.EndUpdate(); Fail(ex, "Esya aranamadi."); }
        }

        void ClearDetail()
        {
            _mob = null; _table = null; _groupNum = 0; _group = null; _dirty = _groupDirty = false;
            lblMob.Text = "Mob secilmedi";
            lblShared.Text = lblMoney.Text = "";
            gSlots.Rows.Clear();
            gGroup.Rows.Clear();
            if (lvSum != null) lvSum.Items.Clear();
            _groupCache.Clear();
            SetEnabled(false);
            UpdateSaveButton();
        }

        void LoadMob(MobRow m)
        {
            try
            {
                _loading = true;
                _mob = m;
                lblMob.Text = m.Name + "   (oyun kodu: " + m.Codes + ", seviye " + (m.Level == m.LevelMax ? m.Level.ToString() : m.Level + "-" + m.LevelMax) + ")";
                nMoney.Value = Math.Max(0, Math.Min(DropDb.MoneyMax, m.Money));
                nTable.Value = Math.Max(0, (int)m.DropTable);
                SetEnabled(true);
                _loading = false;
                LoadTable(m.DropTable, false);
                _dirty = _groupDirty = false;
                UpdateMoneyLabel();
                UpdateSaveButton();
                Info("Satirdaki No veya Sans % hucresine cift tikla ve degistir. Bitince DROPLARI KAYDET.");
            }
            catch (Exception ex) { _loading = false; Fail(ex, "Mob yuklenemedi."); }
        }

        void LoadTable(short index, bool markDirty)
        {
            _table = index == 0 ? new DropTable { Index = 0 } : _drops.GetDropTable(index);
            if (index != 0 && !_table.Exists)
            {
                if (MessageBox.Show(index + " numarali drop listesi yok. Bos yeni bir liste olarak olusturulsun mu? (KAYDET'e basinca yazilir)",
                        "Droplar", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                {
                    _loading = true; nTable.Value = _mob.DropTable; _loading = false;
                    return;
                }
            }
            _groupNum = 0; _group = null; _groupDirty = false;
            ResolveNames(_table.Items);
            FillSlots();
            UpdateShared();
            if (markDirty && index != _mob.DropTable) MarkDirty();
            RefreshSummary();
        }

        void UpdateShared()
        {
            UpdateSharedCore();
            if (_mob != null && _mob.Sids != null && _mob.Sids.Length > 1)
            {
                string v = "Bu isimde " + _mob.Sids.Length + " mob var (kodlar " + _mob.Codes + "). KAYDET hepsine ayni parayi ve listeyi yazar.";
                if (_mob.TableMixed) v += " (Simdi farkli listeler kullaniyorlar, ekranda ilkininki var.)";
                if (_mob.MoneyMin != _mob.MoneyMax) v += " (Paralari simdi " + _mob.MoneyMin + "-" + _mob.MoneyMax + ".)";
                lblShared.Text = v + "\r\n" + lblShared.Text;
            }
        }

        void UpdateSharedCore()
        {
            if (_table.Index == 0) { lblShared.Text = "Liste no 0: bu mob esya dusurmez (sadece para)."; return; }
            var users = _drops.MobsUsingTable(_table.Index).Where(x => !_mob.Has(x.Sid))
                .GroupBy(x => x.Name).Select(g => g.First()).ToList();
            if (!_table.Exists) lblShared.Text = "Yeni liste (henuz kaydedilmedi).";
            else if (users.Count == 0) lblShared.Text = "Bu listeyi sadece bu mob kullaniyor.";
            else lblShared.Text = "DIKKAT: Bu listeyi " + users.Count + " mob daha kullaniyor (" +
                string.Join(", ", users.Take(6).Select(x => x.Name).ToArray()) + (users.Count > 6 ? ", ..." : "") +
                "). Degistirirsen onlar da degisir. Sadece bu mobu degistirmek icin 'Bu moba ozel kopya yap'.";
        }

        void ResolveNames(IEnumerable<int> ids)
        {
            var missing = ids.Where(x => x > DropDb.ProducedItemMax && !_names.ContainsKey(x)).Distinct().ToList();
            if (missing.Count == 0 || _db == null) return;
            foreach (var kv in _db.GetItems(missing)) _names[kv.Key] = kv.Value.Name;
        }

        string NameOf(int id)
        {
            string n;
            return _names.TryGetValue(id, out n) ? n : null;
        }

        static string Pct(double p) { return p.ToString(p > 0 && p < 0.01 ? "0.000" : "0.00", Inv); }

        void FillSlots()
        {
            _loading = true;
            gSlots.Rows.Clear();
            for (int i = 0; i < DropDb.SlotCount; i++)
                gSlots.Rows.Add(i + 1, "", "", "", "", "");
            for (int i = 0; i < DropDb.SlotCount; i++) RefreshSlotRow(i);
            gSlots.ClearSelection();
            gGroup.Rows.Clear();
            lblGroup.Text = "Esya grubu: grup olan bir satir (1 veya 2) secince icindeki 30 esya burada gorunur.";
            _loading = false;
        }

        void RefreshSlotRow(int i)
        {
            int id = _table.Items[i];
            double pct = _table.Chances[i] / 100.0;
            var r = gSlots.Rows[i];
            r.Cells[1].Value = DropDb.SlotKind(i, id);
            r.Cells[2].Value = id.ToString();
            r.Cells[4].Value = Pct(pct);

            string name, desc;
            if (id == 0 || _table.Chances[i] == 0) { name = id == 0 ? "(bos)" : (NameOf(id) ?? ""); desc = "Hic dusmez"; }
            else if (DropDb.SlotIsGroup(i, id)) { name = "Grup " + id; desc = "%" + Pct(pct) + " ihtimalle gruptan 1 esya (satiri sec)"; }
            else if (i == 0) { name = "Seviyeye gore silah/zirh"; desc = "%" + Pct(pct) + " ihtimalle rastgele uretilen esya (derece " + id + ")"; }
            else
            {
                name = NameOf(id) ?? "!! ITEM tablosunda yok";
                desc = "%" + Pct(pct) + " ihtimalle" + (id >= DropDb.ArrowMin && id < DropDb.ArrowMax ? " 20 adet" : "");
            }
            r.Cells[3].Value = name;
            r.Cells[5].Value = desc;
            r.Cells[3].Style.ForeColor = name.StartsWith("!!") ? Color.OrangeRed : Color.White;
        }

        void ShowGroupForSelectedSlot()
        {
            if (_loading || _table == null || gSlots.SelectedRows.Count == 0) return;
            int i = gSlots.SelectedRows[0].Index;
            int id = _table.Items[i];
            if (!DropDb.SlotIsGroup(i, id) || id == 0) return;
            if (id == _groupNum) return;
            if (_groupDirty && MessageBox.Show("Grup " + _groupNum + " uzerindeki degisiklikler kaybolacak. Devam?", "Droplar",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
            LoadGroup(id, _table.Chances[i]);
        }

        void LoadGroup(int num, short slotChance)
        {
            try
            {
                _groupDirty = false;
                _group = _drops.GetGroup(num);
                _groupNum = _group == null ? 0 : num;
                _loading = true;
                gGroup.Rows.Clear();
                if (_group == null)
                {
                    lblGroup.Text = "!! Grup " + num + " MAKE_ITEM_GROUP tablosunda yok: bu satir hic esya dusurmez.";
                    _loading = false;
                    return;
                }
                ResolveNames(_group);
                for (int k = 0; k < DropDb.GroupSize; k++) gGroup.Rows.Add(k + 1, "", "", "");
                RefreshGroupRows(slotChance);
                int tables = _drops.TablesUsingGroup(num);
                lblGroup.Text = "Grup " + num + " icerigi (" + tables + " drop listesi bu grubu kullaniyor). Esya no'yu degistirebilirsin, 0 = bos yuva.";
                _loading = false;
            }
            catch (Exception ex) { _loading = false; Fail(ex, "Grup okunamadi."); }
        }

        short CurrentGroupSlotChance()
        {
            for (int i = 0; i < DropDb.SlotCount; i++)
                if (_table.Items[i] == _groupNum && DropDb.SlotIsGroup(i, _table.Items[i])) return _table.Chances[i];
            return 0;
        }

        void RefreshGroupRows(short slotChance)
        {
            for (int k = 0; k < DropDb.GroupSize; k++)
            {
                int id = _group[k];
                int same = _group.Count(x => x == id);
                var r = gGroup.Rows[k];
                r.Cells[1].Value = id.ToString();
                string name = id == 0 ? "(bos - bir sey dusmez)" : (NameOf(id) ?? "!! ITEM tablosunda yok");
                r.Cells[2].Value = name;
                r.Cells[2].Style.ForeColor = name.StartsWith("!!") ? Color.OrangeRed : Color.White;
                r.Cells[3].Value = id == 0 ? "" : "%" + Pct(slotChance / 100.0 * same / DropDb.GroupSize) +
                    (same > 1 ? "  (" + same + " yuvada var)" : "");
            }
        }

        // ================= duzenleme =================
        void SlotEdited(int row, int col)
        {
            if (_loading || _table == null || row < 0) return;
            string text = Convert.ToString(gSlots.Rows[row].Cells[col].Value).Trim();
            if (col == 2)
            {
                int v;
                if (!int.TryParse(text, NumberStyles.Integer, Inv, out v) || v < 0) { Info("Esya/grup numarasi 0 veya pozitif tam sayi olmali."); }
                else if (v != _table.Items[row]) { _table.Items[row] = v; ResolveNames(new[] { v }); MarkDirty(); }
            }
            else if (col == 4)
            {
                double p;
                text = text.Replace(',', '.').TrimStart('%');
                if (!double.TryParse(text, NumberStyles.Float, Inv, out p) || p < 0 || p > 100) { Info("Sans 0 ile 100 arasinda olmali (or. 2.5 = %2,5)."); }
                else
                {
                    short c = (short)Math.Round(p * 100);
                    if (c != _table.Chances[row]) { _table.Chances[row] = c; MarkDirty(); }
                }
            }
            _loading = true; RefreshSlotRow(row); _loading = false;
            if (_group != null && _table.Items[row] == _groupNum) { _loading = true; RefreshGroupRows(_table.Chances[row]); _loading = false; }
            RefreshSummary();
        }

        void GroupEdited(int row, int col)
        {
            if (_loading || _group == null || row < 0 || col != 1) return;
            int v;
            string text = Convert.ToString(gGroup.Rows[row].Cells[1].Value).Trim();
            if (!int.TryParse(text, NumberStyles.Integer, Inv, out v) || v < 0) Info("Esya numarasi 0 veya pozitif tam sayi olmali.");
            else if (v != _group[row]) { _group[row] = v; ResolveNames(new[] { v }); _groupDirty = true; MarkDirty(); }
            _loading = true; RefreshGroupRows(CurrentGroupSlotChance()); _loading = false;
            RefreshSummary();
        }

        void PutSelectedItem()
        {
            var it = lbItems.SelectedItem as ItemRow;
            if (it == null || _table == null) return;
            _names[it.Num] = it.Name;
            if (gGroup.Focused && gGroup.CurrentRow != null && _group != null)
            {
                int k = gGroup.CurrentRow.Index;
                _group[k] = it.Num; _groupDirty = true; MarkDirty();
                _loading = true; RefreshGroupRows(CurrentGroupSlotChance()); _loading = false;
                return;
            }
            if (gSlots.SelectedRows.Count == 0) { Info("Once soldaki tablodan bir satir sec (esya icin 3, 4 veya 5)."); return; }
            int i = gSlots.SelectedRows[0].Index;
            if (i < 2) { Info("Satir 1 ve 2 esya grubu numarasi alir. Esyayi 3-5. satira koy ya da asagidaki grubun icine koy."); return; }
            _table.Items[i] = it.Num;
            MarkDirty();
            _loading = true; RefreshSlotRow(i); _loading = false;
            RefreshSummary();
        }

        // ================= sade gorunum =================
        int[] GroupItems(int num)
        {
            if (_group != null && num == _groupNum) return _group;
            int[] g;
            if (!_groupCache.TryGetValue(num, out g))
            {
                try { g = _drops.GetGroup(num); } catch { g = null; }
                _groupCache[num] = g;
                if (g != null) ResolveNames(g);
            }
            return g;
        }

        Image SumIcon(int id)
        {
            string key = id.ToString();
            if (ilSum.Images.ContainsKey(key)) return null;
            var b = id > 0 ? IconOf(id) : null;
            var r = new Bitmap(32, 32);
            using (var g = Graphics.FromImage(r))
            {
                if (b != null)
                {
                    float uv = 45f / 64f;
                    g.DrawImage(b, new Rectangle(0, 0, 32, 32), new RectangleF(0, 0, b.Width * uv, b.Height * uv), GraphicsUnit.Pixel);
                }
                else g.Clear(Color.FromArgb(60, 55, 50));
            }
            ilSum.Images.Add(key, r);
            return r;
        }

        List<SumEntry> BuildSummary()
        {
            var l = new List<SumEntry>();
            if (_table == null) return l;
            for (int i = 0; i < DropDb.SlotCount; i++)
            {
                int id = _table.Items[i];
                short c = _table.Chances[i];
                if (id == 0 || c <= 0) continue;
                double pct = c / 100.0;
                if (i == 0 && id <= DropDb.ProducedItemMax) { l.Add(new SumEntry { Slot = i, ItemId = 0, Pct = pct, Produced = true, Group = id }); continue; }
                if (DropDb.SlotIsGroup(i, id))
                {
                    var g = GroupItems(id);
                    if (g == null) continue;
                    foreach (var grp in g.Where(x => x > 0).GroupBy(x => x))
                        l.Add(new SumEntry { Slot = i, ItemId = grp.Key, Group = id, Count = grp.Count(), Pct = pct * grp.Count() / DropDb.GroupSize });
                }
                else l.Add(new SumEntry { Slot = i, ItemId = id, Pct = pct });
            }
            return l.OrderByDescending(x => x.Pct).ToList();
        }

        void RefreshSummary()
        {
            if (lvSum == null || chkAdvanced.Checked) return;
            lvSum.BeginUpdate();
            lvSum.Items.Clear();
            var list = BuildSummary();
            foreach (var e in list)
            {
                string name, from;
                if (e.Produced) { name = "Seviyeye gore rastgele silah / zirh"; from = "Satir 1 (derece " + e.Group + ")"; }
                else
                {
                    name = NameOf(e.ItemId) ?? ("!! " + e.ItemId + " ITEM tablosunda yok");
                    if (e.ItemId >= DropDb.ArrowMin && e.ItemId < DropDb.ArrowMax) name += " (20 adet)";
                    from = e.Group == 0 ? "Tek esya (satir " + (e.Slot + 1) + ")"
                        : "Grup " + e.Group + ": %" + Pct(_table.Chances[e.Slot] / 100.0) + " ile 30 yuvadan biri" + (e.Count > 1 ? " (" + e.Count + " yuvada)" : "");
                }
                SumIcon(e.ItemId);
                var li = new ListViewItem(new[] { name, "%" + Pct(e.Pct), from }, e.ItemId.ToString()) { Tag = e };
                if (e.Group != 0 && !e.Produced) li.ForeColor = Color.FromArgb(200, 200, 160);
                lvSum.Items.Add(li);
            }
            lvSum.EndUpdate();
            double money = (double)nMoney.Value;
            lblSumInfo.Text = (list.Count == 0 ? "Bu mob esya dusurmez." : list.Count + " cesit esya dusebilir.") +
                (money > 0 ? " Para: " + (int)(money * 0.7) + " - " + (int)money + " Noah." : "") +
                "  Ekle: sagdan esya sec, sansi yaz, EKLE. Bitince DROPLARI KAYDET.";
        }

        SumEntry SelectedSum() { return lvSum.SelectedItems.Count == 0 ? null : lvSum.SelectedItems[0].Tag as SumEntry; }

        bool EnsureTable()
        {
            if (_mob == null) { Info("Soldan bir mob sec."); return false; }
            if (_table == null || _table.Index == 0)
            {
                if (MessageBox.Show("Bu mobun drop listesi yok. Yeni bir liste olusturulsun mu?", "Droplar", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return false;
                short idx = _drops.NextFreeTableIndex();
                _table = new DropTable { Index = idx, Exists = false };
                _loading = true; nTable.Value = idx; _loading = false;
                FillSlots();
                MarkDirty();
            }
            return true;
        }

        void SumAdd()
        {
            var it = lbItems.SelectedItem as ItemRow;
            if (it == null) { Info("Sagdaki aramadan bir esya sec."); return; }
            if (!EnsureTable()) return;
            _names[it.Num] = it.Name;
            short c = (short)Math.Round(nSumChance.Value * 100);
            // zaten dogrudan satirda varsa sansini guncelle
            for (int i = 2; i < DropDb.SlotCount; i++)
                if (_table.Items[i] == it.Num) { _table.Chances[i] = c; AfterSumEdit(i); Info(it.Name + " zaten listedeydi, sansi %" + nSumChance.Value + " yapildi."); return; }
            for (int i = 2; i < DropDb.SlotCount; i++)
                if (_table.Items[i] == 0 || _table.Chances[i] == 0)
                {
                    _table.Items[i] = it.Num; _table.Chances[i] = c; AfterSumEdit(i);
                    Info(it.Name + " eklendi (%" + nSumChance.Value + "). Kaydetmeyi unutma.");
                    return;
                }
            // tek esya yerleri (3) dolu: satir 2'deki gruba ekle
            int gnum = _table.Items[1];
            if (gnum > 0 && DropDb.SlotIsGroup(1, gnum))
            {
                if (!LoadGroupForEdit(gnum)) return;
                int k = Array.IndexOf(_group, 0);
                if (k < 0) { MessageBox.Show("Tek esya yerleri (3 tane) ve grup " + gnum + " dolu. Gelismis gorunumden bir esyayi cikarip yer ac.", "Droplar"); return; }
                _group[k] = it.Num; _groupDirty = true; MarkDirty();
                _loading = true; RefreshGroupRows(CurrentGroupSlotChance()); _loading = false;
                RefreshSummary();
                Info(it.Name + " grup " + gnum + " icine eklendi (tek esya yerleri doluydu). Sansi grubun sansina baglidir.");
                return;
            }
            MessageBox.Show("Tek esya yerleri (3 tane) dolu ve bu listede grup yok. Birini cikar ya da gelismis gorunumden bir grup ekle.", "Droplar");
        }

        bool LoadGroupForEdit(int gnum)
        {
            if (_group != null && _groupNum == gnum) return true;
            if (_groupDirty && MessageBox.Show("Grup " + _groupNum + " uzerindeki degisiklikler kaybolacak. Devam?", "Droplar",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return false;
            short ch = 0;
            for (int i = 0; i < DropDb.SlotCount; i++) if (_table.Items[i] == gnum && DropDb.SlotIsGroup(i, gnum)) ch = _table.Chances[i];
            LoadGroup(gnum, ch);
            return _group != null;
        }

        void AfterSumEdit(int slot)
        {
            MarkDirty();
            _loading = true; RefreshSlotRow(slot); _loading = false;
            RefreshSummary();
        }

        void SumSetChance()
        {
            var e = SelectedSum();
            if (e == null) { Info("Listeden bir esya sec."); return; }
            short c = (short)Math.Round(nSumChance.Value * 100);
            if (e.Group != 0 || e.Produced)
            {
                if (MessageBox.Show("Bu esya bir grubun icinde. Yazacagin sans GRUBUN sansi olur (gruptaki tum esyalar etkilenir, " +
                        "her esyanin kendi sansi = grup sansi x yuva / 30). Devam?", "Droplar", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            }
            _table.Chances[e.Slot] = c;
            if (_group != null && _table.Items[e.Slot] == _groupNum) { _loading = true; RefreshGroupRows(c); _loading = false; }
            AfterSumEdit(e.Slot);
        }

        void SumRemove()
        {
            var e = SelectedSum();
            if (e == null) { Info("Listeden bir esya sec."); return; }
            if (e.Produced || e.Group == 0)
            {
                _table.Items[e.Slot] = 0; _table.Chances[e.Slot] = 0;
                AfterSumEdit(e.Slot);
                return;
            }
            if (!LoadGroupForEdit(e.Group)) return;
            for (int k = 0; k < DropDb.GroupSize; k++) if (_group[k] == e.ItemId) _group[k] = 0;
            _groupDirty = true; MarkDirty();
            _loading = true; RefreshGroupRows(CurrentGroupSlotChance()); _loading = false;
            RefreshSummary();
            int users = 0;
            try { users = _drops.TablesUsingGroup(e.Group); } catch { }
            Info("Grup " + e.Group + " icinden cikarildi" + (users > 1 ? " (DIKKAT: bu grubu " + users + " liste kullaniyor)" : "") + ". Kaydetmeyi unutma.");
        }

        void MakePrivateCopy()
        {
            if (_mob == null || _table == null) return;
            try
            {
                short idx = _drops.NextFreeTableIndex();
                var copy = new DropTable { Index = idx, Exists = false };
                Array.Copy(_table.Items, copy.Items, DropDb.SlotCount);
                Array.Copy(_table.Chances, copy.Chances, DropDb.SlotCount);
                _table = copy;
                _loading = true; nTable.Value = idx; _loading = false;
                FillSlots();
                lblShared.Text = "Yeni liste " + idx + " (bu moba ozel kopya). KAYDET'e basinca olusturulur.";
                MarkDirty();
                RefreshSummary();
            }
            catch (Exception ex) { Fail(ex, "Kopya olusturulamadi."); }
        }

        void UpdateMoneyLabel()
        {
            int m = (int)nMoney.Value;
            lblMoney.Text = m <= 0 ? "Para dusmez." : "Oldugunde " + (m * 70 / 100) + " - " + m + " Noah duser (rastgele).";
        }

        void MarkDirty()
        {
            if (_loading || _mob == null) return;
            _dirty = true;
            UpdateSaveButton();
        }

        void UpdateSaveButton()
        {
            btnSave.Text = _dirty ? "DROPLARI KAYDET *" : "DROPLARI KAYDET";
            btnSave.BackColor = _dirty ? Color.FromArgb(170, 110, 20) : Color.FromArgb(120, 90, 30);
        }

        bool ConfirmDiscard()
        {
            if (!_dirty) return true;
            return MessageBox.Show("Bu mobdaki kaydedilmemis drop degisiklikleri kaybolacak. Devam?", "Droplar",
                MessageBoxButtons.YesNo, MessageBoxIcon.Warning) == DialogResult.Yes;
        }

        // ================= kaydet =================
        List<string> Validate()
        {
            var errors = new List<string>();
            var ids = new List<int>();
            for (int i = 2; i < DropDb.SlotCount; i++) if (_table.Items[i] > 0) ids.Add(_table.Items[i]);
            if (_group != null) ids.AddRange(_group.Where(x => x > 0));
            var existing = _drops.ExistingItems(ids);

            if (_table.Index != 0)
            {
                for (int i = 0; i < DropDb.SlotCount; i++)
                {
                    int id = _table.Items[i];
                    short c = _table.Chances[i];
                    string row = "Satir " + (i + 1) + ": ";
                    if (c < 0 || c > DropDb.ChanceMax) errors.Add(row + "sans 0 ile 100 arasinda olmali.");
                    if (id == 0) continue;
                    if (DropDb.SlotIsGroup(i, id))
                    {
                        if (!_drops.GroupExists(id)) errors.Add(row + id + " numarali esya grubu yok (MAKE_ITEM_GROUP).");
                    }
                    else if (i >= 2 && !existing.Contains(id)) errors.Add(row + id + " numarali esya ITEM tablosunda yok.");
                }
            }

            if (_group != null && _groupDirty)
                for (int k = 0; k < DropDb.GroupSize; k++)
                    if (_group[k] > 0 && !existing.Contains(_group[k]))
                        errors.Add("Grup " + _groupNum + " yuva " + (k + 1) + ": " + _group[k] + " numarali esya ITEM tablosunda yok.");

            if (nMoney.Value < 0 || nMoney.Value > DropDb.MoneyMax) errors.Add("Para 0 ile " + DropDb.MoneyMax + " arasinda olmali.");
            return errors;
        }

        void Save()
        {
            if (_mob == null || _table == null || _drops == null) return;
            gSlots.EndEdit(); gGroup.EndEdit();
            if ((short)nTable.Value != _table.Index)
            {
                MessageBox.Show("Drop listesi numarasini degistirdin ama listeyi acmadin. Once 'Bu listeyi ac' tusuna bas.", "Droplar",
                    MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            try
            {
                var errors = Validate();
                if (errors.Count > 0)
                {
                    MessageBox.Show("Kaydedilmedi, su hatalari duzelt:\r\n\r\n" + string.Join("\r\n", errors.ToArray()), "Droplar",
                        MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }

                var warn = new List<string>();
                if (_table.Index != 0 && _table.Exists)
                {
                    int others = _drops.MobsUsingTable(_table.Index).Count(x => !_mob.Has(x.Sid));
                    if (others > 0) warn.Add("Drop listesi " + _table.Index + " baska " + others + " mob tarafindan da kullaniliyor, onlar da degisecek.");
                }
                if (_groupDirty)
                {
                    int tables = _drops.TablesUsingGroup(_groupNum);
                    if (tables > 1) warn.Add("Esya grubu " + _groupNum + " " + tables + " drop listesinde kullaniliyor, hepsi degisecek.");
                }
                if (warn.Count > 0 && MessageBox.Show(string.Join("\r\n", warn.ToArray()) + "\r\n\r\nYine de kaydedilsin mi?", "Droplar",
                        MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;

                Cursor = Cursors.WaitCursor;
                int money = (int)nMoney.Value;
                bool backedUp = _drops.Save(_mob.Sids ?? new[] { _mob.Sid }, money, _table, _groupDirty ? _groupNum : 0, _groupDirty ? _group : null);
                _mob.Money = money;
                _mob.DropTable = _table.Index;
                _table.Exists = true;
                _dirty = _groupDirty = false;
                UpdateSaveButton();
                UpdateShared();
                foreach (ListViewItem li in lvMobs.Items)
                    if (li.Tag == _mob) { li.SubItems[3].Text = money.ToString(); li.SubItems[4].Text = _table.Index.ToString(); }
                Info("Kaydedildi" + (backedUp ? " (ilk kayit oldugu icin orijinal droplarin yedegi alindi)" : "") +
                     ". Gecerli olmasi icin sunucuyu yeniden baslat.");
            }
            catch (Exception ex) { Fail(ex, "Kaydedilemedi, hicbir sey degismedi."); }
            finally { Cursor = Cursors.Default; }
        }

        void RestoreAll()
        {
            if (_drops == null) { Info("Once ustten 'Baglan' tusuna bas."); return; }
            try
            {
                if (!_drops.HasBackup()) { MessageBox.Show("Henuz yedek yok, yani editorle hicbir drop degistirilmemis.", "Droplar"); return; }
                if (MessageBox.Show("TUM moblarin parasi, drop listeleri ve esya gruplari editorle ilk kayittan onceki haline donecek. Emin misin?",
                        "Droplar", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
                _drops.RestoreBackup();
                ClearDetail();
                SearchMobs();
                Info("Orijinal droplar geri yuklendi. Gecerli olmasi icin sunucuyu yeniden baslat.");
            }
            catch (Exception ex) { Fail(ex, "Geri yuklenemedi, hicbir sey degismedi."); }
        }
    }
}
