using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    public class MainForm : Form
    {
        static readonly Dictionary<int, string> ZoneNames = new Dictionary<int, string> {
            {1, "Luferson Kalesi (Karus)"}, {2, "El Morad Kalesi"}, {11, "Karus Eslant"},
            {12, "El Morad Eslant"}, {21, "Moradon"}, {30, "Delos"}, {48, "Arena"} };

        class AuthOpt { public byte V; public string T; public override string ToString() { return T; } }
        class ZoneOpt { public ZoneStart Z; public override string ToString() {
            string n; return Z.ZoneId + " - " + (ZoneNames.TryGetValue(Z.ZoneId, out n) ? n : "Bolge " + Z.ZoneId); } }
        class FilterOpt { public string T; public int[] K; public override string ToString() { return T; } }

        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);

        Db _db;
        ClientData _cd;
        CharInfo _cur;
        readonly Dictionary<int, ItemRow> _items = new Dictionary<int, ItemRow>();
        bool _dirty, _loading, _suppressLoad;

        TextBox tbServer, tbClient, tbCharFilter, tbItemSearch;
        CheckBox cbSqlLogin;
        ListBox lbChars;
        Label lblName, lblInfo, lblStatus, lblClientState;
        NumericUpDown nLevel, nExp, nGold, nNp, nStr, nSta, nDex, nInt, nCha, nPts, nNewCount;
        ComboBox cbAuth, cbZone, cbFilter;
        ListView lvItems;
        ComboBox cbBonus;
        NumericUpDown nMinBonus;
        PictureBox pbItem;
        Label lblItemInfo;
        ItemTipView tipItem;
        CheckBox chkFreeHands;
        ImageList ilItems;
        InventoryView inv;
        Button btnSave;
        DropsTab dropsTab;
        SpawnTab spawnTab;
        BulkTab bulkTab;
        UpgradeTab upgradeTab;
        ComboBox cbTier;
        CheckBox chkMaster;
        NumericUpDown nSkFree, nSk1, nSk2, nSk3, nSkM;
        Label lblSk1, lblSk2, lblSk3, lblSkInfo;
        ServerTab serverTab;
        MobsTab mobsTab;
        TblTab tblTab;

        readonly string[] _args;

        public MainForm(string[] args)
        {
            _args = args ?? new string[0];
            Text = "Myko Karakter Editoru";
            Font = new Font("Segoe UI", 9f);
            Size = new Size(1180, 800);
            MinimumSize = new Size(1000, 700);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;

            Controls.Add(BuildTabs());
            Controls.Add(BuildHeader());
            Controls.Add(BuildLeft());
            Controls.Add(BuildBottom());
            Controls.Add(BuildTop());

            LoadSettings();
            FormClosing += (s, e) => {
                if (_dirty && MessageBox.Show("Kaydedilmemis degisiklikler var. Yine de kapatilsin mi?", Text,
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) { e.Cancel = true; return; }
                SaveSettings();
            };
            Shown += (s, e) => { LoadClientData(); AutoStart(); };
        }

        // ================= yerlesim =================
        Control BuildTop()
        {
            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 40, Padding = new Padding(8, 6, 8, 0), BackColor = PanelBg, WrapContents = false };
            Func<string, Label> L = t => new Label { Text = t, AutoSize = true, Margin = new Padding(0, 6, 4, 0) };
            top.Controls.Add(L("SQL sunucu:"));
            tbServer = new TextBox { Text = @".\SQLEXPRESS", Width = 130 };
            top.Controls.Add(tbServer);
            cbSqlLogin = new CheckBox { Text = "knight/knight", AutoSize = true, Margin = new Padding(6, 5, 12, 0) };
            top.Controls.Add(cbSqlLogin);
            top.Controls.Add(L("Oyun klasoru:"));
            tbClient = new TextBox { Text = @"C:\KOVeri", Width = 200 };
            top.Controls.Add(tbClient);
            var bBrowse = Btn("Sec...", 60);
            bBrowse.Click += (s, e) => {
                using (var d = new FolderBrowserDialog { Description = "Oyunun veri klasorunu sec (icinde UI, Data, Item klasorleri olan)", SelectedPath = tbClient.Text })
                    if (d.ShowDialog(this) == DialogResult.OK) { tbClient.Text = d.SelectedPath; LoadClientData(); }
            };
            top.Controls.Add(bBrowse);
            var bConnect = Btn("Baglan", 90);
            bConnect.Font = new Font(Font, FontStyle.Bold);
            bConnect.Click += (s, e) => { LoadClientData(); Connect(); };
            top.Controls.Add(bConnect);
            lblClientState = new Label { AutoSize = true, Margin = new Padding(10, 6, 0, 0), ForeColor = Color.DarkGray };
            top.Controls.Add(lblClientState);
            return top;
        }

        Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        Control BuildLeft()
        {
            var left = new Panel { Dock = DockStyle.Left, Width = 200, Padding = new Padding(8), BackColor = PanelBg };
            tbCharFilter = new TextBox { Dock = DockStyle.Top };
            tbCharFilter.TextChanged += (s, e) => RefreshChars();
            lbChars = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, BackColor = DarkBg, ForeColor = Color.White,
                BorderStyle = BorderStyle.None, Font = new Font("Segoe UI", 10f), ItemHeight = 20 };
            lbChars.SelectedIndexChanged += (s, e) => LoadSelected();
            left.Controls.Add(lbChars);
            left.Controls.Add(new Panel { Dock = DockStyle.Top, Height = 6 });
            left.Controls.Add(tbCharFilter);
            left.Controls.Add(new Label { Text = "KARAKTERLER  (ara)", Dock = DockStyle.Top, Height = 20, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) });
            return left;
        }

        Control BuildHeader()
        {
            var p = new Panel { Dock = DockStyle.Top, Height = 54, BackColor = Color.FromArgb(40, 36, 32), Padding = new Padding(12, 6, 12, 4) };
            lblName = new Label { Dock = DockStyle.Top, Height = 26, Font = new Font("Segoe UI", 13f, FontStyle.Bold), ForeColor = Gold, Text = "Karakter secilmedi" };
            lblInfo = new Label { Dock = DockStyle.Top, Height = 20, ForeColor = Color.Silver };
            p.Controls.Add(lblInfo);
            p.Controls.Add(lblName);
            return p;
        }

        Control BuildBottom()
        {
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 48, Padding = new Padding(8), BackColor = PanelBg };
            btnSave = new Button { Text = "KAYDET", Dock = DockStyle.Right, Width = 170, Enabled = false, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 11f, FontStyle.Bold) };
            btnSave.FlatAppearance.BorderColor = Gold;
            btnSave.Click += (s, e) => Save();
            lblStatus = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft, ForeColor = Color.Gainsboro,
                Text = "Once 'Baglan' tusuna bas. Duzenlemeden once karakter oyundan CIKMIS olmali." };
            bottom.Controls.Add(lblStatus);
            bottom.Controls.Add(btnSave);
            return bottom;
        }

        Control BuildTabs()
        {
            var tabs = new TabControl { Dock = DockStyle.Fill, Padding = new Point(14, 5) };
            tabs.TabPages.Add(BuildInventoryTab());
            tabs.TabPages.Add(BuildStatsTab());
            tabs.TabPages.Add(BuildGmTab());
            dropsTab = new DropsTab();
            dropsTab.IconOf = id => inv.Icon(id);
            tabs.TabPages.Add(dropsTab);
            bulkTab = new BulkTab();
            bulkTab.IconOf = id => inv.Icon(id);
            ItemHover.Icon = id => inv.Icon(id);
            ItemHover.Lookup = id =>
            {
                var r = Lookup(id);
                if (r == null && _db != null) { var d = _db.GetItems(new[] { id }); if (d.TryGetValue(id, out r)) _items[id] = r; }
                return r;
            };
            tabs.TabPages.Add(bulkTab);
            upgradeTab = new UpgradeTab();
            upgradeTab.NamesOf = ids => _db == null ? new Dictionary<int, string>() : _db.GetItems(ids).ToDictionary(kv => kv.Key, kv => kv.Value.Name);
            upgradeTab.ClientOf = () => _cd;
            tabs.TabPages.Add(upgradeTab);
            spawnTab = new SpawnTab();
            tabs.TabPages.Add(spawnTab);
            mobsTab = new MobsTab();
            tabs.TabPages.Add(mobsTab);
            tblTab = new TblTab();
            tblTab.RootOf = () => _cd != null ? _cd.Root : null;
            tabs.TabPages.Add(tblTab);
            serverTab = new ServerTab(Path.GetDirectoryName(SettingsPath));
            tabs.TabPages.Add(serverTab);
            return tabs;
        }

        TabPage BuildInventoryTab()
        {
            var page = new TabPage("  Envanter  ") { BackColor = DarkBg };

            var invHost = new Panel { Dock = DockStyle.Left, Width = 390, AutoScroll = true, BackColor = DarkBg, Padding = new Padding(10) };
            inv = new InventoryView { Location = new Point(10, 10) };
            inv.Lookup = Lookup;
            inv.ClassLabel = c => ClassName(c);
            inv.NewItemCount = () => (int)nNewCount.Value;
            inv.Changed += () => { MarkDirty(); };
            inv.Message += m => Status(m);
            inv.EditRequested += EditSlot;
            invHost.Controls.Add(inv);

            var side = new Panel { Dock = DockStyle.Fill, Padding = new Padding(10), BackColor = DarkBg };
            var title = new Label { Text = "ESYA EKLE", Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) };

            var row1 = new TableLayoutPanel { Dock = DockStyle.Top, Height = 32, ColumnCount = 3 };
            row1.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 220));
            row1.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            row1.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 70));
            cbFilter = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Dock = DockStyle.Fill };
            foreach (var f in ItemInfo.Filters) cbFilter.Items.Add(new FilterOpt { T = f.Key, K = f.Value });
            cbFilter.SelectedIndex = 0;
            cbFilter.SelectedIndexChanged += (s, e) => SearchItems();
            tbItemSearch = new TextBox { Dock = DockStyle.Fill };
            tbItemSearch.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { SearchItems(); e.SuppressKeyPress = true; } };
            var bSearch = Btn("Ara", 64);
            bSearch.Dock = DockStyle.Fill;
            bSearch.Click += (s, e) => SearchItems();
            row1.Controls.Add(cbFilter, 0, 0); row1.Controls.Add(tbItemSearch, 1, 0); row1.Controls.Add(bSearch, 2, 0);

            // Ozellige gore arama: STR, HP, ates hasari ... (her bonuslu esya ayri numara)
            var rowB = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 32, WrapContents = false };
            rowB.Controls.Add(new Label { Text = "Ozelligi olanlar:", AutoSize = true, Margin = new Padding(0, 7, 4, 0), ForeColor = Color.Gainsboro });
            cbBonus = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 190 };
            cbBonus.Items.Add("(fark etmez)");
            foreach (var b in ItemInfo.Bonuses) cbBonus.Items.Add(b.Name);
            cbBonus.SelectedIndex = 0;
            cbBonus.SelectedIndexChanged += (s, e) => SearchItems();
            rowB.Controls.Add(cbBonus);
            rowB.Controls.Add(new Label { Text = "en az:", AutoSize = true, Margin = new Padding(8, 7, 4, 0), ForeColor = Color.Gainsboro });
            nMinBonus = new NumericUpDown { Minimum = 1, Maximum = 1000, Value = 1, Width = 60 };
            rowB.Controls.Add(nMinBonus);

            // Secili esyanin buyuk simgesi ve tum ozellikleri
            // oyundaki bilgi kutusu gibi (renkli ad, agirlik, dayaniklilik, yesil bonuslar, gereksinimler)
            // Myko: listenin sag yanina (eskiden altta 250 piksel kaplayip listeyi 2 satira dusuruyordu)
            var detail = new Panel { Dock = DockStyle.Right, Width = 320, Padding = new Padding(8, 0, 0, 0) };
            pbItem = new PictureBox { Dock = DockStyle.Top, Height = 80, SizeMode = PictureBoxSizeMode.Zoom, BackColor = Color.FromArgb(24, 22, 20) };
            var tipHost = new Panel { Dock = DockStyle.Fill, AutoScroll = true, BackColor = DarkBg, Padding = new Padding(0, 6, 0, 0) };
            tipItem = new ItemTipView { Location = new Point(0, 6), EmptyText = "Listeden bir esya sec: simgesi ve oyundaki gibi bilgi kutusu burada gorunur.", Size = new Size(300, 60) };
            lblItemInfo = new Label { Dock = DockStyle.Top, Height = 0, ForeColor = Color.Orange, AutoSize = false };
            tipHost.Controls.Add(tipItem);
            detail.Controls.Add(tipHost);
            detail.Controls.Add(lblItemInfo);
            detail.Controls.Add(pbItem);

            ilItems = new ImageList { ImageSize = new Size(32, 32), ColorDepth = ColorDepth.Depth32Bit };
            lvItems = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, MultiSelect = false,
                SmallImageList = ilItems, BackColor = Color.FromArgb(24, 22, 20), ForeColor = Color.White, HideSelection = false,
                BorderStyle = BorderStyle.FixedSingle };
            lvItems.Columns.Add("Esya", 250);
            lvItems.Columns.Add("Tur", 130);
            lvItems.Columns.Add("Sv", 40);
            lvItems.Columns.Add("No", 90);
            lvItems.Columns.Add("Ozellikler", 220);
            // Tum esyalar (60 binden fazla) sanal listede: satirlar ve simgeler gorundukce yuklenir
            ItemHover.Attach(lvItems, li => li.Tag is ItemRow ? ((ItemRow)li.Tag).Num : 0);
            lvItems.VirtualMode = true;
            lvItems.RetrieveVirtualItem += (s, e) => e.Item = MakeItemRow(e.ItemIndex);
            lvItems.SelectedIndexChanged += (s, e) => ShowItemDetail();
            lvItems.ItemDrag += (s, e) => {
                var it = ((ListViewItem)e.Item).Tag as ItemRow;
                if (it != null) lvItems.DoDragDrop(it, DragDropEffects.Copy);
            };
            lvItems.DoubleClick += (s, e) => AddSelectedToBag();
            lvItems.ShowItemToolTips = true;

            var row2 = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 36, WrapContents = false };
            row2.Controls.Add(new Label { Text = "Adet:", AutoSize = true, Margin = new Padding(0, 8, 4, 0) });
            nNewCount = new NumericUpDown { Minimum = 1, Maximum = Db.ItemCountMax, Value = 1, Width = 80, Margin = new Padding(0, 5, 10, 0) };
            row2.Controls.Add(nNewCount);
            var bAdd = Btn("Cantaya ekle", 120);
            bAdd.Margin = new Padding(0, 3, 0, 0);
            bAdd.Click += (s, e) => AddSelectedToBag();
            row2.Controls.Add(bAdd);
            chkFreeHands = new CheckBox { Text = "Silahi istedigin ele giydir (Hell Breaker, yay ... iki ele de)", AutoSize = true, Margin = new Padding(16, 8, 0, 0), ForeColor = Color.Gainsboro };
            chkFreeHands.Checked = true; // Myko: varsayilan acik (Hell Breaker, yay ... iki ele de takilir)
            inv.FreeHands = true;
            chkFreeHands.CheckedChanged += (s, e) => {
                inv.FreeHands = chkFreeHands.Checked;
                if (chkFreeHands.Checked)
                    Status("Serbest mod: her silah / kalkan sag ya da sol ele konur, cift el kontrolu yok. Oyunda tuhaf gorunebilir; oyuncu esyayi elinden cikarinca normal kurallar gecerli olur.");
            };
            row2.Controls.Add(chkFreeHands);

            var help = new Label { Dock = DockStyle.Bottom, Height = 64, ForeColor = Color.DarkGray,
                Text = "Listeden bir esyayi envantere SURUKLE ya da cift tikla (cantaya ekler).\r\n" +
                       "Envanterde: surukle = tasi / giydir,  cift tik = giydir veya cikar,  sag tik = menu.\r\n" +
                       "Silmek icin esyayi cop kutusuna (sag alttaki kirmizi kutu) surukle." };

            side.Controls.Add(lvItems);
            side.Controls.Add(detail); // listenin yaninda; ust arama satirlari tam genislikte kalir
            side.Controls.Add(rowB);
            side.Controls.Add(row1);
            side.Controls.Add(title);
            side.Controls.Add(help);
            side.Controls.Add(row2);

            page.Controls.Add(side);
            page.Controls.Add(invHost);
            return page;
        }

        NumericUpDown Num(decimal min, decimal max)
        {
            var n = new NumericUpDown { Minimum = min, Maximum = max, Width = 150, ThousandsSeparator = true };
            n.ValueChanged += (s, e) => MarkDirty();
            return n;
        }

        GroupBox Group(string title, int x, int y, int w, int h)
        {
            return new GroupBox { Text = title, Location = new Point(x, y), Size = new Size(w, h), ForeColor = Gold };
        }

        void AddRow(GroupBox g, int row, string label, Control c)
        {
            g.Controls.Add(new Label { Text = label, Location = new Point(14, 28 + row * 32), AutoSize = true, ForeColor = Color.Gainsboro });
            c.Location = new Point(180, 25 + row * 32);
            g.Controls.Add(c);
        }

        TabPage BuildStatsTab()
        {
            var page = new TabPage("  Ozellikler  ") { BackColor = DarkBg, AutoScroll = true };

            var g1 = Group("Temel", 14, 12, 360, 170);
            AddRow(g1, 0, "Seviye (1-80)", nLevel = Num(1, 80));
            AddRow(g1, 1, "Tecrube (Exp)", nExp = Num(0, int.MaxValue));
            AddRow(g1, 2, "Para (Noah)", nGold = Num(0, int.MaxValue));
            AddRow(g1, 3, "Ulusal puan (NP)", nNp = Num(0, int.MaxValue));

            var g2 = Group("Statlar", 14, 192, 360, 240);
            AddRow(g2, 0, "Guc (STR)", nStr = Num(0, 255));
            AddRow(g2, 1, "Dayaniklilik / HP (STA)", nSta = Num(0, 255));
            AddRow(g2, 2, "Ceviklik (DEX)", nDex = Num(0, 255));
            AddRow(g2, 3, "Zeka (INT)", nInt = Num(0, 255));
            AddRow(g2, 4, "Buyu gucu (MP)", nCha = Num(0, 255));
            AddRow(g2, 5, "Dagitilmamis puan", nPts = Num(0, 255));

            var g3 = Group("Yetki ve konum", 390, 12, 420, 170);
            cbAuth = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 220 };
            cbAuth.Items.AddRange(new object[] {
                new AuthOpt { V = 0, T = "GM (yonetici)" }, new AuthOpt { V = 1, T = "Normal oyuncu" },
                new AuthOpt { V = 11, T = "Sohbet yasakli" }, new AuthOpt { V = 255, T = "Yasakli (ban)" } });
            cbAuth.SelectedIndexChanged += (s, e) => MarkDirty();
            AddRow(g3, 0, "Yetki", cbAuth);
            cbZone = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 220 };
            cbZone.SelectedIndexChanged += (s, e) => MarkDirty();
            AddRow(g3, 1, "Bolge (isinla)", cbZone);
            g3.Controls.Add(new Label { Location = new Point(14, 96), Size = new Size(395, 60), ForeColor = Color.DarkGray,
                Text = "Bolge degisirse karakter o bolgenin baslangic noktasina konur. Takilan karakteri kurtarmak icin Moradon'u sec. GM komutlari icin 'GM Komutlari' sekmesine bak." });

            var g4 = Group("Skill ve meslek (master)", 390, 192, 420, 330);
            cbTier = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 220 };
            cbTier.SelectedIndexChanged += (s, e) => { if (_loading) return; TierChanged(); MarkDirty(); };
            AddRow(g4, 0, "Meslek kademesi", cbTier);
            chkMaster = new CheckBox { Text = "MASTER ACIK", AutoSize = true, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) };
            chkMaster.CheckedChanged += (s, e) => {
                if (_loading || _cur == null) return;
                cbTier.SelectedIndex = chkMaster.Checked ? 2 : (cbTier.SelectedIndex == 2 ? 1 : cbTier.SelectedIndex);
            };
            AddRow(g4, 1, "Master (2. meslek)", chkMaster);
            AddRow(g4, 2, "Bos skill puani", nSkFree = Num(0, 255));
            lblSk1 = SkRow(g4, 3, "Agac 1", nSk1 = Num(0, 255));
            lblSk2 = SkRow(g4, 4, "Agac 2", nSk2 = Num(0, 255));
            lblSk3 = SkRow(g4, 5, "Agac 3", nSk3 = Num(0, 255));
            SkRow(g4, 6, "Master agaci", nSkM = Num(0, 255));
            foreach (var n in new[] { nSkFree, nSk1, nSk2, nSk3, nSkM }) { n.Width = 80; n.ValueChanged += (s, e) => UpdateSkillInfo(); }
            nLevel.ValueChanged += (s, e) => UpdateSkillInfo();
            var bFix = Btn("Bos puani seviyeye gore hesapla", 210);
            bFix.Location = new Point(14, 252); bFix.Click += (s, e) => FixSkillPoints(false); g4.Controls.Add(bFix);
            var bReset = Btn("Skilleri sifirla", 170);
            bReset.Location = new Point(232, 252); bReset.Click += (s, e) => FixSkillPoints(true); g4.Controls.Add(bReset);
            lblSkInfo = new Label { Location = new Point(14, 288), Size = new Size(395, 36), ForeColor = Color.DarkGray };
            g4.Controls.Add(lblSkInfo);

            page.Controls.Add(g1); page.Controls.Add(g2); page.Controls.Add(g3); page.Controls.Add(g4);
            return page;
        }

        Label SkRow(GroupBox g, int row, string label, NumericUpDown n)
        {
            var l = new Label { Text = label, Location = new Point(14, 28 + row * 32), Size = new Size(165, 20), ForeColor = Color.Gainsboro };
            g.Controls.Add(l);
            n.Location = new Point(180, 25 + row * 32);
            g.Controls.Add(n);
            return l;
        }

        // ---- meslek / skill ----
        // Sinif: ulus*100 + (1-4 temel, 5/7/9/11 birinci meslek, 6/8/10/12 master)
        static int JobGroup(short cls) { int c = cls % 100; return c <= 4 ? c : (c - 3) / 2; }
        static int Tier(short cls) { int c = cls % 100; return c <= 4 ? 0 : (c % 2 == 1 ? 1 : 2); }
        static short ClassFor(short cls, int tier)
        {
            int g = JobGroup(cls); int nat = cls / 100 * 100;
            if (g < 1 || g > 4) return cls;
            return (short)(nat + (tier == 0 ? g : 3 + g * 2 + (tier == 2 ? 1 : 0)));
        }

        static readonly string[][] TreeNames = {
            new[] { "Saldiri", "Savunma", "Ofke" },
            new[] { "Okculuk", "Suikast", "Kesif" },
            new[] { "Ates", "Buz", "Yildirim" },
            new[] { "Sifa", "Guclendirme", "Lanet" } };

        void FillTiers(short cls)
        {
            cbTier.Items.Clear();
            for (int t = 0; t < 3; t++)
            {
                short c = ClassFor(cls, t);
                cbTier.Items.Add((t == 0 ? "Temel: " : t == 1 ? "1. meslek: " : "Master: ") + ClassName(c) + "  (" + c + ")");
            }
            cbTier.SelectedIndex = Tier(cls);
            chkMaster.Checked = Tier(cls) == 2;
            int g = JobGroup(cls);
            var names = g >= 1 && g <= 4 ? TreeNames[g - 1] : new[] { "1", "2", "3" };
            lblSk1.Text = "Agac 1 (" + names[0] + ")"; lblSk2.Text = "Agac 2 (" + names[1] + ")"; lblSk3.Text = "Agac 3 (" + names[2] + ")";
        }

        void TierChanged()
        {
            if (_cur == null) return;
            int t = cbTier.SelectedIndex;
            _loading = true;
            chkMaster.Checked = t == 2;
            if (t != 2 && nSkM.Value > 0)
            {
                // master kapaninca master agacindaki puanlar bos puana geri doner
                nSkFree.Value = Math.Min(255, nSkFree.Value + nSkM.Value);
                nSkM.Value = 0;
            }
            nSkM.Enabled = t == 2;
            _loading = false;
            UpdateSkillInfo();
        }

        void FixSkillPoints(bool reset)
        {
            if (_cur == null) return;
            int lvl = (int)nLevel.Value;
            int total = Math.Max(0, (lvl - 9) * 2);
            if (reset) { nSk1.Value = 0; nSk2.Value = 0; nSk3.Value = 0; nSkM.Value = 0; }
            int used = (int)(nSk1.Value + nSk2.Value + nSk3.Value + nSkM.Value);
            nSkFree.Value = Math.Max(0, Math.Min(255, total - used));
            UpdateSkillInfo();
            MarkDirty();
        }

        void UpdateSkillInfo()
        {
            if (lblSkInfo == null || _cur == null) return;
            int lvl = (int)nLevel.Value;
            int total = Math.Max(0, (lvl - 9) * 2);
            int sum = (int)(nSkFree.Value + nSk1.Value + nSk2.Value + nSk3.Value + nSkM.Value);
            string warn = "";
            foreach (var n in new[] { nSk1, nSk2, nSk3, nSkM }) if (n.Value > lvl) warn = "  DIKKAT: bir agac seviyeden (" + lvl + ") buyuk olamaz.";
            lblSkInfo.Text = "Seviye " + lvl + " icin oyunun verdigi toplam: " + total + ".  Su an toplam: " + sum + "." + warn +
                (cbTier.SelectedIndex == 2 ? "" : "  Master agaci sadece master acikken kullanilir.");
            lblSkInfo.ForeColor = warn != "" || sum > total ? Color.Orange : Color.DarkGray;
        }

        TabPage BuildGmTab()
        {
            var page = new TabPage("  GM Komutlari (OKU)  ") { BackColor = DarkBg, Padding = new Padding(10) };
            var notes = new Label { Dock = DockStyle.Top, Height = 150, Text = GmCommands.Notes + "\r\nBir satira cift tiklarsan ornek panoya kopyalanir.", ForeColor = Color.Gainsboro };
            var lv = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, BackColor = Color.FromArgb(24, 22, 20),
                ForeColor = Color.White, ShowGroups = true, BorderStyle = BorderStyle.FixedSingle };
            lv.Columns.Add("Komut", 190);
            lv.Columns.Add("Ne yapar", 520);
            lv.Columns.Add("Ornek (cift tikla = kopyala)", 230);
            var groups = new Dictionary<string, ListViewGroup>();
            foreach (var c in GmCommands.All)
            {
                ListViewGroup g;
                if (!groups.TryGetValue(c.Group, out g)) { g = new ListViewGroup(c.Group); groups[c.Group] = g; lv.Groups.Add(g); }
                var li = new ListViewItem(new[] { c.Command, c.What, c.Example }, g) { ToolTipText = c.What, Tag = c };
                lv.Items.Add(li);
            }
            lv.ShowItemToolTips = true;
            lv.DoubleClick += (s, e) => {
                if (lv.SelectedItems.Count == 0) return;
                var c = (GmCommands.Cmd)lv.SelectedItems[0].Tag;
                try { Clipboard.SetText(c.Example); Status("Panoya kopyalandi: " + c.Example); } catch { }
            };
            page.Controls.Add(lv);
            page.Controls.Add(notes);
            return page;
        }

        // Komut satiri: KOEditor.exe --auto <sql sunucu> <oyun klasoru> <karakter> [sekme] [arama]
        // (kisayol olusturup her acilista otomatik baglanmak icin de kullanilabilir)
        void AutoStart()
        {
            if (_args.Length < 3 || _args[0] != "--auto") return;
            tbServer.Text = _args[1];
            cbSqlLogin.Checked = true;
            tbClient.Text = _args[2];
            LoadClientData();
            Connect();
            if (_args.Length > 3) lbChars.SelectedItem = _args[3];
            if (_args.Length > 5) { tbItemSearch.Text = _args[5]; SearchItems(); }
            if (_args.Length > 4) ((TabControl)tbItemSearch.Parent.Parent.Parent.Parent).SelectedIndex = int.Parse(_args[4]);
        }

        // ================= ayarlar =================
        static string SettingsPath
        {
            get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KOEditor", "ayarlar.txt"); }
        }

        void LoadSettings()
        {
            try
            {
                if (!File.Exists(SettingsPath)) return;
                foreach (var line in File.ReadAllLines(SettingsPath))
                {
                    int i = line.IndexOf('='); if (i < 0) continue;
                    string k = line.Substring(0, i), v = line.Substring(i + 1);
                    if (k == "server") tbServer.Text = v;
                    else if (k == "client") tbClient.Text = v;
                    else if (k == "sqllogin") cbSqlLogin.Checked = v == "1";
                }
            }
            catch { }
        }

        void SaveSettings()
        {
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(SettingsPath));
                File.WriteAllLines(SettingsPath, new[] { "server=" + tbServer.Text, "client=" + tbClient.Text, "sqllogin=" + (cbSqlLogin.Checked ? "1" : "0") });
            }
            catch { }
        }

        // ================= islemler =================
        void Status(string s) { lblStatus.Text = s; }

        void Error(Exception ex, string what)
        {
            MessageBox.Show(what + "\r\n\r\n" + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            Status("HATA: " + what);
        }

        void MarkDirty()
        {
            if (_cur == null || _loading) return;
            _dirty = true;
            btnSave.Text = "KAYDET *";
            btnSave.BackColor = Color.FromArgb(170, 110, 20);
        }

        void LoadClientData()
        {
            var dir = tbClient.Text.Trim();
            // Klasor tasindiysa bilinen yerlere bak (C:\KOVeri -> C:\KnightOnline\KOVeri)
            if (!Directory.Exists(dir))
                foreach (var d in new[] { @"C:\KnightOnline\KOVeri", @"C:\KOVeri" })
                    if (Directory.Exists(d)) { dir = d; tbClient.Text = d; break; }
            if (_cd != null && string.Equals(_cd.Root, dir, StringComparison.OrdinalIgnoreCase)) return;
            _cd = Directory.Exists(dir) ? new ClientData(dir) : null;
            if (spawnTab != null) spawnTab.SetClientData(_cd);
            if (tblTab != null) tblTab.RefreshFiles();
            ApplyLayout();
            ilItems.Images.Clear();
            if (_shownItems.Count > 0) SearchItems();
        }

        void ApplyLayout()
        {
            UiNode ui = null;
            if (_cd != null) ui = _cd.LoadInventoryUi(_cur != null && _cur.Nation == 1);
            inv.SetLayout(ui != null ? _cd : null, ui);
            if (_cd == null) { lblClientState.Text = "Oyun klasoru bulunamadi: basit gorunum"; lblClientState.ForeColor = Color.Orange; }
            else if (ui == null) { lblClientState.Text = "Envanter arayuzu okunamadi: basit gorunum" + (_cd.LastError != null ? " (" + _cd.LastError + ")" : ""); lblClientState.ForeColor = Color.Orange; }
            else { lblClientState.Text = "Oyun gorselleri yuklendi"; lblClientState.ForeColor = Color.YellowGreen; }
            inv.RefreshView();
        }

        void Connect()
        {
            try
            {
                Cursor = Cursors.WaitCursor;
                _db = cbSqlLogin.Checked ? new Db(tbServer.Text.Trim(), "knight", "knight") : new Db(tbServer.Text.Trim(), null, null);
                _db.Test();
                string sync = null;
                try { sync = UpgradeTab.AutoSync(_db, _cd); } catch (Exception ex) { sync = "Charon kagitlari eklenemedi: " + ex.Message; }
                if (sync != null) MessageBox.Show(sync, "Myko editor");
                try { _db.MykoGuardTowerNames(); } catch { }
                cbZone.Items.Clear();
                foreach (var z in _db.GetZones()) cbZone.Items.Add(new ZoneOpt { Z = z });
                RefreshChars();
                SearchItems(); // tum esyalar
                dropsTab.SetDb(_db);
                spawnTab.SetDb(_db);
                bulkTab.SetDb(_db);
                upgradeTab.SetDb(_db);
                mobsTab.SetDb(_db);
                ItemHover.ClearCache();
                SaveSettings();
                Status("Baglandi. Soldan bir karakter sec.");
            }
            catch (Exception ex) { _db = null; dropsTab.SetDb(null); spawnTab.SetDb(null); bulkTab.SetDb(null); upgradeTab.SetDb(null); mobsTab.SetDb(null); Error(ex, "Veritabanina baglanilamadi. SQL Server acik mi, sunucu adi dogru mu?"); }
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

        ItemRow Lookup(int id)
        {
            ItemRow r;
            return id > 0 && _items.TryGetValue(id, out r) ? r : null;
        }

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
                bool nationChanged = _cur == null || _cur.Nation != ci.Nation;
                _cur = ci;
                foreach (var kv in _db.GetItems(ci.Slots.Select(x => x.ItemId))) _items[kv.Key] = kv.Value;
                if (nationChanged && _cd != null) ApplyLayout();
                ShowChar();
                Status(_db.IsOnline(name)
                    ? "DIKKAT: " + name + " oyunda gorunuyor. Kaydetmeden once oyundan cik, yoksa degisiklikler silinir."
                    : name + " yuklendi.");
            }
            catch (Exception ex) { Error(ex, "Karakter okunamadi."); }
        }

        static decimal Clamp(decimal v, decimal min, decimal max) { return v < min ? min : (v > max ? max : v); }

        static readonly string[] KarusJobs = { "?", "Warrior", "Rogue", "Wizard", "Priest", "Berserker", "Guardian", "Hunter", "Penetrator", "Sorcerer", "Necromancer", "Shaman", "Dark Priest" };
        static readonly string[] ElmoJobs = { "?", "Warrior", "Rogue", "Wizard", "Priest", "Blade", "Protector", "Ranger", "Assassin", "Mage", "Enchanter", "Cleric", "Druid" };

        static string ClassName(short cls)
        {
            int c = cls % 100;
            if (c < 1 || c > 12) return "Sinif " + cls;
            string n = (cls / 100 == 2 ? ElmoJobs : KarusJobs)[c];
            return n + (Tier(cls) == 2 ? " (master)" : "");
        }

        void ShowChar()
        {
            _loading = true;
            var c = _cur;
            lblName.Text = c.Name + "   Lv " + c.Level;
            string auth = c.Authority == 0 ? "GM" : c.Authority == 255 ? "YASAKLI" : c.Authority == 11 ? "Sohbet yasakli" : "Normal oyuncu";
            lblInfo.Text = "Hesap: " + (c.Account == "" ? "?" : c.Account) + "    Ulus: " +
                (c.Nation == 1 ? "Karus" : c.Nation == 2 ? "El Morad" : "-") + "    Sinif: " + ClassName(c.Class) + "    Yetki: " + auth +
                "    Para: " + c.Gold.ToString("N0");
            nLevel.Value = Clamp(c.Level, 1, 80);
            nExp.Value = Clamp(c.Exp, 0, int.MaxValue);
            nGold.Value = Clamp(c.Gold, 0, int.MaxValue);
            nNp.Value = Clamp(c.Loyalty, 0, int.MaxValue);
            nStr.Value = c.Str; nSta.Value = c.Sta; nDex.Value = c.Dex; nInt.Value = c.Intel; nCha.Value = c.Cha;
            nPts.Value = c.Points;
            FillTiers(c.Class);
            nSkFree.Value = c.Skill[0]; nSk1.Value = c.Skill[5]; nSk2.Value = c.Skill[6]; nSk3.Value = c.Skill[7]; nSkM.Value = c.Skill[8];
            nSkM.Enabled = Tier(c.Class) == 2;

            cbAuth.SelectedIndex = -1;
            var known = cbAuth.Items.Cast<AuthOpt>().FirstOrDefault(a => a.V == c.Authority);
            if (known == null) { known = new AuthOpt { V = c.Authority, T = "Diger (" + c.Authority + ")" }; cbAuth.Items.Add(known); }
            cbAuth.SelectedItem = known;
            cbZone.SelectedItem = cbZone.Items.Cast<ZoneOpt>().FirstOrDefault(z => z.Z.ZoneId == c.Zone);

            inv.Char = c;
            inv.RefreshView();
            _dirty = false;
            btnSave.Text = "KAYDET";
            btnSave.BackColor = Color.FromArgb(120, 90, 30);
            btnSave.Enabled = true;
            _loading = false;
        }

        List<ItemRow> _shownItems = new List<ItemRow>();

        ItemRow SelectedListItem()
        {
            if (lvItems.SelectedIndices.Count == 0) return null;
            int i = lvItems.SelectedIndices[0];
            return i >= 0 && i < _shownItems.Count ? _shownItems[i] : null;
        }

        ListViewItem MakeItemRow(int index)
        {
            if (index < 0 || index >= _shownItems.Count) return new ListViewItem("");
            var it = _shownItems[index];
            string key = it.Num.ToString();
            int img = ilItems.Images.IndexOfKey(key);
            if (img < 0)
            {
                var bmp = inv.Icon(it.Num);
                ilItems.Images.Add(key, bmp != null ? Crop(bmp) : Swatch(ItemInfo.GroupColor(ItemInfo.GroupOf(it.Kind))));
                img = ilItems.Images.Count - 1;
            }
            var li = new ListViewItem(new[] { it.Name, ItemInfo.KindName(it.Kind), it.ReqLevel > 0 ? it.ReqLevel.ToString() : "", it.Num.ToString(), ItemInfo.BonusSummary(it) }, img)
                { Tag = it, ToolTipText = ItemInfo.Describe(it, null) };
            li.ForeColor = ControlPaint.Light(ItemInfo.GroupColor(ItemInfo.GroupOf(it.Kind)), 0.6f);
            return li;
        }

        void SearchItems()
        {
            if (_db == null) { Status("Once Baglan'a bas."); return; }
            try
            {
                Cursor = Cursors.WaitCursor;
                var f = cbFilter.SelectedItem as FilterOpt;
                var list = _db.SearchItems(tbItemSearch.Text.Trim(), f != null ? f.K : null, cbBonus.SelectedIndex - 1, (int)nMinBonus.Value, 0);
                foreach (var it in list) _items[it.Num] = it;
                lvItems.BeginUpdate();
                lvItems.SelectedIndices.Clear();
                _shownItems = list;
                lvItems.VirtualListSize = list.Count;
                lvItems.EndUpdate();
                lvItems.Invalidate();
                Status(list.Count.ToString("N0") + " esya listelendi (sinir yok: zirh, silah, taki, kagit, gorev esyasi hepsi). Envantere surukleyebilirsin.");
            }
            catch (Exception ex) { Error(ex, "Esya aranamadi."); }
            finally { Cursor = Cursors.Default; }
        }

        void ShowItemDetail()
        {
            var it = SelectedListItem();
            if (it == null) return;
            var bmp = inv.Icon(it.Num);
            pbItem.Image = bmp;
            tipItem.SetItem(it, null, _cur, null);
            if (bmp == null)
            {
                lblItemInfo.Text = "SIMGE YOK: " + (_cd == null ? "ustte 'Oyun klasoru' kutusuna KOVeri klasorunu sec." : (_cd.IconProblem(it.Num) ?? "bilinmiyor."));
                lblItemInfo.Height = 34;
            }
            else { lblItemInfo.Text = ""; lblItemInfo.Height = 0; }
        }

        static Bitmap Crop(Bitmap icon)
        {
            var b = new Bitmap(32, 32);
            using (var g = Graphics.FromImage(b))
            {
                g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
                float uv = 45f / 64f;
                g.DrawImage(icon, new Rectangle(0, 0, 32, 32), new RectangleF(0, 0, icon.Width * uv, icon.Height * uv), GraphicsUnit.Pixel);
            }
            return b;
        }

        static Bitmap Swatch(Color c)
        {
            var b = new Bitmap(32, 32);
            using (var g = Graphics.FromImage(b))
            using (var br = new SolidBrush(c)) { g.FillRectangle(br, 3, 3, 26, 26); g.DrawRectangle(Pens.Black, 3, 3, 25, 25); }
            return b;
        }

        void AddSelectedToBag()
        {
            if (_cur == null) { Status("Once karakter sec."); return; }
            var sel = SelectedListItem();
            if (sel == null) { Status("Listeden bir esya sec."); return; }
            inv.AddToBag(sel);
        }

        void EditSlot(int slot)
        {
            if (_cur == null || slot < 0 || _cur.Slots[slot].IsEmpty) return;
            var s = _cur.Slots[slot];
            var it = Lookup(s.ItemId);
            using (var f = new Form { Text = "Esya: " + (it != null ? it.Name : s.ItemId.ToString()), Size = new Size(320, 170),
                FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterParent, MaximizeBox = false, MinimizeBox = false })
            {
                var nc = new NumericUpDown { Minimum = 1, Maximum = Db.ItemCountMax, Value = Clamp(s.Count, 1, Db.ItemCountMax), Location = new Point(140, 15), Width = 140 };
                var nd = new NumericUpDown { Minimum = 0, Maximum = 32767, Value = Clamp(s.Durability, 0, 32767), Location = new Point(140, 48), Width = 140 };
                nc.Enabled = it != null && it.Countable != 0;
                f.Controls.Add(new Label { Text = "Adet:", Location = new Point(15, 18), AutoSize = true });
                f.Controls.Add(nc);
                f.Controls.Add(new Label { Text = "Dayaniklilik:", Location = new Point(15, 51), AutoSize = true });
                f.Controls.Add(nd);
                var ok = new Button { Text = "Tamam", DialogResult = DialogResult.OK, Location = new Point(205, 88) };
                f.Controls.Add(ok);
                f.AcceptButton = ok;
                if (f.ShowDialog(this) != DialogResult.OK) return;
                if (nc.Enabled) s.Count = (short)nc.Value;
                s.Durability = (short)nd.Value;
                inv.RefreshView();
                MarkDirty();
            }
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
                if (cbTier.SelectedIndex >= 0) c.Class = ClassFor(c.Class, cbTier.SelectedIndex);
                c.Skill[0] = (byte)nSkFree.Value; c.Skill[5] = (byte)nSk1.Value; c.Skill[6] = (byte)nSk2.Value;
                c.Skill[7] = (byte)nSk3.Value; c.Skill[8] = (byte)nSkM.Value;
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
                ShowChar();
                Status(c.Name + " kaydedildi. Oyuna girince degisiklikleri goreceksin.");
            }
            catch (Exception ex) { Error(ex, "Kaydedilemedi."); }
        }
    }

    static class Program
    {
        [STAThread]
        static void Main(string[] args)
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm(args));
        }
    }
}
