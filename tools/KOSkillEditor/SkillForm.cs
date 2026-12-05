using System;
using System.Collections.Generic;
using System.Data;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;
using KOEditor;

namespace KOSkillEditor
{
    public class SkillForm : Form
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);
        static readonly Color PendingBg = Color.FromArgb(92, 78, 30);
        static readonly Color NaBg = Color.FromArgb(38, 36, 34);

        class View { public string Name, Chart; public string[] Keys; public bool Dps; public override string ToString() { return Name; } }
        static readonly View[] Views =
        {
            new View { Name = "Hasar dengesi", Chart = "t3dmg", Dps = true, Keys = new[] { "lvl", "mp", "cast", "cd", "range", "t1hit", "t2dmg", "t3dmg", "t3dot", "t3dur", "t3rad", "t3attr" } },
            new View { Name = "Animasyon ve kombo", Chart = "gecikme", Keys = new[] { "lvl", "gecikme", "bekleme", "cast", "animhiz", "animsure", "anim1", "animmod", "anim2", "t1combo", "t1act1", "t1act2", "t1act3" } },
            new View { Name = "Hiz ve sureler", Chart = "cast", Keys = new[] { "lvl", "mp", "hp", "cast", "animhiz", "animsure", "bekleme", "cd", "succ", "range", "t1rate", "t1combo", "t1delay", "t2rate", "t2arrow", "t2range", "t3dur", "t4dur" } },
            new View { Name = "Buff / debuff degerleri", Chart = "t4dur", Keys = new[] { "lvl", "mp", "cd", "t4dur", "t4rad", "t4as", "t4ms", "t4ac", "t4acp", "t4atk", "t4mat", "t4hp", "t4hpp", "t4mp", "t4mpp", "t4hit", "t4avo", "t4str", "t4sta", "t4dex", "t4int", "t4cha", "t4exp" } },
            new View { Name = "Direnc bufflari", Chart = "t4fr", Keys = new[] { "lvl", "mp", "t4dur", "t4fr", "t4cr", "t4lr", "t4mr", "t4dr", "t4pr" } },
            new View { Name = "Hepsi", Chart = "t3dmg", Dps = true, Keys = SkillModel.Fields.Select(f => f.Key).ToArray() },
        };
        const string DpsCol = "dps";

        readonly SkillModel _m = new SkillModel();
        TextBox tbServer, tbGame, tbSearch;
        CheckBox chkSql, chkCopies, chkOneCopy, chkChanged;
        ComboBox cbClass, cbNation, cbStage, cbTree, cbView, cbBulkField, cbBulkOp, cbChart;
        NumericUpDown nBulk;
        DataGridView grid;
        DataTable _dt;
        FlowLayoutPanel detail;
        Panel chart;
        Label lblStatus, lblPending;
        Button btnSave;
        TblTab tblTab;
        bool _building;
        Skill _sel;
        List<Skill> _shown = new List<Skill>();

        static string SettingsDir { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KOSkillEditor"); } }
        static string EditorSettingsDir { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KOEditor"); } }

        public SkillForm()
        {
            Text = "Myko Skill ve TBL Editoru";
            Width = 1400; Height = 860;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = DarkBg; ForeColor = Color.Gainsboro;
            Font = new Font("Segoe UI", 9f);
            Build();
            LoadSettings();
            FormClosing += (s, e) =>
            {
                if (_m.Changed.Any() && MessageBox.Show(this, "Kaydedilmemis degisiklikler var. Kaydetmeden cikilsin mi?", "Cikis", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) e.Cancel = true;
                else SaveSettings();
            };
        }

        // ================= arayuz =================
        void Build()
        {
            var top = new Panel { Dock = DockStyle.Top, Height = 64, BackColor = PanelBg, Padding = new Padding(8, 6, 8, 0) };
            var r1 = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 32, WrapContents = false };
            r1.Controls.Add(Lbl("SQL sunucu:"));
            tbServer = new TextBox { Width = 170, Text = @".\SQLEXPRESS" };
            r1.Controls.Add(tbServer);
            chkSql = new CheckBox { Text = "SQL kullanicisi (knight)", AutoSize = true, Margin = new Padding(8, 6, 16, 0) };
            r1.Controls.Add(chkSql);
            r1.Controls.Add(Lbl("Oyun klasoru (KOVeri):"));
            tbGame = new TextBox { Width = 300, Text = @"C:\KnightOnline\KOVeri" };
            r1.Controls.Add(tbGame);
            var bBrowse = Btn("Gozat...", 80);
            bBrowse.Click += (s, e) => { using (var d = new FolderBrowserDialog { SelectedPath = tbGame.Text }) if (d.ShowDialog(this) == DialogResult.OK) tbGame.Text = d.SelectedPath; };
            r1.Controls.Add(bBrowse);
            var bLoad = Btn("BAGLAN / YUKLE", 140); bLoad.BackColor = Color.FromArgb(60, 90, 50);
            bLoad.Click += (s, e) => LoadAll();
            r1.Controls.Add(bLoad);
            lblStatus = new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Color.Silver, Padding = new Padding(4, 4, 0, 0), Text = "Sunucu adini ve oyun klasorunu yazip BAGLAN / YUKLE'ye basin. Ikisinden biri olmasa da calisir." };
            top.Controls.Add(lblStatus); top.Controls.Add(r1);

            var tabs = new TabControl { Dock = DockStyle.Fill };
            var tSkill = new TabPage("  Skill dengesi  ") { BackColor = DarkBg, ForeColor = Color.Gainsboro };
            BuildSkillTab(tSkill);
            tabs.TabPages.Add(tSkill);
            var tHelp = new TabPage("  Nasil kullanilir?  ") { BackColor = DarkBg };
            tHelp.Controls.Add(new TextBox { Dock = DockStyle.Fill, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = GridBg, ForeColor = Color.Gainsboro, Font = new Font("Segoe UI", 10f), BorderStyle = BorderStyle.None, Text = HelpText });
            tabs.TabPages.Add(tHelp);
            tblTab = new TblTab();
            tblTab.Text = "  Gelismis: tum TBL dosyalari  ";
            tblTab.RootOf = () => tbGame.Text.Trim();
            tabs.TabPages.Add(tblTab);
            Directory.CreateDirectory(EditorSettingsDir);
            var srv = new ServerTab(EditorSettingsDir);
            srv.Text = "  Genel hizlar (gameserver.ini)  ";
            tabs.TabPages.Add(srv);
            tabs.SelectedIndexChanged += (s, e) => { if (tabs.SelectedTab == tblTab) tblTab.RefreshFiles(); };

            Controls.Add(tabs);
            Controls.Add(top);
        }

        void BuildSkillTab(TabPage page)
        {
            // --- filtre satiri ---
            var filt = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 34, BackColor = PanelBg, Padding = new Padding(6, 5, 6, 0), WrapContents = false };
            filt.Controls.Add(Lbl("Sinif:"));
            cbClass = Combo(110, "Hepsi", "Warrior", "Rogue", "Mage", "Priest", "Ozel (mob / nesne)");
            filt.Controls.Add(cbClass);
            filt.Controls.Add(Lbl("Irk:"));
            cbNation = Combo(80, "Hepsi", "Karus", "Elmorad");
            filt.Controls.Add(cbNation);
            filt.Controls.Add(Lbl("Asama:"));
            cbStage = Combo(95, "Hepsi", "Baslangic", "Meslek", "Usta");
            filt.Controls.Add(cbStage);
            filt.Controls.Add(Lbl("Agac:"));
            cbTree = Combo(105, "Hepsi");
            filt.Controls.Add(cbTree);
            filt.Controls.Add(Lbl("Ara (ad / no):"));
            tbSearch = new TextBox { Width = 140 };
            filt.Controls.Add(tbSearch);
            filt.Controls.Add(Lbl("Gorunum:"));
            cbView = new ComboBox { Width = 150, DropDownStyle = ComboBoxStyle.DropDownList };
            cbView.Items.AddRange(Views); cbView.SelectedIndex = 0;
            filt.Controls.Add(cbView);
            chkChanged = new CheckBox { Text = "Sadece degisenler", AutoSize = true, Margin = new Padding(10, 5, 0, 0) };
            filt.Controls.Add(chkChanged);

            var opt = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 28, BackColor = PanelBg, Padding = new Padding(6, 2, 6, 0), WrapContents = false };
            chkOneCopy = new CheckBox { Text = "Her skilli bir kez goster (Karus / Elmorad ve meslek / usta kopyalarini gizle)", AutoSize = true, Checked = true, Margin = new Padding(0, 3, 16, 0) };
            chkCopies = new CheckBox { Text = "Degisikligi skillin tum kopyalarina uygula", AutoSize = true, Checked = true, Margin = new Padding(0, 3, 0, 0), ForeColor = Gold };
            opt.Controls.Add(chkOneCopy); opt.Controls.Add(chkCopies);
            foreach (var c in new Control[] { cbClass, cbNation, cbStage, cbTree, cbView })
                ((ComboBox)c).SelectedIndexChanged += (s, e) => { if (s == cbClass) FillTrees(); if (s == cbView) BuildTable(); else Filter(); };
            tbSearch.TextChanged += (s, e) => Filter();
            chkChanged.CheckedChanged += (s, e) => Filter();
            chkOneCopy.CheckedChanged += (s, e) => { if (!chkOneCopy.Checked) chkCopies.Checked = false; Filter(); };
            chkCopies.CheckedChanged += (s, e) => { if (chkCopies.Checked) chkOneCopy.Checked = true; };

            // --- toplu degisiklik + kayit ---
            var bulk = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 36, BackColor = PanelBg, Padding = new Padding(6, 5, 6, 0), WrapContents = false };
            bulk.Controls.Add(new Label { Text = "TOPLU:", AutoSize = true, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Margin = new Padding(0, 6, 4, 0) });
            cbBulkField = new ComboBox { Width = 190, DropDownStyle = ComboBoxStyle.DropDownList };
            bulk.Controls.Add(cbBulkField);
            cbBulkOp = Combo(120, "% olarak ayarla", "ekle / cikar", "esitle");
            bulk.Controls.Add(cbBulkOp);
            nBulk = new NumericUpDown { Width = 80, Minimum = -100000, Maximum = 100000, DecimalPlaces = 1, Value = 100 };
            bulk.Controls.Add(nBulk);
            cbBulkOp.SelectedIndexChanged += (s, e) => nBulk.Value = cbBulkOp.SelectedIndex == 0 ? 100 : 0;
            var bAll = Btn("Listedekilere uygula", 150); bAll.Click += (s, e) => Bulk(false); bulk.Controls.Add(bAll);
            var bSelB = Btn("Secili satirlara", 120); bSelB.Click += (s, e) => Bulk(true); bulk.Controls.Add(bSelB);
            lblPending = new Label { AutoSize = true, ForeColor = Color.Khaki, Margin = new Padding(16, 6, 0, 0), Text = "" };
            bulk.Controls.Add(lblPending);

            var saveBar = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 72, BackColor = PanelBg, Padding = new Padding(6, 5, 6, 0), WrapContents = true };
            btnSave = Btn("KAYDET (sunucu + oyun)", 180); btnSave.BackColor = Color.FromArgb(60, 90, 50); btnSave.Click += (s, e) => Save();
            saveBar.Controls.Add(btnSave);
            var bRogue = Btn("Rogue hazir ayari (5 Aralik)", 200); bRogue.BackColor = Color.FromArgb(50, 70, 110); bRogue.Click += (s, e) => RogueHazirAyar();
            saveBar.Controls.Add(bRogue);
            var bCancel = Btn("Kaydedilmemisleri iptal", 170); bCancel.Click += (s, e) => { foreach (var x in _m.Skills) x.Pending.Clear(); RefreshValues(); };
            saveBar.Controls.Add(bCancel);
            var bSync = Btn("Uyusmazliklari duzelt", 160); bSync.Click += (s, e) => SyncMismatch();
            saveBar.Controls.Add(bSync);
            var bRevSel = Btn("Secili skill(ler)i orijinale dondur", 230); bRevSel.BackColor = Color.FromArgb(110, 50, 40); bRevSel.Click += (s, e) => Restore(true);
            saveBar.Controls.Add(bRevSel);
            var bRevAll = Btn("TUM skilleri orijinale dondur", 200); bRevAll.BackColor = Color.FromArgb(110, 50, 40); bRevAll.Click += (s, e) => Restore(false);
            saveBar.Controls.Add(bRevAll);
            var bKombo = Btn("Meslek / R kombo sureleri", 190); bKombo.Click += (s, e) => KomboOzelPenceresi();
            saveBar.Controls.Add(bKombo);
            var bMeslek = Btn("Meslek bekleme / animasyon hizi", 220); bMeslek.Click += (s, e) => MeslekBeklemeAnimPenceresi();
            saveBar.Controls.Add(bMeslek);

            // --- grafik ---
            var chartBox = new Panel { Dock = DockStyle.Bottom, Height = 190, BackColor = GridBg };
            var chartTop = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 28, BackColor = PanelBg, Padding = new Padding(6, 2, 6, 0), WrapContents = false };
            chartTop.Controls.Add(new Label { Text = "KARSILASTIRMA GRAFIGI:", AutoSize = true, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Margin = new Padding(0, 5, 4, 0) });
            cbChart = new ComboBox { Width = 200, DropDownStyle = ComboBoxStyle.DropDownList };
            cbChart.SelectedIndexChanged += (s, e) => chart.Invalidate();
            chartTop.Controls.Add(cbChart);
            chartTop.Controls.Add(new Label { Text = "(listede gorunen skiller, listedeki sirayla; ustune gelince deger yazar)", AutoSize = true, ForeColor = Color.Gray, Margin = new Padding(8, 5, 0, 0) });
            chart = new DoubleBufferedPanel { Dock = DockStyle.Fill, BackColor = GridBg };
            chart.Paint += DrawChart;
            var tip = new ToolTip();
            chart.MouseMove += (s, e) => { var t = ChartHit(e.Location); if (tip.GetToolTip(chart) != t) tip.SetToolTip(chart, t); };
            chart.MouseClick += (s, e) => { var sk = ChartSkill(e.Location); if (sk != null) SelectSkill(sk); };
            chartBox.Controls.Add(chart); chartBox.Controls.Add(chartTop);

            // --- detay paneli ---
            var right = new Panel { Dock = DockStyle.Right, Width = 410, BackColor = PanelBg, Padding = new Padding(4) };
            detail = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.TopDown, WrapContents = false, AutoScroll = true, BackColor = PanelBg };
            right.Controls.Add(detail);

            // --- tablo ---
            grid = new DataGridView
            {
                Dock = DockStyle.Fill, AllowUserToAddRows = false, AllowUserToDeleteRows = false, AllowUserToResizeRows = false,
                RowHeadersVisible = false, SelectionMode = DataGridViewSelectionMode.FullRowSelect, MultiSelect = true, BackgroundColor = GridBg,
                BorderStyle = BorderStyle.FixedSingle, EnableHeadersVisualStyles = false, AutoGenerateColumns = true,
                ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode.DisableResizing, ColumnHeadersHeight = 48, ShowCellToolTips = true
            };
            grid.DefaultCellStyle.BackColor = GridBg; grid.DefaultCellStyle.ForeColor = Color.White;
            grid.DefaultCellStyle.SelectionBackColor = Color.FromArgb(90, 72, 40);
            grid.ColumnHeadersDefaultCellStyle.BackColor = PanelBg; grid.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            grid.ColumnHeadersDefaultCellStyle.WrapMode = DataGridViewTriState.True;
            grid.CellFormatting += GridFormat;
            grid.CellBeginEdit += (s, e) =>
            {
                var f = ColField(e.ColumnIndex);
                var sk = RowSkill(e.RowIndex);
                if (f == null || f.Names || f.Choices != null || sk == null || !sk.Available(f)) e.Cancel = true;
            };
            grid.CellValueChanged += GridEdited;
            grid.DataError += (s, e) => { e.Cancel = true; Status("Gecersiz sayi.", true); };
            grid.SelectionChanged += (s, e) => { if (!_building) { var sk = grid.CurrentRow != null ? RowSkill(grid.CurrentRow.Index) : null; if (sk != _sel) ShowDetail(sk); } };
            grid.ColumnHeaderMouseClick += (s, e) => chart.Invalidate();
            grid.Sorted += (s, e) => { _shown = VisibleSkills(); chart.Invalidate(); };

            var mid = new Panel { Dock = DockStyle.Fill };
            mid.Controls.Add(grid);
            mid.Controls.Add(right);

            page.Controls.Add(mid);
            page.Controls.Add(chartBox);
            page.Controls.Add(bulk);
            page.Controls.Add(saveBar);
            page.Controls.Add(opt);
            page.Controls.Add(filt);
            ShowDetail(null);
        }

        // ================= yukleme =================
        void LoadAll()
        {
            if (_m.Changed.Any() && MessageBox.Show(this, "Kaydedilmemis degisiklikler silinecek. Devam?", "Yukle", MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            Cursor = Cursors.WaitCursor;
            var notes = new List<string>();
            try
            {
                _m.ConnectionString = null; _m.DataDir = null;
                if (tbServer.Text.Trim().Length > 0)
                {
                    var cs = SkillModel.BuildConnection(tbServer.Text.Trim(), chkSql.Checked);
                    try { using (var c = new System.Data.SqlClient.SqlConnection(cs)) c.Open(); _m.ConnectionString = cs; }
                    catch (Exception ex) { notes.Add("Veritabanina baglanilamadi (" + ex.Message.Split('\n')[0].Trim() + ")"); }
                }
                _m.DataDir = SkillModel.ResolveDataDir(tbGame.Text.Trim());
                if (_m.DataDir == null && tbGame.Text.Trim().Length > 0) notes.Add("Oyun klasorunde Data bulunamadi");
                if (_m.ConnectionString == null && _m.DataDir == null) { Status(string.Join(". ", notes) + ". Hicbir sey yuklenemedi.", true); return; }
                _m.Load();
                SaveSettings();
                Status("Yuklendi: " + _m.LoadReport + (notes.Count > 0 ? "   (" + string.Join(". ", notes) + ")" : ""), notes.Count > 0);
                BuildTable();
            }
            catch (Exception ex) { Status("Hata: " + ex.Message, true); }
            finally { Cursor = Cursors.Default; }
        }

        void FillTrees()
        {
            int cls = cbClass.SelectedIndex;
            cbTree.Items.Clear();
            cbTree.Items.Add("Hepsi"); cbTree.Items.Add("Temel");
            int c = cls >= 1 && cls <= 4 ? cls : 0;
            for (int t = 5; t <= 7; t++) cbTree.Items.Add(c > 0 ? SkillModel.TreeName(c, t) : "Agac " + (t - 4));
            cbTree.Items.Add("Master");
            cbTree.SelectedIndex = 0;
        }

        View CurView { get { return (View)cbView.SelectedItem; } }

        void BuildTable()
        {
            if (cbTree.Items.Count <= 1) FillTrees();
            _building = true;
            var v = CurView;
            _dt = new DataTable();
            _dt.Columns.Add("_id", typeof(int));
            _dt.Columns.Add("No", typeof(int));
            _dt.Columns.Add("Skill adi", typeof(string));
            _dt.Columns.Add("Sinif", typeof(string));
            _dt.Columns.Add("Agac", typeof(string));
            _dt.Columns.Add("Tur", typeof(string));
            foreach (var k in v.Keys) _dt.Columns.Add(k, typeof(double));
            if (v.Dps) _dt.Columns.Add(DpsCol, typeof(double));
            foreach (var s in _m.Skills)
            {
                var r = _dt.NewRow();
                r[0] = s.Id; r[1] = s.Id; r[2] = s.Name; r[3] = s.ClassText; r[4] = s.TreeText;
                r[5] = string.Join(" + ", new[] { s.Type1, s.Type2 }.Where(t => t > 0).Select(SkillModel.TypeName));
                _dt.Rows.Add(r);
                FillRow(r, s);
            }
            grid.DataSource = null;
            grid.DataSource = _dt;
            grid.Columns[0].Visible = false;
            grid.Columns[1].Width = 58; grid.Columns[2].Width = 130; grid.Columns[3].Width = 128; grid.Columns[4].Width = 70; grid.Columns[5].Width = 80;
            for (int i = 1; i <= 5; i++) grid.Columns[i].ReadOnly = true;
            grid.Columns[2].Frozen = true;
            foreach (var k in v.Keys)
            {
                var f = SkillModel.Get(k);
                var col = grid.Columns[k];
                col.HeaderText = Title(f);
                col.ToolTipText = f.Help;
                col.Width = 70;
                col.DefaultCellStyle.Alignment = DataGridViewContentAlignment.MiddleRight;
                col.DefaultCellStyle.Format = f.Scale == 1 ? "0" : "0.0";
                if (f.Names || f.Choices != null) col.ReadOnly = true;
            }
            if (v.Dps)
            {
                var col = grid.Columns[DpsCol];
                col.HeaderText = "Hasar / saniye (yaklasik)";
                col.ToolTipText = "Buyu hasari / (hazirlama + bekleme). Sadece karsilastirma icin kabaca bir olcu: buyuk = daha guclu skill.";
                col.ReadOnly = true; col.Width = 82; col.DefaultCellStyle.Format = "0.0";
                col.DefaultCellStyle.ForeColor = Color.LightSkyBlue; col.DefaultCellStyle.Alignment = DataGridViewContentAlignment.MiddleRight;
            }

            cbBulkField.Items.Clear();
            foreach (var k in v.Keys) { var f = SkillModel.Get(k); if (!f.Names && f.Choices == null) cbBulkField.Items.Add(new FieldOpt { F = f }); }
            if (cbBulkField.Items.Count > 0) cbBulkField.SelectedIndex = Math.Max(0, cbBulkField.Items.Cast<FieldOpt>().ToList().FindIndex(o => o.F.Key == v.Chart));
            cbChart.Items.Clear();
            if (v.Dps) cbChart.Items.Add(new FieldOpt { F = null });
            foreach (var k in v.Keys) { var f = SkillModel.Get(k); if (!f.Names && f.Choices == null) cbChart.Items.Add(new FieldOpt { F = f }); }
            int pre = cbChart.Items.Cast<FieldOpt>().ToList().FindIndex(o => o.F != null && o.F.Key == v.Chart);
            cbChart.SelectedIndex = Math.Max(0, pre);
            _building = false;
            Filter();
        }

        class FieldOpt
        {
            public Field F;
            public override string ToString() { return F == null ? "Hasar / saniye (yaklasik)" : Title(F); }
        }

        static string Title(Field f) { return f.Label + (f.Unit.Length > 0 && !f.Label.EndsWith(f.Unit) ? " (" + f.Unit + ")" : ""); }

        static double Dps(Skill s)
        {
            var dmg = s.Value(SkillModel.Get("t3dmg"));
            if (!s.Has(SkillModel.Get("t3dmg")) || dmg == null || dmg.Value >= 0) return double.NaN;
            double cyc = ((s.Value(SkillModel.Get("cast")) ?? 0) + (s.Value(SkillModel.Get("cd")) ?? 0)) / 10.0;
            return -dmg.Value / Math.Max(1.0, cyc);
        }

        void FillRow(DataRow r, Skill s)
        {
            foreach (var k in CurView.Keys)
            {
                var f = SkillModel.Get(k);
                var v = s.Available(f) ? s.Value(f) : null;
                r[k] = v.HasValue ? (object)f.Show(v.Value) : DBNull.Value;
            }
            if (CurView.Dps) { double d = Dps(s); r[DpsCol] = double.IsNaN(d) ? (object)DBNull.Value : d; }
        }

        void Filter()
        {
            if (_dt == null || _building) return;
            int cls = cbClass.SelectedIndex, nat = cbNation.SelectedIndex, st = cbStage.SelectedIndex, tr = cbTree.SelectedIndex;
            string q = tbSearch.Text.Trim().ToLowerInvariant();
            var famSeen = new HashSet<string>();
            // Buff / direnc gorunumunde o degerleri hic kullanmayan skilller listelenmez
            var common = new HashSet<string> { "lvl", "mp", "hp", "cast", "cd", "range", "succ" };
            var specific = CurView.Name == "Hepsi" || CurView.Name == "Hiz ve sureler" || CurView.Name == "Hasar dengesi" ? new List<Field>() : CurView.Keys.Where(k => !common.Contains(k)).Select(SkillModel.Get).ToList();
            var ok = new HashSet<int>();
            foreach (var s in _m.Skills)
            {
                if (cls >= 1 && cls <= 4 && s.BaseClass != cls) continue;
                if (cls == 5 && s.BaseClass != 0) continue;
                if (nat > 0 && s.Nation != nat) continue;
                if (st > 0 && s.Stage != st) continue;
                if (tr == 1 && s.Tree != 0) continue;
                if (tr >= 2 && tr <= 4 && s.Tree != tr + 3) continue;
                if (tr == 5 && s.Tree != 8) continue;
                if (q.Length > 0 && !(s.Name.ToLowerInvariant().Contains(q) || s.Id.ToString().StartsWith(q))) continue;
                if (chkChanged.Checked && s.Pending.Count == 0) continue;
                if (specific.Count > 0 && !specific.Any(s.Available)) continue;
                if (chkOneCopy.Checked && nat == 0 && st == 0 && !famSeen.Add(s.Family)) continue;
                ok.Add(s.Id);
            }
            _building = true;
            _dt.DefaultView.RowFilter = ok.Count == 0 ? "_id = -1" : ok.Count == _m.Skills.Count ? "" : "_id IN (" + string.Join(",", ok) + ")";
            _building = false;
            _shown = VisibleSkills();
            // Listede hic kullanilmayan sutunlari gizle (orn. mage listesinde ok hasari)
            foreach (var k in CurView.Keys) grid.Columns[k].Visible = _shown.Count == 0 || _shown.Any(x => x.Available(SkillModel.Get(k)));
            UpdatePending();
            chart.Invalidate();
            if (grid.Rows.Count > 0 && (_sel == null || !ok.Contains(_sel.Id))) ShowDetail(RowSkill(0));
        }

        List<Skill> VisibleSkills()
        {
            var l = new List<Skill>();
            foreach (DataGridViewRow r in grid.Rows) { var s = RowSkill(r.Index); if (s != null) l.Add(s); }
            return l;
        }

        Skill RowSkill(int row)
        {
            if (row < 0 || row >= grid.Rows.Count) return null;
            var drv = grid.Rows[row].DataBoundItem as DataRowView;
            Skill s;
            return drv != null && _m.ById.TryGetValue((int)drv.Row[0], out s) ? s : null;
        }

        Field ColField(int col)
        {
            if (col < 0 || col >= grid.Columns.Count) return null;
            var n = grid.Columns[col].DataPropertyName;
            return SkillModel.Fields.FirstOrDefault(f => f.Key == n);
        }

        void GridFormat(object sender, DataGridViewCellFormattingEventArgs e)
        {
            var f = ColField(e.ColumnIndex);
            if (f == null) return;
            var s = RowSkill(e.RowIndex);
            if (s == null) return;
            if (!s.Available(f)) { e.CellStyle.BackColor = NaBg; e.Value = ""; e.FormattingApplied = true; return; }
            if ((f.Names || f.Choices != null) && e.Value is double) { e.Value = SkillModel.NameOf(f, (int)(double)e.Value); e.FormattingApplied = true; }
            var cell = grid.Rows[e.RowIndex].Cells[e.ColumnIndex];
            if (s.Pending.ContainsKey(f.Key))
            {
                e.CellStyle.BackColor = PendingBg;
                cell.ToolTipText = "Kaydedilmedi. Eski deger: " + (s.Saved(f).HasValue ? f.ShowText(s.Saved(f).Value) : "-");
            }
            else if (s.Mismatch(f))
            {
                e.CellStyle.ForeColor = Color.Orange;
                cell.ToolTipText = "Sunucu ve oyun dosyasi farkli!  Sunucu: " + f.ShowText(s.Db[f.Key]) + "   Oyun dosyasi: " + f.ShowText(s.Tbl[f.Key]) + "\n'Uyusmazliklari duzelt' sunucudaki degeri oyun dosyasina yazar.";
            }
            else cell.ToolTipText = f.Help;
        }

        void GridEdited(object sender, DataGridViewCellEventArgs e)
        {
            if (_building || e.RowIndex < 0) return;
            var f = ColField(e.ColumnIndex);
            var s = RowSkill(e.RowIndex);
            if (f == null || s == null) return;
            var v = grid.Rows[e.RowIndex].Cells[e.ColumnIndex].Value;
            if (v == null || v is DBNull) return;
            SetValue(s, f, f.Raw(Convert.ToDouble(v)));
        }

        // Degeri yazar (kopyalara da), tabloyu ve detayi tazeler
        bool SetValue(Skill s, Field f, long raw, bool refresh = true)
        {
            var err = _m.Check(f, raw);
            if (err != null) { Status(err, true); if (refresh) RefreshValues(); return false; }
            var targets = chkCopies.Checked ? _m.Skills.Where(x => x.Family == s.Family) : new[] { s };
            var animMod = SkillModel.Get("animmod");
            var anim1 = SkillModel.Get("anim1");
            int autoAnim = 0;
            foreach (var t in targets)
            {
                if (!t.Available(f)) continue;
                long old = t.Value(f) ?? 0;
                if (t.Saved(f) == raw && !t.Mismatch(f)) t.Pending.Remove(f.Key);
                else t.Pending[f.Key] = raw;

                // myko: hazirlama suresi 0 yapilinca animasyon degismesin: hazirlama animasyonu olan skillde
                // animasyon modu kendiliginden "sure 0 da olsa animasyon" olur.
                if (f.Key == "cast" && old > 0 && raw == 0 && t.Available(animMod) && (t.Value(anim1) ?? -1) >= 0 && (t.Value(animMod) ?? 0) == 0)
                {
                    if (t.Saved(animMod) == 1) t.Pending.Remove(animMod.Key); else t.Pending[animMod.Key] = 1;
                    autoAnim++;
                }
            }
            if (refresh) RefreshValues();
            if (autoAnim > 0) Status("Hazirlama suresi 0: animasyon degismesin diye 'Animasyon modu' = 'Sure 0 da olsa animasyon' yapildi (" + autoAnim + " skill). Istemezseniz detaydan 'Otomatik' secin.", false);
            return true;
        }

        void RefreshValues()
        {
            if (_dt == null) return;
            _building = true;
            foreach (DataRow r in _dt.Rows) { Skill s; if (_m.ById.TryGetValue((int)r[0], out s)) FillRow(r, s); }
            _building = false;
            grid.Invalidate();
            chart.Invalidate();
            UpdatePending();
            if (_sel != null) ShowDetail(_sel);
        }

        void UpdatePending()
        {
            int n = _m.Changed.Count(), v = _m.Changed.Sum(s => s.Pending.Count);
            lblPending.Text = n == 0 ? "Kaydedilmemis degisiklik yok." : n + " skillde " + v + " degisiklik kaydedilmedi (sari hucreler).";
            btnSave.Text = n == 0 ? "KAYDET (sunucu + oyun)" : "KAYDET (" + n + " skill)";
        }

        // ================= detay =================
        void SelectSkill(Skill s)
        {
            foreach (DataGridViewRow r in grid.Rows)
                if (RowSkill(r.Index) == s) { grid.CurrentCell = r.Cells[2]; break; }
        }

        // myko: sag panel her skill seciminde / kayitta bastan kuruluyor. Eskiden eski kontroller, her alan icin acilan
        // ToolTip'ler ve yazi tipleri hic serbest birakilmiyordu; bir sure kayit yapinca Windows'un pencere / GDI siniri
        // (10000) doluyor, editor arka planda "pencere tanitici olusturulamadi" hatasi verip kaydetmiyordu.
        readonly ToolTip _detailTip = new ToolTip { AutoPopDelay = 20000 };
        Font _fBaslik, _fGrup, _fKucuk;
        readonly Dictionary<float, Font> _fYardim = new Dictionary<float, Font>();
        bool _detailKuruluyor;

        Font YardimFont(float size)
        {
            Font f;
            if (!_fYardim.TryGetValue(size, out f)) _fYardim[size] = f = new Font(Font.FontFamily, size);
            return f;
        }

        void ShowDetail(Skill s)
        {
            if (_detailKuruluyor) return;
            _detailKuruluyor = true;
            try { ShowDetailKur(s); }
            finally { _detailKuruluyor = false; }
        }

        void ShowDetailKur(Skill s)
        {
            _sel = s;
            int scroll = detail.VerticalScroll.Value;
            detail.SuspendLayout();
            _detailTip.RemoveAll();
            var eskiler = detail.Controls.Cast<Control>().ToList();
            detail.Controls.Clear();
            // eski kontroller, olay isleyicileri bittikten sonra serbest birakilir (deger kutusunun kendi
            // Leave / Enter olayi sirasinda panel yenilenebiliyor)
            if (eskiler.Count > 0 && IsHandleCreated) BeginInvoke((Action)(() => { foreach (var c in eskiler) c.Dispose(); }));
            else foreach (var c in eskiler) c.Dispose();
            if (_fBaslik == null)
            {
                _fBaslik = new Font(Font.FontFamily, 12f, FontStyle.Bold);
                _fGrup = new Font(Font, FontStyle.Bold);
                _fKucuk = new Font(Font.FontFamily, 7.5f);
            }
            int w = 375;
            if (s == null)
            {
                detail.Controls.Add(new Label { Width = w, Height = 120, ForeColor = Color.Silver, Text = "Soldaki listeden bir skill secin.\n\nBurada skillin TUM ayarlari gruplar halinde, her birinin ne ise yaradigi ile birlikte gorunur." });
                detail.ResumeLayout(); return;
            }
            detail.Controls.Add(new Label { Width = w, Height = 26, ForeColor = Gold, Font = _fBaslik, Text = s.Name + "  (" + s.Id + ")" });
            detail.Controls.Add(new Label { Width = w, AutoSize = false, Height = 20, ForeColor = Color.Silver, Text = s.ClassText + " - " + s.TreeText + " agaci" });
            string desc = s.Desc.Length > 0 && !s.Desc.Contains("?") ? s.Desc : s.DbDesc.Contains("?") ? "" : s.DbDesc;
            if (desc.Length > 0) detail.Controls.Add(Wrap(desc, w, Color.Gainsboro));
            int copies = _m.Skills.Count(x => x.Family == s.Family);
            if (copies > 1) detail.Controls.Add(Wrap(chkCopies.Checked ? "Bu skillin " + copies + " kopyasi var (Karus / Elmorad, meslek / usta). Degisiklik hepsine uygulanir." : "Bu skillin " + copies + " kopyasi var. Simdi SADECE bu kopya degisir.", w, chkCopies.Checked ? Color.YellowGreen : Color.Orange));

            foreach (var grp in SkillModel.Fields.Where(s.Available).GroupBy(f => f.Group))
            {
                detail.Controls.Add(new Label { Width = w, Height = 28, ForeColor = Gold, Font = _fGrup, Padding = new Padding(0, 10, 0, 0), Text = grp.Key.ToUpperInvariant() });
                foreach (var f in grp) detail.Controls.Add(FieldEditor(s, f, w));
            }
            detail.Controls.Add(Wrap("Kaynak: sunucu veritabani (MAGIC tablolari) gercek hasari belirler; oyun dosyasi (Data\\Skill_Magic_*.tbl) hazirlama / bekleme suresini ve skill bilgisini belirler. Bu editor ikisini birlikte degistirir.", w, Color.Gray));
            detail.ResumeLayout();
            try { detail.VerticalScroll.Value = Math.Min(scroll, detail.VerticalScroll.Maximum); detail.PerformLayout(); } catch { }
        }

        Control FieldEditor(Skill s, Field f, int w)
        {
            var p = new Panel { Width = w, Height = 26 };
            var lab = new Label { Left = 0, Top = 4, Width = 170, Text = f.Label, ForeColor = s.Pending.ContainsKey(f.Key) ? Color.Khaki : Color.White };
            p.Controls.Add(lab);
            long cur = s.Value(f) ?? 0;
            Control ed;
            if (f.Anim)
            {
                var vals = new List<int> { -1 };
                vals.AddRange(SkillModel.AnimNames.Keys.OrderBy(x => x));
                if (!vals.Contains((int)cur)) vals.Add((int)cur);
                var cb = new ComboBox { Left = 172, Top = 1, Width = 122, DropDownStyle = ComboBoxStyle.DropDownList, DropDownWidth = 230 };
                foreach (var v in vals) cb.Items.Add(SkillModel.AnimName(v));
                cb.SelectedIndex = vals.IndexOf((int)cur);
                cb.SelectedIndexChanged += (o, e) => SetValue(s, f, vals[cb.SelectedIndex]);
                ed = cb;
            }
            else if (f.Choices != null)
            {
                var cb = new ComboBox { Left = 172, Top = 1, Width = 122, DropDownStyle = ComboBoxStyle.DropDownList, DropDownWidth = 200 };
                foreach (var c in f.Choices) cb.Items.Add(c);
                cb.SelectedIndex = cur >= 0 && cur < f.Choices.Length ? (int)cur : 0;
                cb.SelectedIndexChanged += (o, e) => SetValue(s, f, cb.SelectedIndex);
                ed = cb;
            }
            else if (f.Names)
            {
                var cb = new ComboBox { Left = 172, Top = 1, Width = 110, DropDownStyle = ComboBoxStyle.DropDownList };
                for (int i = 0; i <= 6; i++) cb.Items.Add(SkillModel.ElementName(i));
                cb.SelectedIndex = cur >= 0 && cur <= 6 ? (int)cur : 0;
                cb.SelectedIndexChanged += (o, e) => SetValue(s, f, cb.SelectedIndex);
                ed = cb;
            }
            else
            {
                var n = new NumericUpDown { Left = 172, Top = 1, Width = 90, Minimum = -1000000, Maximum = 1000000, DecimalPlaces = f.Scale == 1 ? 0 : 1, Increment = f.Scale == 1 ? 1 : 0.1m };
                n.Value = (decimal)f.Show(cur);
                if (s.Pending.ContainsKey(f.Key)) n.BackColor = Color.LightYellow;
                EventHandler commit = (o, e) => { long raw = f.Raw((double)n.Value); if (raw != (s.Value(f) ?? 0)) SetValue(s, f, raw); };
                n.Leave += commit;
                n.KeyDown += (o, e) => { if (e.KeyCode == Keys.Enter) { commit(o, e); e.SuppressKeyPress = true; } };
                ed = n;
            }
            p.Controls.Add(ed);
            p.Controls.Add(new Label { Left = 266, Top = 4, Width = 30, Text = f.Unit, ForeColor = Color.Silver });
            string src = f.DbCol != null && f.TblCol != null ? "sunucu + oyun" : f.DbCol != null ? "sadece sunucu" : "sadece oyun";
            var srcLab = new Label { Left = 296, Top = 4, Width = 80, Text = src, ForeColor = Color.Gray, Font = _fKucuk };
            p.Controls.Add(srcLab);
            _detailTip.SetToolTip(lab, f.Help); _detailTip.SetToolTip(ed, f.Help);

            var box = new FlowLayoutPanel { Width = w, FlowDirection = FlowDirection.TopDown, WrapContents = false, AutoSize = true, Margin = new Padding(0, 0, 0, 2) };
            box.Controls.Add(p);
            box.Controls.Add(Wrap(f.Help, w, Color.Gray, 7.8f));
            if (s.Mismatch(f) && !s.Pending.ContainsKey(f.Key))
                box.Controls.Add(Wrap("Dikkat: sunucuda " + f.ShowText(s.Db[f.Key]) + ", oyun dosyasinda " + f.ShowText(s.Tbl[f.Key]) + ". Deger yazarsaniz ikisi de ayni olur.", w, Color.Orange, 7.8f));
            if (s.Pending.ContainsKey(f.Key) && s.Saved(f).HasValue)
                box.Controls.Add(Wrap("Kaydedilmedi. Eski deger: " + f.ShowText(s.Saved(f).Value) + " " + f.Unit, w, Color.Khaki, 7.8f));
            return box;
        }

        Label Wrap(string text, int w, Color c, float size = 0)
        {
            var l = new Label { Width = w, ForeColor = c, Text = text, Margin = new Padding(0, 0, 0, 4) };
            if (size > 0) l.Font = YardimFont(size);
            using (var g = CreateGraphics()) l.Height = (int)Math.Ceiling(g.MeasureString(text, l.Font, w).Height) + 2;
            return l;
        }

        // ================= toplu =================
        void Bulk(bool selectedOnly)
        {
            var fo = cbBulkField.SelectedItem as FieldOpt;
            if (fo == null || fo.F == null) return;
            var f = fo.F;
            var list = selectedOnly ? grid.SelectedRows.Cast<DataGridViewRow>().Select(r => RowSkill(r.Index)).Where(x => x != null).ToList() : _shown;
            list = list.Where(x => x.Available(f)).ToList();
            if (list.Count == 0) { Status("Bu alani kullanan skill yok (listede / secili satirlarda).", true); return; }
            double x0 = (double)nBulk.Value;
            string what = cbBulkOp.SelectedIndex == 0 ? "%" + x0 + " yapilacak (100 = degismez, 200 = iki kati, 50 = yarisi)" : cbBulkOp.SelectedIndex == 1 ? (x0 >= 0 ? "+" : "") + x0 + " eklenecek" : x0 + " yapilacak";
            if (MessageBox.Show(this, list.Count + " skillin '" + f.Label + "' degeri " + what + ".\nKAYDET'e basana kadar hicbir sey yazilmaz. Devam?", "Toplu degisiklik", MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            int ok = 0, bad = 0;
            foreach (var s in list)
            {
                double cur = f.Show(s.Value(f) ?? 0), nv;
                if (cbBulkOp.SelectedIndex == 0) nv = cur * x0 / 100.0;
                else if (cbBulkOp.SelectedIndex == 1) nv = cur + x0;
                else nv = x0;
                if (SetValue(s, f, f.Raw(nv), false)) ok++; else bad++;
            }
            RefreshValues();
            Status(ok + " skill degisti" + (bad > 0 ? ", " + bad + " skill sinir disina ciktigi icin degismedi" : "") + ". KAYDET'e basmayi unutmayin.", bad > 0);
        }

        void SyncMismatch()
        {
            if (_m.ConnectionString == null || _m.DataDir == null) { Status("Bunun icin hem veritabanina baglanmak hem oyun klasoru gerekli.", true); return; }
            int n = 0;
            foreach (var s in _m.Skills)
                foreach (var f in SkillModel.Fields)
                    if (s.Has(f) && s.Mismatch(f) && !s.Pending.ContainsKey(f.Key)) n++;
            if (n == 0) { Status("Sunucu ve oyun dosyasi ayni, uyusmazlik yok."); return; }
            if (MessageBox.Show(this, n + " degerde sunucu ile oyun dosyasi farkli. Sunucudaki degerler oyun dosyasina yazilsin mi?\n(Turuncu yazili hucreler. KAYDET'e basinca yazilir.)", "Uyusmazlik", MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            foreach (var s in _m.Skills)
                foreach (var f in SkillModel.Fields)
                    if (s.Has(f) && s.Mismatch(f) && !s.Pending.ContainsKey(f.Key)) s.Pending[f.Key] = s.Db[f.Key];
            RefreshValues();
            Status(n + " deger esitlenmek uzere isaretlendi. KAYDET'e basin.");
        }

        // ================= kayit / geri alma =================
        void Save()
        {
            var ch = _m.Changed.ToList();
            if (ch.Count == 0) { Status("Kaydedilecek degisiklik yok."); return; }
            foreach (var s in ch)
                foreach (var kv in s.Pending)
                {
                    var err = _m.Check(SkillModel.Get(kv.Key), kv.Value);
                    if (err != null) { Status(s.Name + ": " + err, true); return; }
                }
            string where = (_m.ConnectionString != null ? "sunucu veritabanina" : "") + (_m.ConnectionString != null && _m.DataDir != null ? " ve " : "") + (_m.DataDir != null ? "oyun dosyalarina" : "");
            if (MessageBox.Show(this, ch.Count + " skilldeki degisiklik " + where + " yazilacak.\nIlk kayitta orijinaller otomatik yedeklenir ('orijinale dondur' ile geri alinir).\nDevam?", "Kaydet", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            try
            {
                Cursor = Cursors.WaitCursor;
                var res = _m.Save();
                RefreshValues();
                Status(res + "  Gecerli olmasi icin: sunucuyu yeniden baslatin ve oyunu kapatip acin.");
                MessageBox.Show(this, res + "\n\nGecerli olmasi icin:\n1) Sunucuyu yeniden baslatin (Ebenezer ve AIServer skilleri acilista okur).\n2) Oyunu kapatip yeniden acin (oyun dosyalari acilista okunur).", "Kaydedildi", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex) { Status("Kaydedilemedi: " + ex.Message + (ex is IOException || ex is UnauthorizedAccessException ? " (Oyun acik mi? Oyunu kapatip tekrar deneyin.)" : ""), true); }
            finally { Cursor = Cursors.Default; }
        }

        void Restore(bool selectedOnly)
        {
            List<Skill> list = null;
            if (selectedOnly)
            {
                list = grid.SelectedRows.Cast<DataGridViewRow>().Select(r => RowSkill(r.Index)).Where(x => x != null).ToList();
                if (list.Count == 0 && _sel != null) list.Add(_sel);
                if (list.Count == 0) { Status("Once bir skill secin.", true); return; }
                if (chkCopies.Checked) list = _m.Skills.Where(x => list.Any(y => y.Family == x.Family)).ToList();
            }
            string what = list == null ? "TUM skiller" : list.Count + " skill (" + string.Join(", ", list.Select(x => x.Name).Distinct().Take(5)) + (list.Count > 5 ? "..." : "") + ")";
            if (MessageBox.Show(this, what + " ilk kayittan onceki orijinal haline dondurulecek ve HEMEN yazilacak.\nDevam?", "Orijinale dondur", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
            try
            {
                Cursor = Cursors.WaitCursor;
                var res = _m.RestoreOriginal(list == null ? null : list.Select(x => x.Id).ToList());
                int sel = _sel != null ? _sel.Id : 0;
                _m.Load();
                BuildTable();
                Skill s; if (_m.ById.TryGetValue(sel, out s)) SelectSkill(s);
                Status("Orijinale donduruldu: " + res + ". Sunucuyu yeniden baslatin, oyunu yeniden acin.");
            }
            catch (Exception ex) { Status("Geri alinamadi: " + ex.Message, true); }
            finally { Cursor = Cursors.Default; }
        }

        // ================= grafik =================
        readonly List<KeyValuePair<Rectangle, Skill>> _bars = new List<KeyValuePair<Rectangle, Skill>>();

        double ChartValue(Skill s)
        {
            var fo = cbChart.SelectedItem as FieldOpt;
            if (fo == null) return double.NaN;
            if (fo.F == null) return Dps(s);
            if (!s.Available(fo.F)) return double.NaN;
            return fo.F.Show(s.Value(fo.F) ?? 0);
        }

        void DrawChart(object sender, PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(GridBg);
            _bars.Clear();
            var items = _shown.Select(s => new { S = s, V = ChartValue(s) }).Where(x => !double.IsNaN(x.V)).Take(80).ToList();
            if (items.Count == 0) { g.DrawString("Grafikte gosterilecek deger yok (bu alani kullanan skill listede yok).", Font, Brushes.Gray, 10, 10); return; }
            double max = Math.Max(1e-9, items.Max(x => Math.Abs(x.V)));
            int h = chart.ClientSize.Height - 46, left = 8;
            int bw = Math.Max(6, Math.Min(46, (chart.ClientSize.Width - 16) / items.Count - 4));
            using (var small = new Font(Font.FontFamily, 7f))
            using (var bar = new SolidBrush(Gold))
            using (var barSel = new SolidBrush(Color.LightSkyBlue))
            using (var barPen = new SolidBrush(Color.Khaki))
            {
                for (int i = 0; i < items.Count; i++)
                {
                    var it = items[i];
                    int bh = (int)Math.Round(Math.Abs(it.V) / max * (h - 14));
                    var r = new Rectangle(left + i * (bw + 4), 14 + h - 14 - bh, bw, Math.Max(1, bh));
                    g.FillRectangle(it.S == _sel ? barSel : it.S.Pending.Count > 0 ? barPen : bar, r);
                    string v = Math.Abs(it.V) >= 100 ? it.V.ToString("0") : it.V.ToString("0.#");
                    if (bw >= 18) g.DrawString(v, small, Brushes.White, r.Left, r.Top - 12);
                    var st = g.Save();
                    g.TranslateTransform(r.Left + 2, h + 2);
                    g.RotateTransform(20);
                    string nm = it.S.Name.Length > 12 ? it.S.Name.Substring(0, 12) : it.S.Name;
                    if (bw >= 16) g.DrawString(nm, small, Brushes.Silver, 0, 0);
                    g.Restore(st);
                    _bars.Add(new KeyValuePair<Rectangle, Skill>(new Rectangle(r.Left, 0, bw + 4, chart.ClientSize.Height), it.S));
                }
            }
        }

        Skill ChartSkill(Point p) { foreach (var b in _bars) if (b.Key.Contains(p)) return b.Value; return null; }
        string ChartHit(Point p)
        {
            var s = ChartSkill(p);
            if (s == null) return "";
            double v = ChartValue(s);
            return s.Name + " (" + s.Id + "): " + (Math.Abs(v) >= 100 ? v.ToString("0") : v.ToString("0.##")) + "  - tiklayinca secilir";
        }

        class DoubleBufferedPanel : Panel { public DoubleBufferedPanel() { DoubleBuffered = true; ResizeRedraw = true; } }

        // ================= yardimcilar =================
        void Status(string text, bool warn = false) { lblStatus.Text = text; lblStatus.ForeColor = warn ? Color.Orange : Color.YellowGreen; }

        static Label Lbl(string t) { return new Label { Text = t, AutoSize = true, Margin = new Padding(6, 6, 3, 0) }; }

        static ComboBox Combo(int w, params string[] items)
        {
            var c = new ComboBox { Width = w, DropDownStyle = ComboBoxStyle.DropDownList };
            c.Items.AddRange(items);
            c.SelectedIndex = 0;
            return c;
        }

        // myko: meslege ozel kombo suresi (skillde 0 yazanlar icin) ve duz vurus (R) -> skill suresi
        void KomboOzelPenceresi()
        {
            using (var d = new Form { Text = "Meslek / R kombo sureleri", Width = 470, Height = 330, FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterParent, MaximizeBox = false, MinimizeBox = false })
            {
                var lbl = new Label { Left = 12, Top = 10, Width = 430, Height = 60, Text = "Saniye. 0 = kapali. Meslek suresi, kombo suresi 0 olan o meslegin skillerine gecer (skilden skile en az bu kadar). Duz vurus (R): R vurusundan (ya da R ile otomatik ok atisindan) sonra skill icin beklenecek sure." };
                d.Controls.Add(lbl);
                var kutular = new NumericUpDown[6];
                for (int i = 1; i <= 5; i++)
                {
                    d.Controls.Add(new Label { Left = 12, Top = 78 + (i - 1) * 34, Width = 250, Text = SkillModel.KomboOzelAdlari[i] });
                    kutular[i] = new NumericUpDown { Left = 270, Top = 75 + (i - 1) * 34, Width = 90, Minimum = 0, Maximum = 10, DecimalPlaces = 2, Increment = 0.05m, Value = Math.Min(10m, _m.KomboOzelMs[i] / 1000m) };
                    d.Controls.Add(kutular[i]);
                }
                var bOk = new Button { Text = "Kaydet", Left = 270, Top = 250, Width = 90, DialogResult = DialogResult.OK };
                var bNo = new Button { Text = "Vazgec", Left = 365, Top = 250, Width = 80, DialogResult = DialogResult.Cancel };
                d.Controls.Add(bOk); d.Controls.Add(bNo);
                d.AcceptButton = bOk; d.CancelButton = bNo;
                if (d.ShowDialog(this) != DialogResult.OK) return;
                var ms = new int[6];
                for (int i = 1; i <= 5; i++) ms[i] = (int)Math.Round(kutular[i].Value * 1000m);
                try { MessageBox.Show(this, _m.SaveKomboOzel(ms), "Kombo sureleri"); }
                catch (Exception ex) { MessageBox.Show(this, ex.Message, "Hata", MessageBoxButtons.OK, MessageBoxIcon.Error); }
            }
        }

        // myko: kullanicinin 5 Aralik Rogue listesi (tum rogue kopyalari, iki irk). KAYDET ile yazilir.
        void RogueHazirAyar()
        {
            if (_m.Skills.Count == 0) { Status("Once BAGLAN / YUKLE.", true); return; }
            int n = 0;
            Action<Skill, string, long> set = (t, key, v) =>
            {
                var f = SkillModel.Get(key);
                if (!t.Available(f)) return;
                if (t.Saved(f) == v && !t.Mismatch(f)) t.Pending.Remove(f.Key); else t.Pending[f.Key] = v;
                n++;
            };
            foreach (var t in _m.Skills.Where(x => x.BaseClass == 2))
            {
                int k = t.Id % 1000;
                bool ok = t.Type1 == 2 || t.Type2 == 2;
                if (ok)
                {
                    set(t, "cast", k == 515 || k == 555 ? 6 : 9);   // ok 0.9 sn'de cikar (Multiple Shot / Arrow Shower 0.6)
                    set(t, "animsure", 1100);                       // tum animasyon 1.1 sn
                    set(t, "bekleme", 0);                           // animasyon bitince bekleme yok
                    continue;
                }
                if (k == 30) set(t, "cast", 10);                                  // Strength of Wolf 1.0
                else if (k == 610 || k == 650) set(t, "cast", 10);                // Blood Drain / Vampiric Touch 1.0
                else if (k == 645) set(t, "cast", 11);                            // Stealth 1.1
                else if (k == 700) set(t, "cast", 13);                            // Hide 1.5 - 0.2
                else if (k == 715 || k == 735) set(t, "cast", 10);                // Cat's / Lupine Eyes 1.0
                else if (k == 736 || k == 748) set(t, "cast", 13);                // Cure Curse / Disease 1.5 - 0.2
                if (k >= 600 && k < 800) set(t, "bekleme", 0);                    // Assassin: animasyon bitince bekleme yok
            }
            RefreshValues();
            Status("Rogue hazir ayari: " + n + " deger hazirlandi. Oyun kapaliyken KAYDET'e basin, sonra sunucuyu yeniden baslatin.", false);
        }

        // myko: meslege ozel gorunmez bekleme ve animasyon hizi (skillde 0 yazanlar icin)
        void MeslekBeklemeAnimPenceresi()
        {
            string[] adlar = { "", "Warrior", "Rogue", "Mage", "Priest" };
            using (var d = new Form { Text = "Meslek gorunmez bekleme / animasyon hizi", Width = 520, Height = 330, FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterParent, MaximizeBox = false, MinimizeBox = false })
            {
                d.Controls.Add(new Label { Left = 12, Top = 10, Width = 480, Height = 62, Text = "Skilde varsayilan (bekleme -1, hiz 0) yazan alanlar bu meslek ayarini kullanir. Gorunmez bekleme (sn): skill ciktiktan sonra o kadar sure hicbir skill cikmaz, -1 = eski davranis, 0 = hic bekleme yok. Animasyon hizi (%): 100 = normal, 150 = 1.5 kat hizli, 0 = eski davranis (hazirlama animasyonu hazirlama suresine yayilir)." });
                d.Controls.Add(new Label { Left = 150, Top = 78, Width = 150, Text = "Gorunmez bekleme (sn)" });
                d.Controls.Add(new Label { Left = 320, Top = 78, Width = 150, Text = "Animasyon hizi (%)" });
                var bek = new NumericUpDown[5]; var hiz = new NumericUpDown[5];
                for (int i = 1; i <= 4; i++)
                {
                    int y = 102 + (i - 1) * 34;
                    d.Controls.Add(new Label { Left = 12, Top = y + 3, Width = 130, Text = adlar[i] });
                    bek[i] = new NumericUpDown { Left = 150, Top = y, Width = 90, Minimum = -1, Maximum = 10, DecimalPlaces = 2, Increment = 0.05m, Value = _m.MeslekBeklemeMs[i] < 0 ? -1m : Math.Min(10m, _m.MeslekBeklemeMs[i] / 1000m) };
                    hiz[i] = new NumericUpDown { Left = 320, Top = y, Width = 90, Minimum = 0, Maximum = 500, Increment = 5, Value = Math.Min(500, _m.MeslekAnimHiz[i]) };
                    d.Controls.Add(bek[i]); d.Controls.Add(hiz[i]);
                }
                var bOk = new Button { Text = "Kaydet", Left = 320, Top = 250, Width = 90, DialogResult = DialogResult.OK };
                var bNo = new Button { Text = "Vazgec", Left = 415, Top = 250, Width = 80, DialogResult = DialogResult.Cancel };
                d.Controls.Add(bOk); d.Controls.Add(bNo);
                d.AcceptButton = bOk; d.CancelButton = bNo;
                if (d.ShowDialog(this) != DialogResult.OK) return;
                var ms = new int[5]; var yz = new int[5];
                for (int i = 1; i <= 4; i++)
                {
                    ms[i] = bek[i].Value < 0 ? -1 : (int)Math.Round(bek[i].Value * 1000m);
                    yz[i] = (int)hiz[i].Value;
                    if (yz[i] > 0 && yz[i] < 10) yz[i] = 10;
                }
                try { MessageBox.Show(this, _m.SaveMeslekBeklemeAnim(ms, yz), "Meslek ayarlari"); }
                catch (Exception ex) { MessageBox.Show(this, ex.Message, "Hata", MessageBoxButtons.OK, MessageBoxIcon.Error); }
            }
        }

        static Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        void LoadSettings()
        {
            try
            {
                foreach (var file in new[] { Path.Combine(EditorSettingsDir, "ayarlar.txt"), Path.Combine(SettingsDir, "ayarlar.txt") })
                {
                    if (!File.Exists(file)) continue;
                    foreach (var line in File.ReadAllLines(file))
                    {
                        int i = line.IndexOf('='); if (i < 0) continue;
                        string k = line.Substring(0, i), v = line.Substring(i + 1);
                        if (k == "server" && v.Length > 0) tbServer.Text = v;
                        else if ((k == "client" || k == "game") && v.Length > 0) tbGame.Text = v;
                        else if (k == "sqllogin") chkSql.Checked = v == "1";
                    }
                }
            }
            catch { }
        }

        void SaveSettings()
        {
            try
            {
                Directory.CreateDirectory(SettingsDir);
                File.WriteAllLines(Path.Combine(SettingsDir, "ayarlar.txt"), new[] { "server=" + tbServer.Text, "game=" + tbGame.Text, "sqllogin=" + (chkSql.Checked ? "1" : "0") });
            }
            catch { }
        }

        const string HelpText =
@"MYKO SKILL VE TBL EDITORU

0) YAKIN DOVUS KOMBOSU (yeni)
   - Genel skill arasi bekleme yok. Sadece yakin dovus skillerinde (alan skilleri haric) su kural var:
   - Skill animasyonu bitince yeni skill kullanilir.
   - R / W / S ya da yere sol tik animasyonu keser: kombo. Kombodan sonra skill, bir onceki yakin dovus skilinden
     'Kombo suresi' (normal 0.8 sn) gecmeden basilirsa animasyon 0.2 sn sonra kesilir, 'Skill failed' yazar ve sure bastan sayilir.
   - Skille ozel kombo suresi: skill secin, sagda 'Yakin dovus' > 'Kombo suresi' (0 = 0.8 sn), sonra KAYDET.
   - Sunucu yeniden baslayinca (ya da oyunda +ayar_yenile) gecerli olur.

0b) GORUNMEZ BEKLEME VE ANIMASYON HIZI (yeni)
   - 'Gorunmez bekleme' (sn): skill ciktiktan sonra hicbir skill bu sure dolmadan cikmaz (Skill failed yazmaz).
   - 'Animasyon hizi' (%): karakter animasyonunun hizi, hazirlama suresinden ayri. Hazirlama suresi skillin
     karakterden ne zaman cikacagini belirler, animasyon hizi sadece hareketin hizini.
   - Varsayilan (bekleme -1 sn, hiz 0) = meslek ayari (alttaki 'Meslek bekleme / animasyon hizi' dugmesi), o da yoksa eski davranis.
   - Gorunmez bekleme 0 = HIC bekleme yok: animasyon bitince sonraki skill hemen cikar.
   - 'Animasyon suresi' (sn): skillin toplam animasyonu (hazirlama + birakma). Hazirlama suresi okun / skillin ne zaman
     ciktigini belirler, animasyon bu sureye tamamlanir (or. okcu: hazirlama 0.9, animasyon 1.1). 0 = kapali.
   - 'Rogue hazir ayari (5 Aralik)' dugmesi: rogue listesindeki hazirlama / animasyon / bekleme degerlerini hazirlar, KAYDET ile yazilir.
   - Gorunum 'Animasyon ve kombo' ya da 'Hiz ve sureler'. Sunucu yeniden baslayinca (ya da +ayar_yenile) gecerli.

1) BAGLANMA
   - SQL sunucu: karakter editorunde yazdiginiz ad (orn. .\SQLEXPRESS). 'SQL kullanicisi' kutusu da karakter editorundeki gibi.
   - Oyun klasoru: oyunun kurulu oldugu klasor (orn. C:\KnightOnline\KOVeri). Icinde Data klasoru olmali.
   - BAGLAN / YUKLE'ye basin. Sadece biri olsa da calisir, ama ikisi birlikte en dogrusu.

2) SKILL BULMA
   - Ustteki Sinif / Irk / Asama / Agac secimleriyle daraltin. Ornek: Sinif = Mage, Agac = Ates -> tum ates skilleri.
   - 'Ara' kutusuna skill adini (Blaze, Supernova...) ya da numarasini yazin.
   - Gorunum: 'Hasar dengesi' hasar ve surelere, 'Hiz ve sureler' hazirlama / bekleme / isabet degerlerine,
     'Buff' bufflara bakar. 'Hepsi' tum alanlari gosterir.

3) DEGISTIRME
   - Tabloda hucreye cift tiklayin, yeni degeri yazin, Enter. Ya da sagdaki panelde degistirin.
   - Her alanin ne ise yaradigi sag panelde altinda yazar, tablo basligina gelince de gorunur.
   - Sari hucre = henuz kaydedilmedi. Turuncu yazi = sunucu ile oyun dosyasi farkli.
   - Bos (koyu) hucre = o skill bu ozelligi kullanmiyor.
   - Sureler saniye cinsindendir (1.5 = bir bucuk saniye).

4) HASAR DENGESI
   - Buyu hasari: mage / priest buyulerinin verdigi hasar. Eksi deger iyilestirmedir (priest heal).
   - Silah hasari % / Ok hasari %: warrior ve rogue skilleri normal vurusun yuzdesi kadar vurur (150 = 1.5 kati).
   - 'Hasar / saniye' sutunu kabaca hangi skillin daha guclu oldugunu gosterir.
   - Alttaki grafik listedeki skilleri yan yana karsilastirir. Grafikte ne gosterilecegini soldan secin.
   - Sutun basligina tiklayinca liste o degere gore siralanir, grafik de siralanir.

5) TOPLU DEGISTIRME
   - En alttaki TOPLU satiri: alani secin (orn. Buyu hasari), '% olarak ayarla' ve 120 yazin,
     'Listedekilere uygula' -> listedeki tum skillerin hasari %20 artar. 'Secili satirlara' sadece secilenlere uygular.

6) KOPYALAR
   - Her skillin 4 kopyasi vardir: Karus / Elmorad ve meslek / usta. 'Tum kopyalarina uygula' isaretliyken
     birini degistirmek hepsini degistirir. Bu sayede iki irkta da skill ayni kalir.

7) KAYDETME VE GERI ALMA
   - KAYDET hem sunucu veritabanina hem oyun dosyalarina (Data\Skill_Magic_*.tbl) yazar.
   - Ilk kayitta orijinaller yedeklenir: veritabaninda MAGIC_YEDEK_MYKO tablolari, oyunda Data\_yedek_myko klasoru.
   - 'Secili skilli orijinale dondur' sadece secileni, 'TUM skilleri orijinale dondur' hepsini ilk haline getirir.
   - 'Kaydedilmemisleri iptal' kaydetmediginiz degisiklikleri siler.
   - Kaydettikten sonra: sunucuyu yeniden baslatin ve oyunu kapatip acin. Oyun aciksa dosya yazilamayabilir.

8) GENEL HIZLAR
   - 'Genel hizlar' sekmesi gameserver.ini'deki saldiri hizi, ok hizi ve hazirlama suresi carpanlarini degistirir.
     Bunlar tum skilleri birden etkiler. Kaydettikten sonra oyunda GM ile +ayar_yenile yazmaniz yeterli.

9) GELISMIS
   - 'Gelismis: tum TBL dosyalari' sekmesi oyunun butun tablolarini (esyalar, haritalar...) satir satir acar.
     Bilmediginiz alanlari degistirmeyin; yine de ilk kayitta yedek alinir.";
    }
}
