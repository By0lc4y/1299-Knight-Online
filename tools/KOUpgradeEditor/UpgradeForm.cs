using System;
using System.Collections.Generic;
using System.Data.SqlClient;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;
using KOEditor;

namespace KOUpgradeEditor
{
    // Ayri upgrade editoru: kagit turune ve arti seviyesine gore basari oranlari, esya sinifina gore oran,
    // basari hesap makinesi ve aciklamalar. Veritabani: ITEM_UPGRADE + MYKO_UPGRADE_SINIF (sunucu acilirken okur).
    public class UpgradeForm : Form
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);
        static readonly Color PendingBg = Color.FromArgb(92, 78, 30);
        static readonly string[] GradeNames = { "", "Low class", "Middle class", "High class" };

        // Klasik 1299 / myko oranlari (resmi tablo): seviye (simdiki arti) -> oran (0..10000)
        static readonly int[] Classic = { 10000, 10000, 10000, 7000, 7000, 6000, 3000, 500, 200, 100 };
        static readonly int[] ClassicLow = { 10000, 10000, 10000, 9000, 8000, 7000, 5000, 3000, 2000, 1000 };
        static readonly int[] ClassicMiddle = { 10000, 10000, 9000, 8000, 7000, 5000, 3000, 1500, 800, 400 };

        class Step
        {
            public int Level, Give, Rate, OrigRate, Noah, Count, MinRate, MaxRate;
            public List<int> Indexes = new List<int>();
            public string Key { get { return Level + ":" + Give; } }
            public string Text
            {
                get
                {
                    if (Give == 1) return "+" + Level + "  >  +" + (Level + 1);
                    if (Give == 0) return "+" + Level + "  (yukseltme kapali)";
                    return "+" + Level + "  ozel (+" + Give + " esya)";
                }
            }
        }

        UpgradeDb _db;
        string _cs;
        const int TrinaId = 700002000;
        // Tarif tablosunda (ITEM_UPGRADE) olmayan kagitlar (Charon'un Low / Middle class kagitlari ...): oranlari MYKO_KAGIT_ORAN'da
        readonly HashSet<int> _myko = new HashSet<int>();
        TextBox tbServer;
        CheckBox chkSql;
        Label lblStatus, lblScrollInfo, lblGrade, lblCalc;
        ListBox lbScrolls;
        DataGridView gSteps, gGrade, gCalc;
        NumericUpDown nScale, nFrom, nTo;
        readonly Dictionary<int, Dictionary<string, int>> _pending = new Dictionary<int, Dictionary<string, int>>();
        List<Step> _steps = new List<Step>();
        bool _filling;

        static string SettingsFile { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KOUpgradeEditor", "ayar.txt"); } }

        public UpgradeForm()
        {
            Text = "Myko Upgrade Editoru";
            Width = 1250; Height = 800;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = DarkBg; ForeColor = Color.Gainsboro;
            Font = new Font("Segoe UI", 9.5f);
            Build();
            try { if (File.Exists(SettingsFile)) { var l = File.ReadAllLines(SettingsFile); if (l.Length > 0) tbServer.Text = l[0]; if (l.Length > 1) chkSql.Checked = l[1] == "1"; } } catch { }
            FormClosing += (s, e) =>
            {
                if (_pending.Count > 0 && MessageBox.Show(this, "Kaydedilmemis oran degisiklikleri var. Kaydetmeden cikilsin mi?", "Cikis", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) { e.Cancel = true; return; }
                try { Directory.CreateDirectory(Path.GetDirectoryName(SettingsFile)); File.WriteAllLines(SettingsFile, new[] { tbServer.Text, chkSql.Checked ? "1" : "0" }); } catch { }
            };
        }

        // Sunucunun formulu: zar = rastgele(0, rastgele(9000, 10000)), basari = oran > zar.
        // Gercek sans = 9000..10000 arasindaki her ust sinir icin min(1, oran / (ust + 1)) ortalamasi.
        static double RealChance(int rate)
        {
            if (rate <= 0) return 0;
            double t = 0;
            for (int m = 9000; m <= 10000; m++) t += Math.Min(1.0, rate / (m + 1.0));
            return t / 1001.0;
        }

        // ================= arayuz =================
        void Build()
        {
            var top = new Panel { Dock = DockStyle.Top, Height = 62, BackColor = PanelBg, Padding = new Padding(8, 6, 8, 0) };
            var r1 = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 32, WrapContents = false };
            r1.Controls.Add(Lbl("SQL sunucu:"));
            tbServer = new TextBox { Width = 180, Text = @".\SQLEXPRESS" };
            r1.Controls.Add(tbServer);
            chkSql = new CheckBox { Text = "SQL kullanicisi (knight)", AutoSize = true, Margin = new Padding(8, 6, 16, 0) };
            r1.Controls.Add(chkSql);
            var bConn = Btn("BAGLAN", 110); bConn.BackColor = Color.FromArgb(60, 90, 50);
            bConn.Click += (s, e) => Connect();
            r1.Controls.Add(bConn);
            lblStatus = new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Color.Silver, Padding = new Padding(4, 4, 0, 0), Text = "SQL sunucu adini (karakter editorundeki ile ayni) yazip BAGLAN'a basin." };
            top.Controls.Add(lblStatus); top.Controls.Add(r1);

            var tabs = new TabControl { Dock = DockStyle.Fill };
            var t1 = Page("  1) Kagit oranlari  "); BuildStepsTab(t1); tabs.TabPages.Add(t1);
            var t2 = Page("  2) Esya sinifina gore oran  "); BuildGradeTab(t2); tabs.TabPages.Add(t2);
            var t3 = Page("  3) Hesap makinesi  "); BuildCalcTab(t3); tabs.TabPages.Add(t3);
            var t4 = Page("  Nasil calisir?  ");
            t4.Controls.Add(new TextBox { Dock = DockStyle.Fill, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = GridBg, ForeColor = Color.Gainsboro, Font = new Font("Segoe UI", 10.5f), BorderStyle = BorderStyle.None, Text = HelpText });
            tabs.TabPages.Add(t4);
            tabs.SelectedIndexChanged += (s, e) => { if (tabs.SelectedTab == t3) Calc(); };
            Controls.Add(tabs);
            Controls.Add(top);
        }

        void BuildStepsTab(TabPage p)
        {
            var left = new Panel { Dock = DockStyle.Left, Width = 380, Padding = new Padding(6) };
            left.Controls.Add(lbScrolls = new ListBox { Dock = DockStyle.Fill, BackColor = GridBg, ForeColor = Color.Gainsboro, BorderStyle = BorderStyle.None, IntegralHeight = false, DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 });
            left.Controls.Add(new Label { Dock = DockStyle.Top, Height = 40, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Text = "KAGIT TURU\r\n(degistirmek istediginiz kagidi secin)" });
            lbScrolls.DrawItem += DrawScroll;
            lbScrolls.SelectedIndexChanged += (s, e) => LoadSteps();

            var right = new Panel { Dock = DockStyle.Fill, Padding = new Padding(6) };
            lblScrollInfo = new Label { Dock = DockStyle.Top, Height = 48, ForeColor = Color.Silver, Text = "Baglandiktan sonra soldan bir kagit secin." };
            gSteps = Grid();
            gSteps.Columns.Add(Col("Basamak", 170, true));
            gSteps.Columns.Add(Col("Oran %  (yazin)", 120, false));
            gSteps.Columns.Add(Col("Oyundaki gercek sans", 230, true));
            gSteps.Columns.Add(Col("Orijinal %", 90, true));
            gSteps.Columns.Add(Col("Noah", 90, true));
            gSteps.Columns.Add(Col("Not", 300, true));
            gSteps.CellPainting += PaintBar;
            gSteps.CellEndEdit += (s, e) => StepEdited(e.RowIndex);

            var act = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 88, BackColor = PanelBg, Padding = new Padding(6) };
            var bClassic = Btn("Klasik Myko oranlari (bu kagit)", 230); bClassic.Click += (s, e) => ApplyClassic(false); act.Controls.Add(bClassic);
            var bClassicAll = Btn("Klasik Myko oranlari (tum arti kagitlari)", 290); bClassicAll.Click += (s, e) => ApplyClassic(true); act.Controls.Add(bClassicAll);
            act.Controls.Add(Lbl("Bu kagidi % degistir:"));
            nScale = new NumericUpDown { Width = 60, Minimum = -90, Maximum = 500, Value = 10 };
            act.Controls.Add(nScale);
            var bScale = Btn("Uygula", 80); bScale.Click += (s, e) => ScaleSel(); act.Controls.Add(bScale);
            act.SetFlowBreak(bScale, true);
            var bSave = Btn("KAYDET", 140); bSave.BackColor = Color.FromArgb(60, 90, 50); bSave.Click += (s, e) => Save(); act.Controls.Add(bSave);
            var bDrop = Btn("Kaydedilmemisleri at", 170); bDrop.Click += (s, e) => { _pending.Clear(); LoadSteps(); lbScrolls.Invalidate(); }; act.Controls.Add(bDrop);
            var bRest = Btn("Tum oranlari orijinale dondur", 230); bRest.Click += (s, e) => RestoreAll(); act.Controls.Add(bRest);

            right.Controls.Add(gSteps);
            right.Controls.Add(lblScrollInfo);
            right.Controls.Add(act);
            p.Controls.Add(right);
            p.Controls.Add(left);
        }

        void BuildGradeTab(TabPage p)
        {
            var info = new Label { Dock = DockStyle.Top, Height = 92, ForeColor = Color.Silver, Padding = new Padding(8),
                Text = "Burada esyanin sinifina gore (Low / Middle / High class) her arti basamagi icin ayri oran verilir. Bir hucre doluysa, o siniftaki esyalar " +
                       "o basamakta HANGI KAGITLA basilirsa basilsin bu orani kullanir; bos hucrede 1. sekmedeki kagit orani gecerlidir.\r\n" +
                       "Tarifi olmayan Low / Middle class esyalar (Charon'un Low / Middle class kagitlariyla basilanlar) bos hucrede klasik oranlari kullanir.\r\n" +
                       "Esyalarin sinifi karakter editorundeki 'Upgrade Oranlari' sekmesinde 'Esya siniflarini oyundan al' ile bir kez alinmalidir." };
            lblGrade = new Label { Dock = DockStyle.Top, Height = 26, ForeColor = Gold, Padding = new Padding(8, 4, 0, 0) };
            gGrade = Grid();
            gGrade.Dock = DockStyle.Top; gGrade.Height = 130;
            gGrade.Columns.Add(Col("Sinif", 110, true));
            for (int l = 0; l < 10; l++) gGrade.Columns.Add(Col("+" + l + " > +" + (l + 1), 80, false));
            for (int g = 1; g <= 3; g++) gGrade.Rows.Add(new object[] { GradeNames[g] });
            var act = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 44, BackColor = PanelBg, Padding = new Padding(6) };
            var bPre = Btn("Hazir: Low ve Middle kolay, High tablodan", 300);
            bPre.Click += (s, e) => { FillGrade(1, ClassicLow); FillGrade(2, ClassicMiddle); FillGrade(3, null); lblGrade.Text = "Hazir oranlar yazildi. KAYDET'e basin."; };
            act.Controls.Add(bPre);
            var bClr = Btn("Hepsini bosalt (sadece kagit oranlari)", 270);
            bClr.Click += (s, e) => { for (int g = 1; g <= 3; g++) FillGrade(g, null); lblGrade.Text = "Bosaltildi. KAYDET'e basin."; };
            act.Controls.Add(bClr);
            var bSave = Btn("KAYDET", 120); bSave.BackColor = Color.FromArgb(60, 90, 50); bSave.Click += (s, e) => SaveGrades(); act.Controls.Add(bSave);
            p.Controls.Add(act);
            p.Controls.Add(gGrade);
            p.Controls.Add(lblGrade);
            p.Controls.Add(info);
        }

        void BuildCalcTab(TabPage p)
        {
            var bar = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 40, BackColor = PanelBg, Padding = new Padding(6) };
            bar.Controls.Add(Lbl("1. sekmede secili kagitla   baslangic +"));
            nFrom = new NumericUpDown { Width = 50, Minimum = 0, Maximum = 9, Value = 0 }; bar.Controls.Add(nFrom);
            bar.Controls.Add(Lbl("  hedef +"));
            nTo = new NumericUpDown { Width = 50, Minimum = 1, Maximum = 10, Value = 7 }; bar.Controls.Add(nTo);
            nFrom.ValueChanged += (s, e) => Calc(); nTo.ValueChanged += (s, e) => Calc();
            lblCalc = new Label { Dock = DockStyle.Top, Height = 70, ForeColor = Gold, Padding = new Padding(8), Font = new Font("Segoe UI", 11f, FontStyle.Bold) };
            gCalc = Grid();
            gCalc.ReadOnly = true;
            gCalc.Columns.Add(Col("Basamak", 140, true));
            gCalc.Columns.Add(Col("Bu basamakta basari", 170, true));
            gCalc.Columns.Add(Col("Buraya hic yanmadan gelme sansi", 260, true));
            gCalc.Columns.Add(Col("Ortalama: bu basamak icin kac deneme", 280, true));
            p.Controls.Add(gCalc);
            p.Controls.Add(lblCalc);
            p.Controls.Add(bar);
        }

        // ================= veri =================
        void Connect()
        {
            var b = new SqlConnectionStringBuilder { DataSource = tbServer.Text.Trim(), InitialCatalog = "KN_online", ConnectTimeout = 8 };
            if (chkSql.Checked) { b.UserID = "knight"; b.Password = "knight"; } else b.IntegratedSecurity = true;
            try
            {
                using (var c = new SqlConnection(b.ConnectionString)) c.Open();
                _db = new UpgradeDb(b.ConnectionString);
                _cs = b.ConnectionString;
                _pending.Clear();
                var list = _db.ListScrolls().OrderBy(x => x.Id == TrinaId ? 0 : 1).ThenBy(x => x.CategoryOrder).ThenByDescending(x => x.Count).ToList();
                foreach (var x in list) if (x.Id == TrinaId) x.Name = "TRINA + Blessed Upgrade Scroll";
                _myko.Clear();
                var extra = MykoScrolls(new HashSet<int>(list.Select(x => x.Id)));
                foreach (var x in extra) _myko.Add(x.Id);
                int at = list.FindIndex(x => x.Id != TrinaId && x.CategoryOrder > 0);
                list.InsertRange(at < 0 ? list.Count : at, extra.Where(x => x.CategoryOrder == 0));
                list.AddRange(extra.Where(x => x.CategoryOrder != 0));
                lbScrolls.Items.Clear();
                foreach (var x in list) lbScrolls.Items.Add(x);
                if (lbScrolls.Items.Count > 0) lbScrolls.SelectedIndex = 0;
                LoadGrades();
                Status("Baglandi: " + list.Count + " kagit turu, " + list.Sum(x => x.Count) + " tarif satiri." + (_db.HasBackup() ? "" : " Ilk kayitta orijinal oranlar otomatik yedeklenir."), false);
            }
            catch (Exception ex) { _db = null; Status("Baglanilamadi: " + ex.Message, true); }
        }

        ScrollInfo SelScroll { get { return lbScrolls.SelectedItem as ScrollInfo; } }

        void LoadSteps()
        {
            var sc = SelScroll;
            if (_db == null || sc == null) return;
            try
            {
                if (_myko.Contains(sc.Id)) { _steps = MykoSteps(sc.Id); FillSteps(sc); return; }
                var rows = _db.Load(sc.Id);
                _steps = rows.GroupBy(r => new { r.Level, r.Give }).OrderBy(g => g.Key.Give == 1 ? 0 : 1).ThenBy(g => g.Key.Level).Select(g => new Step
                {
                    Level = g.Key.Level, Give = g.Key.Give,
                    Rate = MostCommon(g.Select(r => (int)r.Rate)), OrigRate = MostCommon(g.Select(r => (int)r.OrigRate)),
                    MinRate = g.Min(r => (int)r.Rate), MaxRate = g.Max(r => (int)r.Rate),
                    Noah = g.Max(r => r.Noah), Count = g.Count(), Indexes = g.Select(r => r.Index).ToList()
                }).ToList();
                FillSteps(sc);
            }
            catch (Exception ex) { _filling = false; Status("Okunamadi: " + ex.Message, true); }
        }

        void FillSteps(ScrollInfo sc)
        {
            {
                Dictionary<string, int> pend;
                _pending.TryGetValue(sc.Id, out pend);
                _filling = true;
                gSteps.Rows.Clear();
                foreach (var st in _steps)
                {
                    int shown = pend != null && pend.ContainsKey(st.Key) ? pend[st.Key] : st.Rate;
                    string note = st.MinRate != st.MaxRate ? "silah / zirh tipine gore farkli: %" + Pct(st.MinRate) + " - %" + Pct(st.MaxRate) + " (yazarsaniz hepsi esitlenir)" : "";
                    if (st.Give == 0) note = "Bu basamakta yukseltme kapali (oyunun kendi tablosu).";
                    if (st.Give > 1) note = "Ozel tarif: basarida esya numarasina +" + st.Give + " eklenir.";
                    if (_myko.Contains(sc.Id)) note = st.Count == 0 ? "Ayarlanmamis: oyunun tarif orani / klasik oran kullanilir (yazarsaniz bu kagida ozel olur)." : "Bu kagida ozel oran.";
                    int i = gSteps.Rows.Add(st.Text, Pct(shown), "", Pct(st.OrigRate), st.Noah > 0 ? st.Noah.ToString("N0") : "-", note + (_myko.Contains(sc.Id) ? "" : "  (" + st.Count + " satir)"));
                    gSteps.Rows[i].Tag = st;
                    if (pend != null && pend.ContainsKey(st.Key)) gSteps.Rows[i].Cells[1].Style.BackColor = PendingBg;
                }
                _filling = false;
                lblScrollInfo.Text = sc.Name + "  [" + sc.Id + "]   tur: " + sc.Category + "\r\n" +
                    (sc.Id == TrinaId ? "Trina + Blessed Upgrade Scroll birlikte basilan tarifler. Oranlari normal Blessed Upgrade Scroll'dan ayridir." :
                     _myko.Contains(sc.Id) ? "Oyunun tarif tablosunda olmayan kagit (ornegin Charon'un Low / Middle class kagidi). Buraya yazilan oran sadece bu kagitla yapilan denemelerde gecerli." :
                     CategoryHelp(sc.Category));
            }
        }

        List<ScrollInfo> MykoScrolls(HashSet<int> have)
        {
            var l = new List<ScrollInfo>();
            using (var c = new SqlConnection(_cs))
            {
                c.Open();
                using (var cmd = new SqlCommand(MykoTable + @"
SELECT i.Num, i.strName, (SELECT COUNT(*) FROM MYKO_KAGIT_ORAN o WHERE o.nKagit = i.Num) FROM ITEM i
 WHERE (i.Kind = 98 OR i.strName LIKE '%croll%') ORDER BY i.Num", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        int id = r.GetInt32(0);
                        if (have.Contains(id)) continue;
                        l.Add(new ScrollInfo { Id = id, Name = r.IsDBNull(1) ? "Esya " + id : r.GetString(1).TrimEnd(), Count = r.GetInt32(2) });
                    }
            }
            return l.OrderBy(x => x.CategoryOrder).ThenBy(x => x.Name).ToList();
        }

        const string MykoTable = @"IF OBJECT_ID('dbo.MYKO_KAGIT_ORAN', 'U') IS NULL
CREATE TABLE dbo.MYKO_KAGIT_ORAN (nKagit int NOT NULL, bSeviye tinyint NOT NULL, nOran smallint NOT NULL,
 CONSTRAINT PK_MYKO_KAGIT_ORAN PRIMARY KEY (nKagit, bSeviye));";

        List<Step> MykoSteps(int scroll)
        {
            var have = new Dictionary<int, int>();
            using (var c = new SqlConnection(_cs))
            {
                c.Open();
                using (var cmd = new SqlCommand(MykoTable + " SELECT bSeviye, nOran FROM MYKO_KAGIT_ORAN WHERE nKagit = @k", c))
                {
                    cmd.Parameters.AddWithValue("@k", scroll);
                    using (var r = cmd.ExecuteReader()) while (r.Read()) have[r.GetByte(0)] = r.GetInt16(1);
                }
            }
            var l = new List<Step>();
            for (int lv = 0; lv < 10; lv++)
            {
                int v;
                bool set = have.TryGetValue(lv, out v);
                l.Add(new Step { Level = lv, Give = 1, Rate = set ? v : Classic[lv], OrigRate = Classic[lv], MinRate = set ? v : -1, MaxRate = set ? v : -2, Count = set ? 1 : 0 });
            }
            return l;
        }

        static int MostCommon(IEnumerable<int> v) { return v.GroupBy(x => x).OrderByDescending(g => g.Count()).ThenByDescending(g => g.Key).First().Key; }

        void StepEdited(int row)
        {
            if (_filling || row < 0) return;
            var st = gSteps.Rows[row].Tag as Step;
            var sc = SelScroll;
            if (st == null || sc == null) return;
            string s = Convert.ToString(gSteps.Rows[row].Cells[1].Value).Trim().Replace(',', '.').TrimStart('%');
            double v;
            if (!double.TryParse(s, System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out v) || v < 0 || v > 100)
            {
                MessageBox.Show(this, "Oran 0 ile 100 arasinda bir sayi olmali (ornek: 70 ya da 2,5).", "Upgrade");
                LoadSteps();
                return;
            }
            SetPending(sc.Id, st, (int)Math.Round(v * 100));
            LoadSteps();
            lbScrolls.Invalidate();
        }

        void SetPending(int scroll, Step st, int rate)
        {
            Dictionary<string, int> d;
            if (!_pending.TryGetValue(scroll, out d)) _pending[scroll] = d = new Dictionary<string, int>();
            if (rate == st.Rate && st.MinRate == st.MaxRate) d.Remove(st.Key); else d[st.Key] = rate;
            if (d.Count == 0) _pending.Remove(scroll);
            Status("Kaydedilmemis degisiklik: " + _pending.Sum(x => x.Value.Count) + " basamak. KAYDET'e basin.", false);
        }

        static bool IsPlusScroll(ScrollInfo sc) { return sc.Category == "Arti yukseltme"; }

        void ApplyClassic(bool all)
        {
            if (_db == null) { Status("Once BAGLAN.", true); return; }
            var targets = all ? lbScrolls.Items.Cast<ScrollInfo>().Where(IsPlusScroll).ToList() : (SelScroll != null ? new List<ScrollInfo> { SelScroll } : new List<ScrollInfo>());
            if (targets.Count == 0) { Status("Arti yukseltme kagidi bulunamadi.", true); return; }
            int n = 0;
            foreach (var sc in targets)
                foreach (var st in StepsOf(sc.Id))
                    if (st.Give == 1 && st.Level < Classic.Length) { SetPending(sc.Id, st, Classic[st.Level]); n++; }
            LoadSteps(); lbScrolls.Invalidate();
            Status(targets.Count + " kagitta " + n + " basamak klasik orana ayarlandi (+1/+2 %100, +3/+4 %70, +5 %60, +6 %30, +7 %5, +8 %2, +9 %1). KAYDET'e basin.", false);
        }

        void ScaleSel()
        {
            var sc = SelScroll;
            if (_db == null || sc == null) return;
            double f = (100.0 + (double)nScale.Value) / 100.0;
            foreach (var st in _steps)
                if (st.Give != 0)
                {
                    Dictionary<string, int> d;
                    int cur = _pending.TryGetValue(sc.Id, out d) && d.ContainsKey(st.Key) ? d[st.Key] : st.Rate;
                    SetPending(sc.Id, st, Math.Max(0, Math.Min(10000, (int)Math.Round(cur * f))));
                }
            LoadSteps(); lbScrolls.Invalidate();
        }

        List<Step> StepsOf(int scroll)
        {
            if (_myko.Contains(scroll)) return MykoSteps(scroll);
            return _db.Load(scroll).GroupBy(r => new { r.Level, r.Give }).Select(g => new Step
            {
                Level = g.Key.Level, Give = g.Key.Give, Rate = MostCommon(g.Select(r => (int)r.Rate)),
                MinRate = g.Min(r => (int)r.Rate), MaxRate = g.Max(r => (int)r.Rate), Indexes = g.Select(r => r.Index).ToList()
            }).ToList();
        }

        void Save()
        {
            if (_db == null || _pending.Count == 0) { Status("Kaydedilecek degisiklik yok.", false); return; }
            try
            {
                int n = 0;
                foreach (var kv in _pending)
                {
                    if (_myko.Contains(kv.Key))
                    {
                        using (var c = new SqlConnection(_cs))
                        {
                            c.Open();
                            foreach (var p in kv.Value)
                                using (var cmd = new SqlCommand(MykoTable + @" DELETE FROM MYKO_KAGIT_ORAN WHERE nKagit = @k AND bSeviye = @l;
INSERT INTO MYKO_KAGIT_ORAN (nKagit, bSeviye, nOran) VALUES (@k, @l, @o);", c))
                                {
                                    cmd.Parameters.AddWithValue("@k", kv.Key);
                                    cmd.Parameters.AddWithValue("@l", (byte)int.Parse(p.Key.Split(':')[0]));
                                    cmd.Parameters.AddWithValue("@o", (short)Math.Max(0, Math.Min(10000, p.Value)));
                                    n += cmd.ExecuteNonQuery() > 0 ? 1 : 0;
                                }
                        }
                        continue;
                    }
                    var steps = StepsOf(kv.Key).ToDictionary(s => s.Key);
                    foreach (var p in kv.Value)
                    {
                        Step st;
                        if (steps.TryGetValue(p.Key, out st)) n += _db.SetRate(st.Indexes, p.Value);
                    }
                }
                _pending.Clear();
                LoadSteps(); lbScrolls.Invalidate();
                Status("Kaydedildi: " + n + " tarif satiri guncellendi. Sunucuyu (Ebenezer) yeniden baslatin, oranlar o zaman gecerli olur.", false);
            }
            catch (Exception ex) { Status("Kaydedilemedi: " + ex.Message, true); }
        }

        void RestoreAll()
        {
            if (_db == null) return;
            if (MessageBox.Show(this, "Tum kagit oranlari ilk yedekteki orijinal degerlere dondurulsun mu?", "Upgrade", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            try
            {
                int n = _db.Restore();
                _pending.Clear(); LoadSteps(); lbScrolls.Invalidate();
                Status(n + " satir orijinale dondu. Sunucuyu yeniden baslatin.", false);
            }
            catch (Exception ex) { Status("Geri yuklenemedi: " + ex.Message, true); }
        }

        void LoadGrades()
        {
            try
            {
                var rates = _db.LoadGradeRates();
                var counts = _db.GradeCounts();
                for (int g = 1; g <= 3; g++)
                    for (int l = 0; l < 10; l++)
                        gGrade.Rows[g - 1].Cells[l + 1].Value = rates[g, l] < 0 ? "" : Pct(rates[g, l]);
                lblGrade.Text = counts[1] + counts[2] + counts[3] == 0
                    ? "DIKKAT: esya siniflari henuz alinmamis, bu tablo su an etkisiz (karakter editoru > Upgrade Oranlari > 'Esya siniflarini oyundan al')."
                    : "Sinifi bilinen esya: Low " + counts[1] + ", Middle " + counts[2] + ", High " + counts[3] + ".";
            }
            catch (Exception ex) { lblGrade.Text = "Sinif tablolari okunamadi: " + ex.Message; }
        }

        void FillGrade(int g, int[] v)
        {
            for (int l = 0; l < 10; l++) gGrade.Rows[g - 1].Cells[l + 1].Value = v == null ? "" : Pct(v[l]);
        }

        void SaveGrades()
        {
            if (_db == null) { lblGrade.Text = "Once BAGLAN."; return; }
            gGrade.EndEdit();
            var rates = new int[4, 10];
            for (int g = 1; g <= 3; g++)
                for (int l = 0; l < 10; l++)
                {
                    string s = Convert.ToString(gGrade.Rows[g - 1].Cells[l + 1].Value).Trim().Replace(',', '.').TrimStart('%');
                    double v;
                    if (s.Length == 0) { rates[g, l] = -1; continue; }
                    if (!double.TryParse(s, System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out v) || v < 0 || v > 100)
                    {
                        MessageBox.Show(this, GradeNames[g] + " +" + l + " hucresi 0 ile 100 arasinda olmali (ya da bos).", "Upgrade");
                        return;
                    }
                    rates[g, l] = (int)Math.Round(v * 100);
                }
            try
            {
                _db.SaveGradeRates(rates);
                LoadGrades();
                lblGrade.Text = "Kaydedildi. Oyunda +ayar_yenile yazin ya da sunucuyu yeniden baslatin.  " + lblGrade.Text;
            }
            catch (Exception ex) { MessageBox.Show(this, "Kaydedilemedi: " + ex.Message, "Upgrade"); }
        }

        void Calc()
        {
            gCalc.Rows.Clear();
            var sc = SelScroll;
            if (_db == null || sc == null) { lblCalc.Text = "Once BAGLAN ve 1. sekmeden bir kagit secin."; return; }
            int from = (int)nFrom.Value, to = (int)nTo.Value;
            if (to <= from) { lblCalc.Text = "Hedef, baslangictan buyuk olmali."; return; }
            Dictionary<string, int> pend;
            _pending.TryGetValue(sc.Id, out pend);
            double all = 1;
            for (int l = from; l < to; l++)
            {
                var st = _steps.FirstOrDefault(s => s.Give == 1 && s.Level == l);
                if (st == null) { gCalc.Rows.Add("+" + l + " > +" + (l + 1), "tarif yok", "-", "-"); all = 0; continue; }
                int rate = pend != null && pend.ContainsKey(st.Key) ? pend[st.Key] : st.Rate;
                double p = RealChance(rate);
                all *= p;
                gCalc.Rows.Add("+" + l + " > +" + (l + 1), "%" + (p * 100).ToString("0.##"), "%" + (all * 100).ToString("0.###"), p > 0 ? (1 / p).ToString("0.#") + " deneme" : "hic cikmaz");
            }
            lblCalc.Text = sc.Name + ":  +" + from + " esyayi tek seferde, hic yakmadan +" + to + " yapma sansi %" + (all * 100).ToString("0.###") +
                           (all > 0 ? "   (ortalama " + (1 / all).ToString("N0") + " esyadan biri)" : "");
        }

        // ================= cizim / yardimci =================
        void PaintBar(object sender, DataGridViewCellPaintingEventArgs e)
        {
            if (e.RowIndex < 0 || e.ColumnIndex != 2) return;
            var st = gSteps.Rows[e.RowIndex].Tag as Step;
            if (st == null) return;
            double v;
            string s = Convert.ToString(gSteps.Rows[e.RowIndex].Cells[1].Value).Replace(',', '.');
            if (!double.TryParse(s, System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out v)) v = 0;
            double p = RealChance((int)Math.Round(v * 100));
            e.PaintBackground(e.CellBounds, true);
            var r = new Rectangle(e.CellBounds.X + 4, e.CellBounds.Y + 5, (int)((e.CellBounds.Width - 70) * p), e.CellBounds.Height - 10);
            Color c = p >= 0.7 ? Color.FromArgb(70, 140, 70) : p >= 0.3 ? Color.FromArgb(170, 140, 50) : Color.FromArgb(170, 60, 50);
            using (var b = new SolidBrush(c)) e.Graphics.FillRectangle(b, r);
            TextRenderer.DrawText(e.Graphics, "%" + (p * 100).ToString("0.##") + (p <= 0 ? "  hep yanar" : p >= 0.999 ? "  hep cikar" : ""), Font,
                new Rectangle(e.CellBounds.X + 6, e.CellBounds.Y, e.CellBounds.Width - 8, e.CellBounds.Height), Color.White, TextFormatFlags.VerticalCenter | TextFormatFlags.Right);
            e.Handled = true;
        }

        void DrawScroll(object sender, DrawItemEventArgs e)
        {
            if (e.Index < 0) return;
            var sc = (ScrollInfo)lbScrolls.Items[e.Index];
            bool sel = (e.State & DrawItemState.Selected) != 0;
            using (var b = new SolidBrush(sel ? Color.FromArgb(80, 70, 45) : GridBg)) e.Graphics.FillRectangle(b, e.Bounds);
            string pend = _pending.ContainsKey(sc.Id) ? "  *" : "";
            if (sc.Id == TrinaId) using (var b = new SolidBrush(Color.FromArgb(70, 50, 90))) e.Graphics.FillRectangle(b, e.Bounds.X, e.Bounds.Y, 4, e.Bounds.Height);
            if (_myko.Contains(sc.Id)) pend = "  (tarifsiz)" + pend;
            TextRenderer.DrawText(e.Graphics, "[" + sc.Category + "]", Font, new Rectangle(e.Bounds.X + 4, e.Bounds.Y, 130, e.Bounds.Height), Color.Gray, TextFormatFlags.VerticalCenter);
            TextRenderer.DrawText(e.Graphics, sc.Name + pend, Font, new Rectangle(e.Bounds.X + 130, e.Bounds.Y, e.Bounds.Width - 130, e.Bounds.Height), _pending.ContainsKey(sc.Id) ? Gold : Color.Gainsboro, TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        }

        static string CategoryHelp(string cat)
        {
            switch (cat)
            {
                case "Arti yukseltme": return "Esyanin arti seviyesini bir artirir (+3 > +4). Basarisizlikta esya yanar (silinir), kagit her durumda harcanir.";
                case "Taki": return "Taki (yuzuk, kupe, kolye, kemer) yukseltme kagidi.";
                case "Ozellik (Enchant)": return "Esyaya STR / HP / DEX / INT / MAGIC ozelligi ekleyen kagit (esya numarasi ozel tariften degisir).";
                case "Element": return "Esyaya ates / buz / simsek ozelligi ekleyen ya da kaldiran kagit.";
                case "Direnc / Azaltma": return "Direnc ya da gereksinim azaltma kagidi.";
                default: return "Diger tarifler.";
            }
        }

        static string Pct(int rate) { return (rate / 100.0).ToString("0.##"); }

        void Status(string t, bool err) { lblStatus.Text = t; lblStatus.ForeColor = err ? Color.Salmon : Color.Silver; }

        TabPage Page(string t) { return new TabPage(t) { BackColor = DarkBg, ForeColor = Color.Gainsboro }; }
        static Label Lbl(string t) { return new Label { Text = t, AutoSize = true, Margin = new Padding(4, 7, 4, 0) }; }
        static Button Btn(string t, int w) { return new Button { Text = t, Width = w, Height = 30, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 52), ForeColor = Color.Gainsboro, Margin = new Padding(3) }; }
        static DataGridViewTextBoxColumn Col(string h, int w, bool ro) { return new DataGridViewTextBoxColumn { HeaderText = h, Width = w, ReadOnly = ro, SortMode = DataGridViewColumnSortMode.NotSortable }; }

        DataGridView Grid()
        {
            var g = new DataGridView
            {
                Dock = DockStyle.Fill, BackgroundColor = GridBg, BorderStyle = BorderStyle.None, AllowUserToAddRows = false, AllowUserToDeleteRows = false,
                AllowUserToResizeRows = false, RowHeadersVisible = false, SelectionMode = DataGridViewSelectionMode.CellSelect, EnableHeadersVisualStyles = false,
                GridColor = Color.FromArgb(60, 55, 50), RowTemplate = { Height = 30 }, ColumnHeadersHeight = 32
            };
            g.DefaultCellStyle.BackColor = GridBg; g.DefaultCellStyle.ForeColor = Color.Gainsboro;
            g.DefaultCellStyle.SelectionBackColor = Color.FromArgb(80, 70, 45); g.DefaultCellStyle.SelectionForeColor = Color.White;
            g.ColumnHeadersDefaultCellStyle.BackColor = PanelBg; g.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            return g;
        }

        const string HelpText =
@"MYKO UPGRADE EDITORU - NASIL CALISIR?

1) Sunucu nasil karar verir?
   Her denemede sunucu bir zar tutar: 0 ile (9000-10000 arasi rastgele bir sayi) arasinda.
   Oran zardan buyukse basarili olur. Bu yuzden '%95 ve uzeri' neredeyse her zaman cikar,
   '%100' her zaman cikar. 'Oyundaki gercek sans' sutunu bu hesabi sizin icin yapar.
   Basarisizlikta esya YANAR (silinir). Kagit her durumda harcanir.

2) Hangi oran kullanilir?
   a) Esyanin sinifi (Low / Middle / High) icin 2. sekmede o basamakta oran yazilmissa O ORAN.
   b) Yoksa 1. sekmedeki kagit turunun o basamaktaki orani.
   0) Listede '(tarifsiz)' yazan kagitlar (Charon'un Low / Middle class kagitlari gibi) icin yazdiginiz
      oran, o kagitla yapilan her denemede once gelir. Trina listenin en ustundedir.
   c) Tarifi olmayan Low / Middle class esyalar (Charon'un Low / Middle class kagitlari) icin
      2. sekme bossa klasik oranlar: +1/+2 %100, +3/+4 %70, +5 %60, +6 %30, +7 %5, +8 %2.

3) Oyunda kontrol
   Her upgrade denemesinde sohbet kutusunda bir satir cikar:
     Myko upgrade: esya 120110003 +3, tarif 100054, oran %70, zar 5234 -> BASARILI
   Tarif bulunamazsa 'Myko upgrade eslesmedi: ...' satiri cikar ve esya YAKILMAZ.
   Bir sorun olursa bu satirin ekran goruntusu yeterli.

4) Kaydettikten sonra
   Kagit oranlari (1. sekme): Ebenezer'i yeniden baslatin.
   Sinif oranlari (2. sekme): oyunda +ayar_yenile ya da Ebenezer'i yeniden baslatin.
   Ilk kayitta orijinal oranlar ITEM_UPGRADE_YEDEK_MYKO tablosuna yedeklenir;
   'Tum oranlari orijinale dondur' oradan geri yukler.

5) Hesap makinesi (3. sekme)
   Secili kagitla +N'den +M'ye hic yakmadan cikma sansini ve ortalama kac deneme gerektigini gosterir.
   Kaydedilmemis degisiklikler de hesaba katilir, yani kaydetmeden once deneyebilirsiniz.
";
    }
}
