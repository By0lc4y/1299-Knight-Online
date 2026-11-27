using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    public class MainForm : Form
    {
        static readonly string[] EquipNames = {
            "Sag kupe", "Kask", "Sol kupe", "Kolye", "Zirh (gogus)", "Omuz / pelerin", "Sag el",
            "Kemer", "Sol el", "Sag yuzuk", "Pantolon", "Sol yuzuk", "Eldiven", "Ayakkabi" };

        static readonly Dictionary<int, string> ZoneNames = new Dictionary<int, string> {
            {1, "Luferson Kalesi (Karus)"}, {2, "El Morad Kalesi"}, {11, "Karus Eslant"},
            {12, "El Morad Eslant"}, {21, "Moradon"}, {30, "Delos"}, {48, "Arena"} };

        class AuthOpt { public byte V; public string T; public override string ToString() { return T; } }
        class ZoneOpt { public ZoneStart Z; public override string ToString() {
            string n; return Z.ZoneId + " - " + (ZoneNames.TryGetValue(Z.ZoneId, out n) ? n : "Bolge " + Z.ZoneId); } }

        Db _db;
        CharInfo _cur;
        Dictionary<int, ItemRow> _names = new Dictionary<int, ItemRow>();
        bool _dirty;

        TextBox tbServer, tbCharFilter, tbItemSearch;
        CheckBox cbSqlLogin;
        ListBox lbChars, lbItems;
        Label lblInfo, lblStatus;
        NumericUpDown nLevel, nExp, nGold, nNp, nStr, nSta, nDex, nInt, nCha, nPts, nCount, nDur;
        ComboBox cbAuth, cbZone;
        DataGridView grid;
        Button btnSave;

        public MainForm()
        {
            Text = "Myko Karakter Editoru";
            Font = new Font("Segoe UI", 9f);
            Size = new Size(1000, 700);
            MinimumSize = new Size(900, 600);
            StartPosition = FormStartPosition.CenterScreen;

            // --- ust: baglanti ---
            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 36, Padding = new Padding(6) };
            top.Controls.Add(new Label { Text = "SQL sunucu:", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            tbServer = new TextBox { Text = @".\SQLEXPRESS", Width = 160 };
            top.Controls.Add(tbServer);
            cbSqlLogin = new CheckBox { Text = "knight / knight ile baglan", AutoSize = true, Margin = new Padding(10, 4, 0, 0) };
            top.Controls.Add(cbSqlLogin);
            var btnConnect = new Button { Text = "Baglan", Width = 90 };
            btnConnect.Click += (s, e) => Connect();
            top.Controls.Add(btnConnect);

            // --- sol: karakter listesi ---
            var left = new Panel { Dock = DockStyle.Left, Width = 220, Padding = new Padding(6) };
            tbCharFilter = new TextBox { Dock = DockStyle.Top };
            tbCharFilter.TextChanged += (s, e) => RefreshChars();
            lbChars = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false };
            lbChars.SelectedIndexChanged += (s, e) => LoadSelected();
            left.Controls.Add(lbChars);
            left.Controls.Add(tbCharFilter);
            left.Controls.Add(new Label { Text = "Karakter ara:", Dock = DockStyle.Top, Height = 18 });

            // --- alt: kaydet ---
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 46, Padding = new Padding(6) };
            btnSave = new Button { Text = "KAYDET", Dock = DockStyle.Right, Width = 160, Enabled = false,
                Font = new Font("Segoe UI", 10f, FontStyle.Bold) };
            btnSave.Click += (s, e) => Save();
            lblStatus = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft,
                Text = "Once 'Baglan' tusuna bas. Duzenlemeden once karakter oyundan CIKMIS olmali." };
            bottom.Controls.Add(lblStatus);
            bottom.Controls.Add(btnSave);

            // --- orta: sekmeler ---
            var tabs = new TabControl { Dock = DockStyle.Fill };
            tabs.TabPages.Add(BuildStatsTab());
            tabs.TabPages.Add(BuildInventoryTab());

            Controls.Add(tabs);
            Controls.Add(left);
            Controls.Add(bottom);
            Controls.Add(top);

            FormClosing += (s, e) => {
                if (_dirty && MessageBox.Show("Kaydedilmemis degisiklikler var. Yine de kapatilsin mi?", Text,
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) e.Cancel = true;
            };
        }

        NumericUpDown Num(decimal min, decimal max)
        {
            var n = new NumericUpDown { Minimum = min, Maximum = max, Width = 140, ThousandsSeparator = true };
            n.ValueChanged += (s, e) => MarkDirty();
            return n;
        }

        TabPage BuildStatsTab()
        {
            var page = new TabPage("Ozellikler");
            var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2, Padding = new Padding(10), AutoScroll = true };
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 200));
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));

            lblInfo = new Label { AutoSize = true, Text = "-", Font = new Font("Segoe UI", 9f, FontStyle.Bold) };
            t.Controls.Add(new Label { Text = "Karakter:", AutoSize = true }, 0, 0);
            t.Controls.Add(lblInfo, 1, 0);

            int row = 1;
            Action<string, Control> add = (label, c) => {
                t.Controls.Add(new Label { Text = label, AutoSize = true, Margin = new Padding(3, 6, 3, 3) }, 0, row);
                t.Controls.Add(c, 1, row);
                row++;
            };
            add("Seviye (1-80)", nLevel = Num(1, 80));
            add("Tecrube (Exp)", nExp = Num(0, int.MaxValue));
            add("Para (Noah)", nGold = Num(0, int.MaxValue));
            add("Ulusal puan (NP)", nNp = Num(0, int.MaxValue));
            add("Guc (STR)", nStr = Num(0, 255));
            add("Dayaniklilik / HP (STA)", nSta = Num(0, 255));
            add("Ceviklik (DEX)", nDex = Num(0, 255));
            add("Zeka (INT)", nInt = Num(0, 255));
            add("Buyu gucu (MP)", nCha = Num(0, 255));
            add("Dagitilmamis puan", nPts = Num(0, 255));

            cbAuth = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 220 };
            cbAuth.Items.AddRange(new object[] {
                new AuthOpt { V = 0, T = "GM (yonetici)" }, new AuthOpt { V = 1, T = "Normal oyuncu" },
                new AuthOpt { V = 11, T = "Sohbet yasakli" }, new AuthOpt { V = 255, T = "Yasakli (ban)" } });
            cbAuth.SelectedIndexChanged += (s, e) => MarkDirty();
            add("Yetki", cbAuth);

            cbZone = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 220 };
            cbZone.SelectedIndexChanged += (s, e) => MarkDirty();
            add("Bolge (isinla)", cbZone);
            t.Controls.Add(new Label { AutoSize = true, ForeColor = Color.DimGray,
                Text = "Bolge degisirse karakter o bolgenin baslangic noktasina konur.\r\nTakilan karakteri kurtarmak icin Moradon'u sec." }, 1, row);

            page.Controls.Add(t);
            return page;
        }

        TabPage BuildInventoryTab()
        {
            var page = new TabPage("Envanter");

            grid = new DataGridView {
                Dock = DockStyle.Fill, ReadOnly = true, AllowUserToAddRows = false, AllowUserToDeleteRows = false,
                SelectionMode = DataGridViewSelectionMode.FullRowSelect, MultiSelect = false, RowHeadersVisible = false,
                AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill, BackgroundColor = SystemColors.Window };
            grid.Columns.Add("slot", "Yuva");
            grid.Columns.Add("num", "Esya no");
            grid.Columns.Add("name", "Esya adi");
            grid.Columns.Add("dur", "Dayaniklilik");
            grid.Columns.Add("cnt", "Adet");
            grid.Columns[0].FillWeight = 60; grid.Columns[1].FillWeight = 50; grid.Columns[2].FillWeight = 140;
            grid.Columns[3].FillWeight = 40; grid.Columns[4].FillWeight = 35;
            grid.SelectionChanged += (s, e) => {
                var sl = SelectedSlot();
                if (sl != null && !sl.IsEmpty) { nCount.Value = Clamp(sl.Count, 1, Db.ItemCountMax); nDur.Value = Clamp(sl.Durability, 0, 32767); }
            };

            var side = new Panel { Dock = DockStyle.Right, Width = 330, Padding = new Padding(6) };
            var searchRow = new Panel { Dock = DockStyle.Top, Height = 28 };
            tbItemSearch = new TextBox { Dock = DockStyle.Fill };
            tbItemSearch.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { SearchItems(); e.SuppressKeyPress = true; } };
            var btnSearch = new Button { Text = "Ara", Dock = DockStyle.Right, Width = 60 };
            btnSearch.Click += (s, e) => SearchItems();
            searchRow.Controls.Add(tbItemSearch);
            searchRow.Controls.Add(btnSearch);

            lbItems = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false };

            var actions = new TableLayoutPanel { Dock = DockStyle.Bottom, Height = 200, ColumnCount = 2 };
            actions.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 45));
            actions.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 55));
            nCount = new NumericUpDown { Minimum = 1, Maximum = Db.ItemCountMax, Value = 1, Width = 100 };
            nDur = new NumericUpDown { Minimum = 0, Maximum = 32767, Value = 0, Width = 100 };
            actions.Controls.Add(new Label { Text = "Adet:", AutoSize = true, Margin = new Padding(3, 6, 3, 3) }, 0, 0);
            actions.Controls.Add(nCount, 1, 0);
            actions.Controls.Add(new Label { Text = "Dayaniklilik:", AutoSize = true, Margin = new Padding(3, 6, 3, 3) }, 0, 1);
            actions.Controls.Add(nDur, 1, 1);
            var bAddFree = new Button { Text = "Bos canta yuvasina ekle", Dock = DockStyle.Fill, Height = 30 };
            var bPut = new Button { Text = "Secili yuvaya koy", Dock = DockStyle.Fill, Height = 30 };
            var bUpd = new Button { Text = "Adet / dayanikliligi guncelle", Dock = DockStyle.Fill, Height = 30 };
            var bDel = new Button { Text = "Secili yuvayi bosalt", Dock = DockStyle.Fill, Height = 30 };
            bAddFree.Click += (s, e) => AddToFree();
            bPut.Click += (s, e) => PutSelected();
            bUpd.Click += (s, e) => UpdateSelected();
            bDel.Click += (s, e) => ClearSelected();
            actions.Controls.Add(bAddFree, 0, 2); actions.SetColumnSpan(bAddFree, 2);
            actions.Controls.Add(bPut, 0, 3); actions.SetColumnSpan(bPut, 2);
            actions.Controls.Add(bUpd, 0, 4); actions.SetColumnSpan(bUpd, 2);
            actions.Controls.Add(bDel, 0, 5); actions.SetColumnSpan(bDel, 2);

            side.Controls.Add(lbItems);
            side.Controls.Add(searchRow);
            side.Controls.Add(new Label { Text = "Esya ara (isim veya numara, Enter):", Dock = DockStyle.Top, Height = 18 });
            side.Controls.Add(actions);

            page.Controls.Add(grid);
            page.Controls.Add(side);
            return page;
        }

        static decimal Clamp(decimal v, decimal min, decimal max) { return v < min ? min : (v > max ? max : v); }

        void MarkDirty() { if (_cur != null && !_loading) { _dirty = true; btnSave.Text = "KAYDET *"; } }
        bool _loading;

        void Status(string s) { lblStatus.Text = s; }

        void Error(Exception ex, string what)
        {
            MessageBox.Show(what + "\r\n\r\n" + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            Status("HATA: " + what);
        }

        void Connect()
        {
            try
            {
                Cursor = Cursors.WaitCursor;
                _db = cbSqlLogin.Checked ? new Db(tbServer.Text.Trim(), "knight", "knight") : new Db(tbServer.Text.Trim(), null, null);
                _db.Test();
                cbZone.Items.Clear();
                foreach (var z in _db.GetZones()) cbZone.Items.Add(new ZoneOpt { Z = z });
                RefreshChars();
                Status("Baglandi. Soldan bir karakter sec.");
            }
            catch (Exception ex) { _db = null; Error(ex, "Veritabanina baglanilamadi. SQL Server acik mi, sunucu adi dogru mu?"); }
            finally { Cursor = Cursors.Default; }
        }

        void RefreshChars()
        {
            if (_db == null) return;
            try
            {
                var sel = lbChars.SelectedItem as string;
                lbChars.BeginUpdate();
                lbChars.Items.Clear();
                foreach (var n in _db.ListCharacters(tbCharFilter.Text.Trim())) lbChars.Items.Add(n);
                lbChars.EndUpdate();
                if (sel != null && lbChars.Items.Contains(sel)) { _suppressLoad = true; lbChars.SelectedItem = sel; _suppressLoad = false; }
            }
            catch (Exception ex) { Error(ex, "Karakter listesi okunamadi."); }
        }
        bool _suppressLoad;

        void LoadSelected()
        {
            if (_suppressLoad) return;
            var name = lbChars.SelectedItem as string;
            if (name == null || _db == null) return;
            if (_cur != null && _cur.Name == name) return;
            if (_dirty && MessageBox.Show(_cur.Name + " icin kaydedilmemis degisiklikler var. Kaydetmeden devam edilsin mi?", Text,
                MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
            {
                _suppressLoad = true; lbChars.SelectedItem = _cur.Name; _suppressLoad = false;
                return;
            }
            try
            {
                var ci = _db.Load(name);
                if (ci == null) { Status("Karakter bulunamadi."); return; }
                _cur = ci;
                _names = _db.GetItems(ci.Slots.Select(x => x.ItemId));
                ShowChar();
                var online = _db.IsOnline(name);
                Status(online
                    ? "DIKKAT: " + name + " oyunda gorunuyor. Kaydetmeden once oyundan cik, yoksa degisiklikler silinir."
                    : name + " yuklendi.");
            }
            catch (Exception ex) { Error(ex, "Karakter okunamadi."); }
        }

        static string ClassName(short cls)
        {
            int c = cls % 100;
            string b = (c == 1 || c == 5 || c == 6) ? "Savasci" : (c == 2 || c == 7 || c == 8) ? "Rogue"
                : (c == 3 || c == 9 || c == 10) ? "Buyucu" : (c == 4 || c == 11 || c == 12) ? "Rahip" : "?";
            return b + (c >= 5 ? " (usta)" : "") + " [" + cls + "]";
        }

        void ShowChar()
        {
            _loading = true;
            var c = _cur;
            lblInfo.Text = c.Name + "   |   Hesap: " + (c.Account == "" ? "?" : c.Account) + "   |   " +
                (c.Nation == 1 ? "Karus" : c.Nation == 2 ? "El Morad" : "Ulus yok") + "   |   " + ClassName(c.Class);
            nLevel.Value = Clamp(c.Level, 1, 80);
            nExp.Value = Clamp(c.Exp, 0, int.MaxValue);
            nGold.Value = Clamp(c.Gold, 0, int.MaxValue);
            nNp.Value = Clamp(c.Loyalty, 0, int.MaxValue);
            nStr.Value = c.Str; nSta.Value = c.Sta; nDex.Value = c.Dex; nInt.Value = c.Intel; nCha.Value = c.Cha;
            nPts.Value = c.Points;

            cbAuth.SelectedIndex = -1;
            var known = cbAuth.Items.Cast<AuthOpt>().FirstOrDefault(a => a.V == c.Authority);
            if (known == null) { known = new AuthOpt { V = c.Authority, T = "Diger (" + c.Authority + ")" }; cbAuth.Items.Add(known); }
            cbAuth.SelectedItem = known;

            cbZone.SelectedItem = cbZone.Items.Cast<ZoneOpt>().FirstOrDefault(z => z.Z.ZoneId == c.Zone);

            FillGrid();
            _dirty = false;
            btnSave.Text = "KAYDET";
            btnSave.Enabled = true;
            _loading = false;
        }

        void FillGrid()
        {
            int keep = grid.CurrentRow != null ? grid.CurrentRow.Index : 0;
            grid.Rows.Clear();
            for (int i = 0; i < Db.SlotTotal; i++)
            {
                var s = _cur.Slots[i];
                string slot = i < Db.EquipSlots ? EquipNames[i] : "Canta " + (i - Db.EquipSlots + 1);
                ItemRow it;
                string name = s.IsEmpty ? "" : (_names.TryGetValue(s.ItemId, out it) ? it.Name : "(bilinmeyen esya)");
                int r = grid.Rows.Add(slot, s.IsEmpty ? "" : s.ItemId.ToString(), name,
                    s.IsEmpty ? "" : s.Durability.ToString(), s.IsEmpty ? "" : s.Count.ToString());
                if (i < Db.EquipSlots) grid.Rows[r].DefaultCellStyle.BackColor = Color.FromArgb(240, 245, 255);
            }
            if (keep < grid.Rows.Count) { grid.CurrentCell = grid.Rows[keep].Cells[0]; }
        }

        InvSlot SelectedSlot()
        {
            if (_cur == null || grid.CurrentRow == null) return null;
            return _cur.Slots[grid.CurrentRow.Index];
        }

        void SearchItems()
        {
            if (_db == null) return;
            try
            {
                lbItems.BeginUpdate();
                lbItems.Items.Clear();
                foreach (var it in _db.SearchItems(tbItemSearch.Text.Trim())) lbItems.Items.Add(it);
                lbItems.EndUpdate();
                Status(lbItems.Items.Count + " esya bulundu (en fazla 500 gosterilir).");
            }
            catch (Exception ex) { Error(ex, "Esya aranamadi."); }
        }

        ItemRow PickedItem()
        {
            var it = lbItems.SelectedItem as ItemRow;
            if (it == null) MessageBox.Show("Once sagdaki listeden bir esya sec.", Text);
            return it;
        }

        void Place(int idx, ItemRow it)
        {
            var s = _cur.Slots[idx];
            s.ItemId = it.Num;
            s.Durability = it.Duration;
            s.Count = it.Countable != 0 ? (short)nCount.Value : (short)1;
            s.Serial = 0; // sunucu ilk tasimada yeni seri numarasi verir
            _names[it.Num] = it;
            FillGrid();
            grid.CurrentCell = grid.Rows[idx].Cells[0];
            MarkDirty();
        }

        void AddToFree()
        {
            if (_cur == null) return;
            var it = PickedItem(); if (it == null) return;
            for (int i = Db.EquipSlots; i < Db.SlotTotal; i++)
                if (_cur.Slots[i].IsEmpty) { Place(i, it); Status(it.Name + " -> Canta " + (i - Db.EquipSlots + 1)); return; }
            MessageBox.Show("Canta dolu, once bir yuvayi bosalt.", Text);
        }

        void PutSelected()
        {
            if (_cur == null || grid.CurrentRow == null) return;
            var it = PickedItem(); if (it == null) return;
            int idx = grid.CurrentRow.Index;
            if (idx < Db.EquipSlots && MessageBox.Show(
                "Bu bir kusanma yuvasi (" + EquipNames[idx] + "). Esya bu yuvaya uygun degilse oyunda sorun cikabilir. Devam?",
                Text, MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            if (!_cur.Slots[idx].IsEmpty && MessageBox.Show("Yuvadaki esyanin yerine konsun mu?", Text,
                MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            Place(idx, it);
        }

        void UpdateSelected()
        {
            var s = SelectedSlot();
            if (s == null || s.IsEmpty) return;
            ItemRow it;
            bool countable = _names.TryGetValue(s.ItemId, out it) && it.Countable != 0;
            s.Count = countable ? (short)nCount.Value : (short)1;
            s.Durability = (short)nDur.Value;
            FillGrid();
            MarkDirty();
        }

        void ClearSelected()
        {
            var s = SelectedSlot();
            if (s == null || s.IsEmpty) return;
            s.ItemId = 0; s.Durability = 0; s.Count = 0; s.Serial = 0;
            FillGrid();
            MarkDirty();
        }

        void Save()
        {
            if (_cur == null || _db == null) return;
            try
            {
                if (_db.IsOnline(_cur.Name) && MessageBox.Show(
                    _cur.Name + " oyunda gorunuyor. Oyundayken kaydedersen, karakter cikinca sunucu eski bilgileri geri yazar.\r\n\r\n" +
                    "Once oyundan cik. Yine de kaydedilsin mi?", Text, MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
                    return;

                var c = _cur;
                c.Level = (byte)nLevel.Value; c.Exp = (int)nExp.Value; c.Gold = (int)nGold.Value; c.Loyalty = (int)nNp.Value;
                c.Str = (byte)nStr.Value; c.Sta = (byte)nSta.Value; c.Dex = (byte)nDex.Value; c.Intel = (byte)nInt.Value;
                c.Cha = (byte)nCha.Value; c.Points = (byte)nPts.Value;
                var a = cbAuth.SelectedItem as AuthOpt; if (a != null) c.Authority = a.V;
                var z = cbZone.SelectedItem as ZoneOpt;
                if (z != null && z.Z.ZoneId != c.Zone)
                {
                    c.Zone = (byte)z.Z.ZoneId;
                    bool elmo = c.Nation == 2;
                    c.PX = (elmo ? z.Z.ElmoX : z.Z.KarusX) * 100;
                    c.PZ = (elmo ? z.Z.ElmoZ : z.Z.KarusZ) * 100;
                    c.PY = 0;
                }
                _db.Save(c);
                _dirty = false;
                btnSave.Text = "KAYDET";
                Status(c.Name + " kaydedildi. Oyuna girince degisiklikleri goreceksin.");
            }
            catch (Exception ex) { Error(ex, "Kaydedilemedi."); }
        }
    }

    static class Program
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
