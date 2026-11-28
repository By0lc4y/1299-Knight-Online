using System;
using System.Collections.Generic;
using System.Drawing;
using System.Globalization;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    // "Toplu / Esya Gruplari" sekmesi:
    //  - Esya gruplari (MAKE_ITEM_GROUP): yeni grup, 30 yuvayi duzenle, sil.
    //  - Toplu drop: seviye araligindaki tum moblarin listelerine esya ekle / cikar, sanslari % degistir.
    //  - Toplu para: seviye araligindaki tum moblarin parasini % degistir.
    // Hepsi ilk yazmada Droplar sekmesiyle ayni yedegi alir ("Tum droplari orijinale dondur" ile geri donulur).
    public class BulkTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);

        Db _db;
        BulkDb _bulk;
        public Func<int, Bitmap> IconOf = id => null;
        readonly Dictionary<int, string> _names = new Dictionary<int, string>();

        ListView lvGroups, lvItems;
        DataGridView gSlots;
        TextBox tbItem;
        Label lblGroup, lblInfo, lblPreview, lblBulkItem;
        Button btnSaveGroup;
        ImageList ilItems;
        GroupRow _group;
        bool _groupDirty, _loading;

        NumericUpDown nLmin, nLmax, nBulkItem, nChance, nChanceScale, nMoneyScale, nReplaceTo;
        ComboBox cbZone;
        TextBox tbGroupFilter;
        List<GroupRow> _allGroups = new List<GroupRow>();
        CheckBox chkAllTables, chkFromGroups;

        public BulkTab() : base("  Toplu / Esya Gruplari  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 30, BackColor = PanelBg, Padding = new Padding(6, 0, 6, 0) };
            lblInfo = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft, Text = "Once ustten 'Baglan'. Degisiklikler sunucu yeniden baslayinca gecerli olur." };
            bottom.Controls.Add(lblInfo);
            Controls.Add(BuildGroups());
            Controls.Add(BuildBulk());
            Controls.Add(bottom);
        }

        public void SetDb(Db db)
        {
            _db = db;
            _bulk = db == null ? null : new BulkDb(db.ConnectionString);
            _group = null; _groupDirty = false;
            gSlots.Rows.Clear();
            if (_bulk != null)
            {
                try
                {
                    cbZone.Items.Clear();
                    cbZone.Items.Add("(tum haritalar)");
                    foreach (var z in new SpawnDb(db.ConnectionString).GetZones()) cbZone.Items.Add(z);
                    cbZone.SelectedIndex = 0;
                }
                catch { }
                LoadGroups(); UpdatePreview();
            }
        }

        // ================= yerlesim =================
        Control BuildGroups()
        {
            var p = new Panel { Dock = DockStyle.Fill, Padding = new Padding(8) };

            var left = new Panel { Dock = DockStyle.Left, Width = 300 };
            var lt = new Label { Text = "ESYA GRUPLARI", Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) };
            lvGroups = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false,
                BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvGroups.Columns.Add("Grup", 60);
            lvGroups.Columns.Add("Dolu", 40);
            lvGroups.Columns.Add("Kullanan", 60);
            lvGroups.Columns.Add("Icindekiler", 300);
            lvGroups.SelectedIndexChanged += (s, e) => {
                if (_loading || lvGroups.SelectedItems.Count == 0) return;
                var g = (GroupRow)lvGroups.SelectedItems[0].Tag;
                if (_group != null && g.Num == _group.Num) return;
                if (_groupDirty && MessageBox.Show("Grup " + _group.Num + " kaydedilmedi, degisiklikler kaybolacak. Devam?", "Gruplar",
                        MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
                ShowGroup(g);
            };
            var lb = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 34, WrapContents = false };
            var bNew = Btn("Yeni grup", 90); bNew.Click += (s, e) => NewGroup(); lb.Controls.Add(bNew);
            var bCopy = Btn("Kopyala", 80); bCopy.Click += (s, e) => CopyGroup(); lb.Controls.Add(bCopy);
            var bDel = Btn("Sil", 60); bDel.Click += (s, e) => DeleteGroup(); lb.Controls.Add(bDel);
            var bClr = Btn("Bosalt", 64); bClr.Click += (s, e) => ClearGroup(); lb.Controls.Add(bClr);
            tbGroupFilter = new TextBox { Dock = DockStyle.Top };
            tbGroupFilter.TextChanged += (s, e) => FillGroupList();
            var lf = new Label { Text = "Icinde esya ara (ad veya no):", Dock = DockStyle.Top, Height = 18, ForeColor = Color.Silver };
            left.Controls.Add(lvGroups);
            left.Controls.Add(tbGroupFilter);
            left.Controls.Add(lf);
            left.Controls.Add(lt);
            left.Controls.Add(lb);

            var mid = new Panel { Dock = DockStyle.Fill, Padding = new Padding(8, 0, 8, 0) };
            lblGroup = new Label { Dock = DockStyle.Top, Height = 40, ForeColor = Gold, Text = "Soldan bir grup sec ya da 'Yeni grup'." };
            gSlots = new DataGridView
            {
                Dock = DockStyle.Fill, AllowUserToAddRows = false, AllowUserToDeleteRows = false, AllowUserToResizeRows = false,
                RowHeadersVisible = false, SelectionMode = DataGridViewSelectionMode.FullRowSelect, MultiSelect = false,
                BackgroundColor = GridBg, BorderStyle = BorderStyle.FixedSingle, EditMode = DataGridViewEditMode.EditOnKeystrokeOrF2,
                EnableHeadersVisualStyles = false, RowTemplate = { Height = 34 }
            };
            gSlots.DefaultCellStyle.BackColor = GridBg; gSlots.DefaultCellStyle.ForeColor = Color.White;
            gSlots.DefaultCellStyle.SelectionBackColor = Color.FromArgb(90, 72, 40);
            gSlots.ColumnHeadersDefaultCellStyle.BackColor = PanelBg; gSlots.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            gSlots.Columns.Add(new DataGridViewTextBoxColumn { HeaderText = "Yuva", Width = 40, ReadOnly = true });
            gSlots.Columns.Add(new DataGridViewImageColumn { HeaderText = "", Width = 36, ImageLayout = DataGridViewImageCellLayout.Zoom });
            var cNo = new DataGridViewTextBoxColumn { HeaderText = "Esya no (0 = bos)", Width = 110 };
            cNo.DefaultCellStyle.BackColor = Color.FromArgb(40, 52, 40);
            gSlots.Columns.Add(cNo);
            gSlots.Columns.Add(new DataGridViewTextBoxColumn { HeaderText = "Ad", ReadOnly = true, AutoSizeMode = DataGridViewAutoSizeColumnMode.Fill });
            gSlots.CellEndEdit += (s, e) => SlotEdited(e.RowIndex);
            gSlots.CellDoubleClick += (s, e) => { if (e.RowIndex >= 0 && e.ColumnIndex == 2) gSlots.BeginEdit(true); };
            btnSaveGroup = new Button { Text = "GRUBU KAYDET", Dock = DockStyle.Bottom, Height = 36, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 10f, FontStyle.Bold) };
            btnSaveGroup.FlatAppearance.BorderColor = Gold;
            btnSaveGroup.Click += (s, e) => SaveGroup();
            mid.Controls.Add(gSlots);
            mid.Controls.Add(lblGroup);
            mid.Controls.Add(btnSaveGroup);

            var right = new Panel { Dock = DockStyle.Right, Width = 260 };
            right.Controls.Add(BuildItemSearch());

            p.Controls.Add(mid);
            p.Controls.Add(right);
            p.Controls.Add(left);
            return p;
        }

        Control BuildItemSearch()
        {
            var p = new Panel { Dock = DockStyle.Fill };
            var t = new Label { Text = "ESYA ARA (Enter)", Dock = DockStyle.Top, Height = 20, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) };
            tbItem = new TextBox { Dock = DockStyle.Top };
            tbItem.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; SearchItems(); } };
            ilItems = new ImageList { ImageSize = new Size(32, 32), ColorDepth = ColorDepth.Depth32Bit };
            lvItems = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, MultiSelect = true, HideSelection = false,
                SmallImageList = ilItems, BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvItems.Columns.Add("Esya", 160);
            lvItems.Columns.Add("No", 80);
            lvItems.DoubleClick += (s, e) => PutInGroup();
            var b1 = Btn("Secili yuvaya koy (cift tik)", 250); b1.Dock = DockStyle.Bottom; b1.Click += (s, e) => PutInGroup();
            var b3 = Btn("Secilenlerin hepsini bos yuvalara ekle", 250); b3.Dock = DockStyle.Bottom; b3.Click += (s, e) => FillEmptySlots();
            ItemHover.Attach(lvItems, li => li.Tag is ItemRow ? ((ItemRow)li.Tag).Num : 0);
            ItemHover.Attach(gSlots, row => row >= 0 && _group != null && row < _group.Items.Length ? _group.Items[row] : 0);
            var b2 = Btn("Toplu islem esyasi yap ->", 250); b2.Dock = DockStyle.Bottom; b2.Click += (s, e) => UseForBulk();
            p.Controls.Add(lvItems);
            p.Controls.Add(tbItem);
            p.Controls.Add(t);
            p.Controls.Add(b1);
            p.Controls.Add(b2);
            p.Controls.Add(b3);
            return p;
        }

        Control BuildBulk()
        {
            var p = new Panel { Dock = DockStyle.Right, Width = 430, AutoScroll = true, BackColor = Color.FromArgb(40, 36, 32), Padding = new Padding(8) };
            int y = 8;
            p.Controls.Add(Title("TOPLU ISLEMLER", y)); y += 26;
            p.Controls.Add(new Label { Text = "Mob seviyesi:", Left = 8, Top = y + 3, Width = 90 });
            nLmin = new NumericUpDown { Left = 100, Top = y, Width = 60, Minimum = 0, Maximum = 255, Value = 0 };
            p.Controls.Add(nLmin);
            p.Controls.Add(new Label { Text = "-", Left = 166, Top = y + 3, Width = 10 });
            nLmax = new NumericUpDown { Left = 180, Top = y, Width = 60, Minimum = 0, Maximum = 255, Value = 255 };
            p.Controls.Add(nLmax);
            nLmin.ValueChanged += (s, e) => UpdatePreview(); nLmax.ValueChanged += (s, e) => UpdatePreview();
            var bList = Btn("Moblari goster", 130); bList.Left = 250; bList.Top = y - 1; bList.Click += (s, e) => ShowMobList();
            p.Controls.Add(bList);
            y += 30;
            p.Controls.Add(new Label { Text = "Harita:", Left = 8, Top = y + 3, Width = 90 });
            cbZone = new ComboBox { Left = 100, Top = y, Width = 280, DropDownStyle = ComboBoxStyle.DropDownList };
            cbZone.Items.Add("(tum haritalar)");
            cbZone.SelectedIndex = 0;
            cbZone.SelectedIndexChanged += (s, e) => { if (_bulk != null) { _bulk.ZoneFilter = ZoneSel(); UpdatePreview(); } };
            p.Controls.Add(cbZone);
            y += 30;
            lblPreview = new Label { Left = 8, Top = y, Width = 400, Height = 48, ForeColor = Color.Silver };
            p.Controls.Add(lblPreview); y += 54;

            p.Controls.Add(Title("Esya ekle / cikar", y)); y += 24;
            p.Controls.Add(new Label { Text = "Esya no:", Left = 8, Top = y + 3, Width = 70 });
            nBulkItem = new NumericUpDown { Left = 80, Top = y, Width = 110, Minimum = 0, Maximum = 999999999 };
            nBulkItem.ValueChanged += (s, e) => UpdateBulkItemName();
            p.Controls.Add(nBulkItem);
            lblBulkItem = new Label { Left = 196, Top = y + 3, Width = 220, ForeColor = Gold };
            p.Controls.Add(lblBulkItem); y += 30;
            p.Controls.Add(new Label { Text = "Sans %:", Left = 8, Top = y + 3, Width = 70 });
            nChance = new NumericUpDown { Left = 80, Top = y, Width = 80, Minimum = 0.01m, Maximum = 100, DecimalPlaces = 2, Value = 1, Increment = 0.5m };
            p.Controls.Add(nChance);
            var bAdd = Btn("Tum listelere EKLE", 180); bAdd.Left = 176; bAdd.Top = y - 1; bAdd.Click += (s, e) => AddItem();
            p.Controls.Add(bAdd); y += 32;
            p.Controls.Add(new Label { Left = 8, Top = y, Width = 400, Height = 30, ForeColor = Color.Silver,
                Text = "Listede zaten varsa sansi guncellenir, yoksa 3-5. satirlardan ilk bos olana konur." }); y += 32;
            chkAllTables = new CheckBox { Text = "Seviye / haritaya bakma, TUM listelerden", Left = 8, Top = y, Width = 260 };
            p.Controls.Add(chkAllTables); y += 24;
            chkFromGroups = new CheckBox { Text = "Esya gruplarindan da cikar", Left = 8, Top = y, Width = 260, Checked = true };
            p.Controls.Add(chkFromGroups);
            var bRem = Btn("Bu esyayi CIKAR", 140); bRem.Left = 270; bRem.Top = y - 14; bRem.Click += (s, e) => RemoveItem();
            p.Controls.Add(bRem); y += 40;

            p.Controls.Add(Title("Her yerde degistir", y)); y += 24;
            p.Controls.Add(new Label { Text = "Yukaridaki esya yerine:", Left = 8, Top = y + 3, Width = 150 });
            nReplaceTo = new NumericUpDown { Left = 160, Top = y, Width = 110, Minimum = 1, Maximum = 999999999, Value = 1 };
            p.Controls.Add(nReplaceTo);
            var bRep = Btn("Degistir", 120); bRep.Left = 280; bRep.Top = y - 1; bRep.Click += (s, e) => ReplaceItem();
            p.Controls.Add(bRep); y += 30;
            p.Controls.Add(new Label { Left = 8, Top = y, Width = 400, Height = 30, ForeColor = Color.Silver,
                Text = "Tum drop listelerinde ve TUM esya gruplarinda o esya bu esyayla degisir (seviye / harita bakilmaz)." }); y += 34;

            p.Controls.Add(Title("Dusme sanslari", y)); y += 24;
            p.Controls.Add(new Label { Text = "Yeni sans = eski x", Left = 8, Top = y + 3, Width = 120 });
            nChanceScale = new NumericUpDown { Left = 130, Top = y, Width = 70, Minimum = 1, Maximum = 1000, Value = 100 };
            p.Controls.Add(nChanceScale);
            p.Controls.Add(new Label { Text = "%", Left = 204, Top = y + 3, Width = 20 });
            var bCh = Btn("Sanslari uygula", 150); bCh.Left = 230; bCh.Top = y - 1; bCh.Click += (s, e) => ScaleChances();
            p.Controls.Add(bCh); y += 30;
            p.Controls.Add(new Label { Left = 8, Top = y, Width = 400, Height = 30, ForeColor = Color.Silver,
                Text = "Ornek: 150 = her sey %50 daha cok duser, 50 = yari yariya. En fazla %100." }); y += 36;

            p.Controls.Add(Title("Para (Noah)", y)); y += 24;
            p.Controls.Add(new Label { Text = "Degisim:", Left = 8, Top = y + 3, Width = 70 });
            nMoneyScale = new NumericUpDown { Left = 80, Top = y, Width = 70, Minimum = -100, Maximum = 1000, Value = 15 };
            p.Controls.Add(nMoneyScale);
            p.Controls.Add(new Label { Text = "%", Left = 154, Top = y + 3, Width = 20 });
            var bMo = Btn("Parayi uygula", 150); bMo.Left = 230; bMo.Top = y - 1; bMo.Click += (s, e) => ScaleMoney();
            p.Controls.Add(bMo); y += 30;
            p.Controls.Add(new Label { Left = 8, Top = y, Width = 400, Height = 44, ForeColor = Color.Silver,
                Text = "Ornek: 15 = butun moblarda para %15 artar, -20 = %20 azalir.\r\nSunucu tek seferde en fazla 32000 Noah dusurur." }); y += 48;
            p.Controls.Add(new Label { Left = 8, Top = y, Width = 400, Height = 44, ForeColor = Color.FromArgb(230, 170, 90),
                Text = "Hepsi geri alinabilir: Droplar sekmesindeki 'Tum droplari orijinale dondur'\r\neditorle ilk degisiklikten onceki hale getirir." });
            return p;
        }

        Label Title(string t, int y) { return new Label { Text = t, Left = 8, Top = y, Width = 400, ForeColor = Gold, Font = new Font("Segoe UI", 10f, FontStyle.Bold) }; }

        Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        void Info(string s) { lblInfo.Text = s; }

        void Fail(Exception ex, string what)
        {
            MessageBox.Show(what + "\r\n\r\n" + ex.Message, "Toplu", MessageBoxButtons.OK, MessageBoxIcon.Error);
            Info("HATA: " + what);
        }

        bool Ready() { if (_bulk == null) { Info("Once ustten 'Baglan' tusuna bas."); return false; } return true; }

        bool Ask(string s) { return MessageBox.Show(s, "Toplu", MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes; }

        // ================= isimler / simgeler =================
        void ResolveNames(IEnumerable<int> ids)
        {
            var missing = ids.Where(x => x > 0 && !_names.ContainsKey(x)).Distinct().ToList();
            if (missing.Count == 0 || _db == null) return;
            foreach (var kv in _db.GetItems(missing)) _names[kv.Key] = kv.Value.Name;
        }

        string NameOf(int id)
        {
            if (id == 0) return "(bos)";
            string n; return _names.TryGetValue(id, out n) ? n : "!! ITEM tablosunda yok";
        }

        Image SmallIcon(int id)
        {
            var b = id > 0 ? IconOf(id) : null;
            if (b == null) return new Bitmap(1, 1);
            var r = new Bitmap(32, 32);
            using (var g = Graphics.FromImage(r))
            {
                float uv = 45f / 64f;
                g.DrawImage(b, new Rectangle(0, 0, 32, 32), new RectangleF(0, 0, b.Width * uv, b.Height * uv), GraphicsUnit.Pixel);
            }
            return r;
        }

        // ================= gruplar =================
        void LoadGroups()
        {
            try
            {
                _allGroups = _bulk.ListGroups();
                ResolveNames(_allGroups.SelectMany(g => g.Items));
                FillGroupList();
                Info(_allGroups.Count + " esya grubu. Uzerine gelince esyanin resmi ve bilgisi cikar.");
            }
            catch (Exception ex) { Fail(ex, "Gruplar okunamadi."); }
        }

        void FillGroupList()
        {
            string f = tbGroupFilter == null ? "" : tbGroupFilter.Text.Trim();
            _loading = true;
            lvGroups.BeginUpdate();
            lvGroups.Items.Clear();
            foreach (var g in _allGroups)
            {
                if (f.Length > 0 && !g.Items.Any(x => x != 0 && (x.ToString().Contains(f) ||
                        (_names.ContainsKey(x) && _names[x].IndexOf(f, StringComparison.OrdinalIgnoreCase) >= 0)))) continue;
                var first = string.Join(", ", g.Items.Where(x => x != 0).Distinct().Take(4).Select(x => { string n; return _names.TryGetValue(x, out n) ? n : x.ToString(); }).ToArray());
                var li = new ListViewItem(new[] { g.Num.ToString(), g.Filled.ToString(), g.UsedBy.ToString(), first }) { Tag = g };
                if (_group != null && g.Num == _group.Num) li.Selected = true;
                lvGroups.Items.Add(li);
            }
            lvGroups.EndUpdate();
            _loading = false;
        }

        void ClearGroup()
        {
            if (_group == null) { Info("Once bir grup sec."); return; }
            if (!Ask("Grup " + _group.Num + " icindeki 30 yuvanin hepsi bosaltilsin mi? (GRUBU KAYDET'e basinca yazilir)")) return;
            for (int i = 0; i < DropDb.GroupSize; i++) { _group.Items[i] = 0; RefreshSlot(i); }
            _groupDirty = true;
            UpdateGroupLabel();
        }

        void FillEmptySlots()
        {
            if (_group == null) { Info("Once soldan bir grup sec."); return; }
            var picked = lvItems.SelectedItems.Cast<ListViewItem>().Select(li => li.Tag as ItemRow).Where(x => x != null).ToList();
            if (picked.Count == 0) { Info("Sagdaki listeden bir ya da daha cok esya sec (Ctrl / Shift)."); return; }
            int put = 0;
            foreach (var it in picked)
            {
                int k = Array.IndexOf(_group.Items, 0);
                if (k < 0) break;
                _group.Items[k] = it.Num; _names[it.Num] = it.Name; RefreshSlot(k); put++;
            }
            if (put > 0) _groupDirty = true;
            UpdateGroupLabel();
            Info(put + " esya bos yuvalara kondu" + (put < picked.Count ? " (yer kalmadi, " + (picked.Count - put) + " esya konamadi)" : "") + ". GRUBU KAYDET'e bas.");
        }

        short ZoneSel()
        {
            var z = cbZone == null ? null : cbZone.SelectedItem as ZoneRow;
            return z == null ? (short)0 : z.ZoneNo;
        }

        string RangeText()
        {
            var z = cbZone == null ? null : cbZone.SelectedItem as ZoneRow;
            return "seviye " + Lmin + "-" + Lmax + (z != null ? ", harita " + z : "");
        }

        void ShowMobList()
        {
            if (!Ready()) return;
            try
            {
                var l = _bulk.MobsInRange(Lmin, Lmax, 2000);
                var f = new Form { Text = "Secime giren moblar (" + RangeText() + ")", Width = 560, Height = 600, StartPosition = FormStartPosition.CenterParent };
                f.Controls.Add(new TextBox { Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, Dock = DockStyle.Fill,
                    Font = new Font("Consolas", 9f), Text = l.Count + " mob\r\n\r\n" + string.Join("\r\n", l.ToArray()) });
                f.ShowDialog(this);
            }
            catch (Exception ex) { Fail(ex, "Mob listesi okunamadi."); }
        }

        void ReplaceItem()
        {
            if (!Ready()) return;
            int a = (int)nBulkItem.Value, b = (int)nReplaceTo.Value;
            ResolveNames(new[] { a, b });
            if (a <= 0 || b <= 0 || a == b) { MessageBox.Show("Ustteki 'Esya no' degistirilecek esya, buradaki yeni esya olmali (ikisi farkli).", "Toplu"); return; }
            if (NameOf(b).StartsWith("!!")) { MessageBox.Show(b + " numarali esya ITEM tablosunda yok.", "Toplu"); return; }
            if (!Ask(NameOf(a) + " (" + a + ") her yerde " + NameOf(b) + " (" + b + ") ile degissin mi?")) return;
            try
            {
                int tb, gr;
                _bulk.ReplaceItem(a, b, out tb, out gr);
                Info(tb + " drop listesinde, " + gr + " grupta degisti. Sunucuyu yeniden baslat.");
                LoadGroups();
            }
            catch (Exception ex) { Fail(ex, "Degistirilemedi, hicbir sey degismedi."); }
        }

        void ShowGroup(GroupRow g)
        {
            _group = new GroupRow { Num = g.Num, UsedBy = g.UsedBy, Items = (int[])g.Items.Clone() };
            _groupDirty = false;
            ResolveNames(_group.Items);
            _loading = true;
            gSlots.Rows.Clear();
            for (int i = 0; i < DropDb.GroupSize; i++) gSlots.Rows.Add(i + 1, SmallIcon(_group.Items[i]), _group.Items[i].ToString(), NameOf(_group.Items[i]));
            _loading = false;
            UpdateGroupLabel();
        }

        void UpdateGroupLabel()
        {
            if (_group == null) { lblGroup.Text = "Soldan bir grup sec ya da 'Yeni grup'."; return; }
            lblGroup.Text = "Grup " + _group.Num + ": " + _group.Filled + " / 30 yuva dolu, " + _group.UsedBy + " drop listesi kullaniyor." +
                            "\r\nDrop listesinde bu grubun sansi tutarsa 30 yuvadan biri rastgele secilir (bos yuva = hicbir sey).";
            btnSaveGroup.Text = _groupDirty ? "GRUBU KAYDET *" : "GRUBU KAYDET";
            btnSaveGroup.BackColor = _groupDirty ? Color.FromArgb(170, 110, 20) : Color.FromArgb(120, 90, 30);
        }

        void RefreshSlot(int i)
        {
            _loading = true;
            var r = gSlots.Rows[i];
            r.Cells[1].Value = SmallIcon(_group.Items[i]);
            r.Cells[2].Value = _group.Items[i].ToString();
            r.Cells[3].Value = NameOf(_group.Items[i]);
            r.Cells[3].Style.ForeColor = NameOf(_group.Items[i]).StartsWith("!!") ? Color.OrangeRed : Color.White;
            _loading = false;
        }

        void SlotEdited(int row)
        {
            if (_loading || _group == null || row < 0) return;
            int v;
            if (!int.TryParse(Convert.ToString(gSlots.Rows[row].Cells[2].Value).Trim(), NumberStyles.Integer, CultureInfo.InvariantCulture, out v) || v < 0)
                Info("Esya numarasi 0 veya pozitif tam sayi olmali.");
            else if (v != _group.Items[row]) { _group.Items[row] = v; ResolveNames(new[] { v }); _groupDirty = true; UpdateGroupLabel(); }
            RefreshSlot(row);
        }

        void NewGroup()
        {
            if (!Ready()) return;
            try
            {
                _group = new GroupRow { Num = _bulk.NextFreeGroup() };
                _groupDirty = true;
                _loading = true;
                gSlots.Rows.Clear();
                for (int i = 0; i < DropDb.GroupSize; i++) gSlots.Rows.Add(i + 1, SmallIcon(0), "0", "(bos)");
                _loading = false;
                UpdateGroupLabel();
                Info("Yeni grup " + _group.Num + ". Sagdan esya arayip yuvalara koy, sonra GRUBU KAYDET. Drop listesinde kullanmak icin Droplar sekmesinde satir 1 veya 2'ye bu numarayi yaz.");
            }
            catch (Exception ex) { Fail(ex, "Yeni grup numarasi alinamadi."); }
        }

        void CopyGroup()
        {
            if (!Ready() || _group == null) return;
            try
            {
                var items = (int[])_group.Items.Clone();
                _group = new GroupRow { Num = _bulk.NextFreeGroup(), Items = items };
                _groupDirty = true;
                for (int i = 0; i < DropDb.GroupSize; i++) RefreshSlot(i);
                UpdateGroupLabel();
                Info("Kopya grup " + _group.Num + " (henuz kaydedilmedi).");
            }
            catch (Exception ex) { Fail(ex, "Kopyalanamadi."); }
        }

        void DeleteGroup()
        {
            if (!Ready() || _group == null) return;
            string warn = _group.UsedBy > 0 ? "DIKKAT: " + _group.UsedBy + " drop listesi bu grubu kullaniyor, o satirlardan artik bir sey dusmez.\r\n\r\n" : "";
            if (!Ask(warn + "Grup " + _group.Num + " silinsin mi?")) return;
            try { _bulk.DeleteGroup(_group.Num); _group = null; _groupDirty = false; gSlots.Rows.Clear(); UpdateGroupLabel(); LoadGroups(); Info("Grup silindi."); }
            catch (Exception ex) { Fail(ex, "Silinemedi."); }
        }

        void SaveGroup()
        {
            if (!Ready() || _group == null) return;
            gSlots.EndEdit();
            try
            {
                var existing = new DropDb(_db.ConnectionString).ExistingItems(_group.Items);
                var bad = _group.Items.Where(x => x > 0 && !existing.Contains(x)).Distinct().ToList();
                if (bad.Count > 0) { MessageBox.Show("Bu esyalar ITEM tablosunda yok, duzelt:\r\n" + string.Join(", ", bad.Select(x => x.ToString()).ToArray()), "Gruplar"); return; }
                if (_group.UsedBy > 1 && !Ask("Bu grubu " + _group.UsedBy + " drop listesi kullaniyor, hepsi degisecek. Kaydedilsin mi?")) return;
                bool b = _bulk.SaveGroup(_group.Num, _group.Items);
                _groupDirty = false;
                UpdateGroupLabel();
                LoadGroups();
                Info("Grup " + _group.Num + " kaydedildi" + (b ? " (ilk kayit: droplarin yedegi alindi)" : "") + ".");
            }
            catch (Exception ex) { Fail(ex, "Kaydedilemedi, hicbir sey degismedi."); }
        }

        // ================= esya arama =================
        void SearchItems()
        {
            if (_db == null) return;
            try
            {
                lvItems.BeginUpdate();
                lvItems.Items.Clear();
                foreach (var it in _db.SearchItems(tbItem.Text.Trim(), null))
                {
                    _names[it.Num] = it.Name;
                    string key = it.Num.ToString();
                    if (!ilItems.Images.ContainsKey(key)) ilItems.Images.Add(key, SmallIcon(it.Num));
                    lvItems.Items.Add(new ListViewItem(new[] { it.Name, it.Num.ToString() }, key) { Tag = it, ToolTipText = ItemInfo.Describe(it, null) });
                }
                lvItems.EndUpdate();
            }
            catch (Exception ex) { lvItems.EndUpdate(); Fail(ex, "Esya aranamadi."); }
        }

        ItemRow PickedItem() { return lvItems.SelectedItems.Count == 0 ? null : (ItemRow)lvItems.SelectedItems[0].Tag; }

        void PutInGroup()
        {
            var it = PickedItem();
            if (it == null || _group == null) { Info("Once bir grup ve sagdaki listeden bir esya sec."); return; }
            int row = gSlots.CurrentRow != null ? gSlots.CurrentRow.Index : Array.IndexOf(_group.Items, 0);
            if (row < 0) { Info("Bos yuva yok, once bir yuva sec."); return; }
            _group.Items[row] = it.Num;
            _groupDirty = true;
            RefreshSlot(row);
            UpdateGroupLabel();
            if (row + 1 < DropDb.GroupSize) gSlots.CurrentCell = gSlots.Rows[row + 1].Cells[2];
        }

        void UseForBulk()
        {
            var it = PickedItem();
            if (it == null) { Info("Sagdaki listeden bir esya sec."); return; }
            nBulkItem.Value = it.Num;
        }

        void UpdateBulkItemName()
        {
            int id = (int)nBulkItem.Value;
            if (id > 0) ResolveNames(new[] { id });
            lblBulkItem.Text = id == 0 ? "" : NameOf(id);
        }

        // ================= toplu islemler =================
        int Lmin { get { return (int)Math.Min(nLmin.Value, nLmax.Value); } }
        int Lmax { get { return (int)Math.Max(nLmin.Value, nLmax.Value); } }

        BulkDb.Preview UpdatePreview()
        {
            if (_bulk == null) return null;
            try
            {
                var p = _bulk.PreviewRange(Lmin, Lmax);
                lblPreview.Text = RangeText() + ": " + p.Mobs + " mob, " + p.Tables + " drop listesi." +
                                  (p.MobsNoTable > 0 ? " (" + p.MobsNoTable + " mobun listesi yok, onlara esya eklenmez.)" : "") +
                                  (p.OutsideMobs > 0 ? "\r\nDIKKAT: bu listeleri araligin disindaki " + p.OutsideMobs + " mob da kullaniyor, onlar da degisir." : "");
                return p;
            }
            catch (Exception ex) { lblPreview.Text = "Onizleme hatasi: " + ex.Message; return null; }
        }

        void AddItem()
        {
            if (!Ready()) return;
            int id = (int)nBulkItem.Value;
            ResolveNames(new[] { id });
            if (id <= 0 || NameOf(id).StartsWith("!!")) { MessageBox.Show("Gecerli bir esya numarasi yaz (ITEM tablosunda olmali).", "Toplu"); return; }
            var p = UpdatePreview();
            short chance = (short)Math.Round(nChance.Value * 100);
            if (!Ask(NameOf(id) + " (" + id + "), %" + nChance.Value + " sansla " + RangeText() + " icindeki " +
                     (p != null ? p.Tables.ToString() : "?") + " drop listesine eklensin mi?")) return;
            try
            {
                int changed;
                int full = _bulk.AddItemToTables(Lmin, Lmax, id, chance, out changed);
                Info(changed + " liste guncellendi." + (full > 0 ? " " + full + " listede bos satir (3-5) yoktu, onlara eklenmedi." : "") + " Sunucuyu yeniden baslat.");
                if (full > 0) MessageBox.Show(full + " drop listesinde 3, 4 ve 5. satirlar dolu oldugu icin esya eklenemedi.\r\nOnlari Droplar sekmesinden elle duzenleyebilirsin.", "Toplu");
            }
            catch (Exception ex) { Fail(ex, "Eklenemedi, hicbir sey degismedi."); }
        }

        void RemoveItem()
        {
            if (!Ready()) return;
            int id = (int)nBulkItem.Value;
            if (id <= 0) { MessageBox.Show("Esya numarasi yaz.", "Toplu"); return; }
            ResolveNames(new[] { id });
            string where = chkAllTables.Checked ? "TUM drop listelerinden" : RangeText() + " listelerinden";
            if (!Ask(NameOf(id) + " (" + id + ") " + where + (chkFromGroups.Checked ? " ve TUM esya gruplarindan" : "") + " cikarilsin mi?")) return;
            try
            {
                int t, g;
                _bulk.RemoveItem(Lmin, Lmax, chkAllTables.Checked, id, chkFromGroups.Checked, out t, out g);
                Info(t + " listeden" + (chkFromGroups.Checked ? ", " + g + " gruptan" : "") + " cikarildi. Sunucuyu yeniden baslat.");
                if (chkFromGroups.Checked) LoadGroups();
            }
            catch (Exception ex) { Fail(ex, "Cikarilamadi, hicbir sey degismedi."); }
        }

        void ScaleChances()
        {
            if (!Ready()) return;
            int f = (int)nChanceScale.Value;
            if (f == 100) { Info("100 = degisiklik yok."); return; }
            var p = UpdatePreview();
            if (!Ask(RangeText() + " icindeki " + (p != null ? p.Tables.ToString() : "?") + " drop listesindeki tum sanslar %" + f + " ile carpilsin mi?")) return;
            try { int n = _bulk.ScaleChances(Lmin, Lmax, f); Info(n + " liste guncellendi. Sunucuyu yeniden baslat."); }
            catch (Exception ex) { Fail(ex, "Uygulanamadi, hicbir sey degismedi."); }
        }

        void ScaleMoney()
        {
            if (!Ready()) return;
            int d = (int)nMoneyScale.Value;
            if (d == 0) { Info("0 = degisiklik yok."); return; }
            if (!Ask(RangeText() + " icindeki tum moblarin parasi %" + (d > 0 ? "+" : "") + d + " degissin mi?")) return;
            try { int n = _bulk.ScaleMoney(Lmin, Lmax, 100 + d); Info(n + " mobun parasi degisti. Sunucuyu yeniden baslat."); }
            catch (Exception ex) { Fail(ex, "Uygulanamadi, hicbir sey degismedi."); }
        }
    }
}
