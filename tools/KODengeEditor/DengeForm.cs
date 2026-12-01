using System;
using System.Collections.Generic;
using System.Data.SqlClient;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace KODengeEditor
{
    // Myko denge editoru: oyunun hasar formulleri, isabet tablosu, kule, "kim kime vurur" kurallari ve
    // oyun ici zamanlamalari. Veritabani: MYKO_DENGE (ayar listesini ve varsayilanlari sunucu yazar:
    // src/shared/MykoDengeTanim.h). Sunucu kaydedilen degerleri birkac saniye icinde kendisi okur.
    public class DengeForm : Form
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);
        static readonly Color PendingBg = Color.FromArgb(92, 78, 30);
        static readonly Color ChangedBg = Color.FromArgb(40, 62, 74);
        static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

        const string TumKategoriler = "(Tum ayarlar)";
        const string SadeceDegisen = "(Sadece varsayilandan farkli olanlar)";

        class Ayar
        {
            public string Anahtar, Kategori, Ad, Aciklama;
            public double Deger, Varsayilan, EnAz, EnCok;
            public int Sira;
            public bool Istemci;
            public double? Bekleyen;
            public double Etkin { get { return Bekleyen ?? Deger; } }
            public bool Farkli { get { return Math.Abs(Etkin - Varsayilan) > 1e-9; } }
        }

        string _cs;
        List<Ayar> _ayarlar = new List<Ayar>();
        Dictionary<string, Ayar> _byKey = new Dictionary<string, Ayar>();
        TextBox tbServer, tbAra;
        CheckBox chkSql;
        Label lblStatus, lblAciklama, lblUyari;
        ListBox lbKat;
        DataGridView gAyar, gHesap, gGecmis;
        ComboBox cbMod;
        NumericUpDown nSaldiri, nAc, nSkill, nOran;
        bool _filling;

        static string SettingsFile { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KODengeEditor", "ayar.txt"); } }

        public DengeForm()
        {
            Text = "Myko Denge Editoru  (hasar / isabet / kule / kim kime vurur / zamanlama)";
            Width = 1320; Height = 840;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = DarkBg; ForeColor = Color.Gainsboro;
            Font = new Font("Segoe UI", 9.5f);
            Build();
            try { if (File.Exists(SettingsFile)) { var l = File.ReadAllLines(SettingsFile); if (l.Length > 0) tbServer.Text = l[0]; if (l.Length > 1) chkSql.Checked = l[1] == "1"; } } catch { }
            FormClosing += (s, e) =>
            {
                if (_ayarlar.Any(a => a.Bekleyen.HasValue) && MessageBox.Show(this, "Kaydedilmemis degisiklikler var. Kaydetmeden cikilsin mi?", "Cikis", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) { e.Cancel = true; return; }
                try { Directory.CreateDirectory(Path.GetDirectoryName(SettingsFile)); File.WriteAllLines(SettingsFile, new[] { tbServer.Text, chkSql.Checked ? "1" : "0" }); } catch { }
            };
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
            lblStatus = new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Color.Silver, Padding = new Padding(4, 4, 0, 0), Text = "SQL sunucu adini (diger editorlerdeki ile ayni) yazip BAGLAN'a basin." };
            top.Controls.Add(lblStatus); top.Controls.Add(r1);

            var tabs = new TabControl { Dock = DockStyle.Fill };
            var t1 = Page("  1) Ayarlar  "); BuildAyarTab(t1); tabs.TabPages.Add(t1);
            var t2 = Page("  2) Hasar hesap makinesi  "); BuildHesapTab(t2); tabs.TabPages.Add(t2);
            var t3 = Page("  3) Degisiklik gecmisi  "); BuildGecmisTab(t3); tabs.TabPages.Add(t3);
            var t4 = Page("  Nasil calisir?  ");
            t4.Controls.Add(new TextBox { Dock = DockStyle.Fill, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = GridBg, ForeColor = Color.Gainsboro, Font = new Font("Segoe UI", 10.5f), BorderStyle = BorderStyle.None, Text = HelpText });
            tabs.TabPages.Add(t4);
            tabs.SelectedIndexChanged += (s, e) => { if (tabs.SelectedTab == t2) Hesapla(); if (tabs.SelectedTab == t3) LoadGecmis(); };
            Controls.Add(tabs);
            Controls.Add(top);
        }

        void BuildAyarTab(TabPage p)
        {
            var left = new Panel { Dock = DockStyle.Left, Width = 300, Padding = new Padding(6) };
            left.Controls.Add(lbKat = new ListBox { Dock = DockStyle.Fill, BackColor = GridBg, ForeColor = Color.Gainsboro, BorderStyle = BorderStyle.None, IntegralHeight = false, ItemHeight = 22, DrawMode = DrawMode.OwnerDrawFixed });
            var araPanel = new Panel { Dock = DockStyle.Top, Height = 58 };
            araPanel.Controls.Add(tbAra = new TextBox { Dock = DockStyle.Top });
            araPanel.Controls.Add(new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Color.Silver, Text = "Ara (ad / aciklama):" });
            left.Controls.Add(araPanel);
            left.Controls.Add(new Label { Dock = DockStyle.Top, Height = 26, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Text = "BOLUMLER" });
            lbKat.DrawItem += DrawKat;
            lbKat.SelectedIndexChanged += (s, e) => FillGrid();
            tbAra.TextChanged += (s, e) => FillGrid();

            var right = new Panel { Dock = DockStyle.Fill, Padding = new Padding(6) };
            gAyar = Grid();
            gAyar.Columns.Add(Col("Ayar", 330, true));
            gAyar.Columns.Add(Col("Deger  (yazin)", 120, false));
            gAyar.Columns.Add(Col("Varsayilan", 95, true));
            gAyar.Columns.Add(Col("En az - en cok", 130, true));
            gAyar.Columns.Add(Col("Durum", 210, true));
            gAyar.Columns.Add(Col("Bolum", 190, true));
            gAyar.CellEndEdit += (s, e) => Edited(e.RowIndex);
            gAyar.SelectionChanged += (s, e) => ShowDesc();

            lblAciklama = new Label { Dock = DockStyle.Bottom, Height = 86, BackColor = PanelBg, ForeColor = Color.Gainsboro, Padding = new Padding(8), Font = new Font("Segoe UI", 10f), Text = "Bir ayara tiklayin; ne ise yaradigi burada yazar." };
            lblUyari = new Label { Dock = DockStyle.Top, Height = 0, ForeColor = Color.FromArgb(255, 140, 110), Padding = new Padding(4, 4, 0, 0) };

            var act = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 46, BackColor = PanelBg, Padding = new Padding(6) };
            var bSave = Btn("KAYDET", 120); bSave.BackColor = Color.FromArgb(60, 90, 50); bSave.Click += (s, e) => Save(); act.Controls.Add(bSave);
            var bUndo = Btn("Kaydedilmemisleri geri al", 200); bUndo.Click += (s, e) => { foreach (var a in _ayarlar) a.Bekleyen = null; FillGrid(); Status("Kaydedilmemis degisiklikler geri alindi.", false); }; act.Controls.Add(bUndo);
            var bSel = Btn("Secilileri varsayilana dondur", 220); bSel.Click += (s, e) => Varsayilan(SelectedAyarlar(), "secili ayarlar"); act.Controls.Add(bSel);
            var bKat = Btn("Bu bolumu varsayilana dondur", 220); bKat.Click += (s, e) => Varsayilan(Gorunen(), "bu bolum"); act.Controls.Add(bKat);
            var bAll = Btn("HEPSINI varsayilana dondur", 210); bAll.BackColor = Color.FromArgb(110, 50, 40); bAll.Click += (s, e) => Varsayilan(_ayarlar, "TUM ayarlar"); act.Controls.Add(bAll);
            var bExp = Btn("Dosyaya yedekle", 130); bExp.Click += (s, e) => Export(); act.Controls.Add(bExp);
            var bImp = Btn("Dosyadan yukle", 130); bImp.Click += (s, e) => Import(); act.Controls.Add(bImp);

            right.Controls.Add(gAyar);
            right.Controls.Add(lblUyari);
            right.Controls.Add(lblAciklama);
            right.Controls.Add(act);
            p.Controls.Add(right);
            p.Controls.Add(left);
        }

        void BuildHesapTab(TabPage p)
        {
            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 84, BackColor = PanelBg, Padding = new Padding(6), WrapContents = true };
            top.Controls.Add(Lbl("Kim kime:"));
            cbMod = new ComboBox { Width = 190, DropDownStyle = ComboBoxStyle.DropDownList };
            cbMod.Items.AddRange(new object[] { "Oyuncu > Canavar", "Oyuncu > Oyuncu (PvP)", "Canavar > Oyuncu" });
            cbMod.SelectedIndex = 0;
            top.Controls.Add(cbMod);
            top.Controls.Add(Lbl("Saldiri (oyuncu toplam saldiri / mob hasari):"));
            top.Controls.Add(nSaldiri = new NumericUpDown { Width = 80, Minimum = 0, Maximum = 30000, Value = 400 });
            top.Controls.Add(Lbl("Hedef AC (savunma):"));
            top.Controls.Add(nAc = new NumericUpDown { Width = 80, Minimum = 0, Maximum = 30000, Value = 150 });
            top.Controls.Add(Lbl("Skill hasari %:"));
            top.Controls.Add(nSkill = new NumericUpDown { Width = 70, Minimum = 0, Maximum = 5000, Value = 150 });
            top.Controls.Add(Lbl("Isabet / kacinma orani:"));
            top.Controls.Add(nOran = new NumericUpDown { Width = 70, Minimum = 0, Maximum = 100, DecimalPlaces = 2, Increment = 0.05m, Value = 1.0m });
            var bCalc = Btn("HESAPLA", 100); bCalc.Click += (s, e) => Hesapla(); top.Controls.Add(bCalc);
            foreach (Control c in new Control[] { cbMod, nSaldiri, nAc, nSkill, nOran })
            {
                if (c is ComboBox) ((ComboBox)c).SelectedIndexChanged += (s, e) => Hesapla();
                else ((NumericUpDown)c).ValueChanged += (s, e) => Hesapla();
            }

            gHesap = Grid();
            gHesap.Columns.Add(Col("Vurus", 220, true));
            gHesap.Columns.Add(Col("En az", 90, true));
            gHesap.Columns.Add(Col("Ortalama", 90, true));
            gHesap.Columns.Add(Col("En cok", 90, true));
            gHesap.Columns.Add(Col("Not", 600, true));
            var info = new Label { Dock = DockStyle.Bottom, Height = 64, BackColor = PanelBg, Padding = new Padding(8), ForeColor = Color.Silver,
                Text = "Kaydedilmemis degisiklikler de hesaba katilir: once deneyin, begenince KAYDET. Silah elementi (ates / buz ...) ve silah direnci (kilic direnci ...) " +
                       "hesaba katilmaz. Isabet satiri, secilen orana gore buyuk basari / basari / normal / iska ihtimalidir." };
            p.Controls.Add(gHesap);
            p.Controls.Add(info);
            p.Controls.Add(top);
        }

        void BuildGecmisTab(TabPage p)
        {
            gGecmis = Grid();
            gGecmis.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
            gGecmis.Columns.Add(Col("No", 60, true));
            gGecmis.Columns.Add(Col("Zaman", 150, true));
            gGecmis.Columns.Add(Col("Ayar", 360, true));
            gGecmis.Columns.Add(Col("Eski", 90, true));
            gGecmis.Columns.Add(Col("Yeni", 90, true));
            gGecmis.Columns.Add(Col("Not", 300, true));
            var act = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 46, BackColor = PanelBg, Padding = new Padding(6) };
            var bGeri = Btn("Secili degisikligi geri al (eski degere don)", 320); bGeri.Click += (s, e) => GecmisGeriAl(); act.Controls.Add(bGeri);
            var bYen = Btn("Yenile", 100); bYen.Click += (s, e) => LoadGecmis(); act.Controls.Add(bYen);
            act.Controls.Add(new Label { AutoSize = true, ForeColor = Color.Silver, Margin = new Padding(8, 8, 0, 0), Text = "Bir sey bozulduysa: ne zaman neyi degistirdiginiz burada. Satiri secip geri alin, sonra KAYDET." });
            p.Controls.Add(gGecmis);
            p.Controls.Add(act);
        }

        // ================= veritabani =================
        void Connect()
        {
            var b = new SqlConnectionStringBuilder { DataSource = tbServer.Text.Trim(), InitialCatalog = "KN_online", ConnectTimeout = 8 };
            if (chkSql.Checked) { b.UserID = "knight"; b.Password = "knight"; } else b.IntegratedSecurity = true;
            try
            {
                using (var c = new SqlConnection(b.ConnectionString))
                {
                    c.Open();
                    using (var cmd = new SqlCommand("SELECT CASE WHEN OBJECT_ID('dbo.MYKO_DENGE', 'U') IS NULL THEN 0 ELSE 1 END", c))
                    {
                        if (Convert.ToInt32(cmd.ExecuteScalar()) == 0)
                        {
                            _cs = null;
                            Status("Baglandi ama MYKO_DENGE tablosu yok. Yeni myko-sunucu.zip'teki Ebenezer'i bir kez acin; tablo ve tum ayarlar kendiliginden olusur. Sonra tekrar BAGLAN.", true);
                            return;
                        }
                    }
                    Exec(c, @"IF OBJECT_ID('dbo.MYKO_DENGE_GECMIS', 'U') IS NULL
CREATE TABLE dbo.MYKO_DENGE_GECMIS (
    nNo int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    dtZaman datetime NOT NULL DEFAULT GETDATE(),
    strAnahtar varchar(50) NOT NULL,
    fEski float NOT NULL,
    fYeni float NOT NULL,
    strNot varchar(100) NOT NULL DEFAULT ''
)");
                }
                _cs = b.ConnectionString;
                LoadAyarlar();
                Status("Baglandi: " + _ayarlar.Count + " ayar, " + _ayarlar.Count(a => a.Farkli) + " tanesi varsayilandan farkli. Kaydettiginiz degerler sunucuya 10 sn icinde, yeniden baslatmadan gecer.", false);
            }
            catch (Exception ex) { _cs = null; Status("Baglanilamadi: " + ex.Message, true); }
        }

        static void Exec(SqlConnection c, string sql)
        {
            using (var cmd = new SqlCommand(sql, c)) cmd.ExecuteNonQuery();
        }

        void LoadAyarlar()
        {
            var list = new List<Ayar>();
            using (var c = new SqlConnection(_cs))
            {
                c.Open();
                using (var cmd = new SqlCommand("SELECT strAnahtar, fDeger, fVarsayilan, fEnAz, fEnCok, nSira, bIstemci, strKategori, strAd, strAciklama FROM dbo.MYKO_DENGE ORDER BY nSira", c))
                using (var r = cmd.ExecuteReader())
                {
                    while (r.Read())
                    {
                        list.Add(new Ayar
                        {
                            Anahtar = r.GetString(0).Trim(), Deger = r.GetDouble(1), Varsayilan = r.GetDouble(2), EnAz = r.GetDouble(3), EnCok = r.GetDouble(4),
                            Sira = r.GetInt32(5), Istemci = Convert.ToInt32(r.GetValue(6)) != 0, Kategori = r.GetString(7).Trim(), Ad = r.GetString(8).Trim(), Aciklama = r.GetString(9).Trim()
                        });
                    }
                }
            }
            _ayarlar = list;
            _byKey = list.ToDictionary(a => a.Anahtar, a => a, StringComparer.Ordinal);
            string sec = lbKat.SelectedItem as string;
            lbKat.Items.Clear();
            lbKat.Items.Add(TumKategoriler);
            lbKat.Items.Add(SadeceDegisen);
            foreach (var k in list.Select(a => a.Kategori).Distinct().OrderBy(k => k, StringComparer.Ordinal)) lbKat.Items.Add(k);
            int i = sec != null ? lbKat.Items.IndexOf(sec) : -1;
            lbKat.SelectedIndex = i >= 0 ? i : (lbKat.Items.Count > 2 ? 2 : 0);
            FillGrid();
        }

        void Save()
        {
            if (_cs == null) { Status("Once BAGLAN.", true); return; }
            var pending = _ayarlar.Where(a => a.Bekleyen.HasValue && Math.Abs(a.Bekleyen.Value - a.Deger) > 1e-9).ToList();
            if (pending.Count == 0) { foreach (var a in _ayarlar) a.Bekleyen = null; FillGrid(); Status("Kaydedilecek degisiklik yok.", false); return; }
            try
            {
                using (var c = new SqlConnection(_cs))
                {
                    c.Open();
                    using (var tr = c.BeginTransaction())
                    {
                        foreach (var a in pending)
                        {
                            using (var cmd = new SqlCommand("UPDATE dbo.MYKO_DENGE SET fDeger = @v WHERE strAnahtar = @k", c, tr))
                            {
                                cmd.Parameters.AddWithValue("@v", a.Bekleyen.Value);
                                cmd.Parameters.AddWithValue("@k", a.Anahtar);
                                cmd.ExecuteNonQuery();
                            }
                            using (var cmd = new SqlCommand("INSERT INTO dbo.MYKO_DENGE_GECMIS (strAnahtar, fEski, fYeni, strNot) VALUES (@k, @e, @y, @n)", c, tr))
                            {
                                cmd.Parameters.AddWithValue("@k", a.Anahtar);
                                cmd.Parameters.AddWithValue("@e", a.Deger);
                                cmd.Parameters.AddWithValue("@y", a.Bekleyen.Value);
                                cmd.Parameters.AddWithValue("@n", Kisalt(a.Ad, 100));
                                cmd.ExecuteNonQuery();
                            }
                        }
                        tr.Commit();
                    }
                }
                foreach (var a in pending) a.Deger = a.Bekleyen.Value;
                foreach (var a in _ayarlar) a.Bekleyen = null;
                FillGrid();
                bool istemci = pending.Any(a => a.Istemci);
                Status(pending.Count + " ayar kaydedildi. Sunucu 10 sn icinde kendisi okur (yeniden baslatmak gerekmez)." +
                       (istemci ? " Zamanlama ayarlari oyundaki herkese otomatik gonderilir." : ""), false);
            }
            catch (Exception ex) { Status("Kaydedilemedi: " + ex.Message, true); }
        }

        void Varsayilan(IEnumerable<Ayar> list, string ne)
        {
            var l = list.ToList();
            if (l.Count == 0) { Status("Secili ayar yok.", true); return; }
            if (l.Count > 1 && MessageBox.Show(this, ne + " (" + l.Count + " ayar) varsayilana (orijinal oyun degerine) dondurulsun mu?\r\nKAYDET'e basana kadar hicbir sey yazilmaz.", "Varsayilana dondur", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            foreach (var a in l) a.Bekleyen = Math.Abs(a.Varsayilan - a.Deger) > 1e-9 ? (double?)a.Varsayilan : null;
            FillGrid();
            Status(l.Count + " ayar varsayilana alindi. Gecerli olmasi icin KAYDET.", false);
        }

        void Export()
        {
            if (_ayarlar.Count == 0) { Status("Once BAGLAN.", true); return; }
            using (var d = new SaveFileDialog { Filter = "Denge yedegi (*.txt)|*.txt", FileName = "myko_denge_" + DateTime.Now.ToString("yyyyMMdd_HHmm", Inv) + ".txt" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                var sb = new StringBuilder();
                sb.AppendLine("# Myko denge yedegi " + DateTime.Now.ToString("yyyy-MM-dd HH:mm", Inv) + "  (ANAHTAR=DEGER, # ile baslayan satir aciklamadir)");
                foreach (var a in _ayarlar) sb.AppendLine(a.Anahtar + "=" + Fmt(a.Etkin) + "    # " + a.Ad);
                File.WriteAllText(d.FileName, sb.ToString(), Encoding.UTF8);
                Status("Yedeklendi: " + d.FileName, false);
            }
        }

        void Import()
        {
            if (_ayarlar.Count == 0) { Status("Once BAGLAN.", true); return; }
            using (var d = new OpenFileDialog { Filter = "Denge yedegi (*.txt)|*.txt|Tum dosyalar|*.*" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                int n = 0, bad = 0;
                foreach (var raw in File.ReadAllLines(d.FileName))
                {
                    var line = raw;
                    int h = line.IndexOf('#'); if (h >= 0) line = line.Substring(0, h);
                    line = line.Trim();
                    int eq = line.IndexOf('=');
                    if (eq <= 0) continue;
                    Ayar a;
                    double v;
                    if (!_byKey.TryGetValue(line.Substring(0, eq).Trim(), out a) || !TryNum(line.Substring(eq + 1), out v)) { bad++; continue; }
                    v = Math.Max(a.EnAz, Math.Min(a.EnCok, v));
                    a.Bekleyen = Math.Abs(v - a.Deger) > 1e-9 ? (double?)v : null;
                    n++;
                }
                FillGrid();
                Status(n + " ayar dosyadan alindi" + (bad > 0 ? " (" + bad + " satir anlasilamadi)" : "") + ". Gecerli olmasi icin KAYDET.", bad > 0);
            }
        }

        void LoadGecmis()
        {
            if (_cs == null) return;
            gGecmis.Rows.Clear();
            try
            {
                using (var c = new SqlConnection(_cs))
                {
                    c.Open();
                    using (var cmd = new SqlCommand("SELECT TOP 500 nNo, dtZaman, strAnahtar, fEski, fYeni, strNot FROM dbo.MYKO_DENGE_GECMIS ORDER BY nNo DESC", c))
                    using (var r = cmd.ExecuteReader())
                    {
                        while (r.Read())
                        {
                            string k = r.GetString(2).Trim();
                            Ayar a;
                            string ad = _byKey.TryGetValue(k, out a) ? a.Ad + "  [" + a.Kategori + "]" : k;
                            int i = gGecmis.Rows.Add(r.GetInt32(0).ToString(Inv), r.GetDateTime(1).ToString("dd.MM.yyyy HH:mm", Inv), ad, Fmt(r.GetDouble(3)), Fmt(r.GetDouble(4)), r.GetString(5));
                            gGecmis.Rows[i].Tag = k;
                        }
                    }
                }
            }
            catch (Exception ex) { Status("Gecmis okunamadi: " + ex.Message, true); }
        }

        void GecmisGeriAl()
        {
            if (gGecmis.SelectedRows.Count == 0) { Status("Gecmisten bir satir secin.", true); return; }
            int n = 0;
            foreach (DataGridViewRow row in gGecmis.SelectedRows)
            {
                Ayar a;
                double v;
                if (!_byKey.TryGetValue(row.Tag as string ?? "", out a) || !TryNum(row.Cells[3].Value as string, out v)) continue;
                a.Bekleyen = Math.Abs(v - a.Deger) > 1e-9 ? (double?)v : null;
                n++;
            }
            FillGrid();
            Status(n + " ayar eski degerine alindi (1. sekmede sari). Gecerli olmasi icin 1. sekmede KAYDET.", false);
        }

        // ================= tablo =================
        IEnumerable<Ayar> Gorunen()
        {
            string k = lbKat.SelectedItem as string;
            string q = (tbAra.Text ?? "").Trim().ToLowerInvariant();
            foreach (var a in _ayarlar)
            {
                if (k == SadeceDegisen) { if (!a.Farkli) continue; }
                else if (k != null && k != TumKategoriler && a.Kategori != k) continue;
                if (q.Length > 0 && (a.Ad + " " + a.Aciklama + " " + a.Anahtar).ToLowerInvariant().IndexOf(q, StringComparison.Ordinal) < 0) continue;
                yield return a;
            }
        }

        IEnumerable<Ayar> SelectedAyarlar()
        {
            var set = new HashSet<int>();
            foreach (DataGridViewCell c in gAyar.SelectedCells) set.Add(c.RowIndex);
            foreach (int i in set.OrderBy(x => x)) { var a = gAyar.Rows[i].Tag as Ayar; if (a != null) yield return a; }
        }

        void FillGrid()
        {
            _filling = true;
            int first = gAyar.FirstDisplayedScrollingRowIndex;
            gAyar.Rows.Clear();
            foreach (var a in Gorunen())
            {
                int i = gAyar.Rows.Add(a.Ad, Fmt(a.Etkin), Fmt(a.Varsayilan), Fmt(a.EnAz) + "  -  " + Fmt(a.EnCok), "", a.Kategori);
                gAyar.Rows[i].Tag = a;
                PaintRow(gAyar.Rows[i]);
            }
            if (first >= 0 && first < gAyar.Rows.Count) gAyar.FirstDisplayedScrollingRowIndex = first;
            _filling = false;
            lbKat.Invalidate();
            Uyari();
            ShowDesc();
        }

        void PaintRow(DataGridViewRow row)
        {
            var a = (Ayar)row.Tag;
            string durum;
            Color bg = GridBg;
            if (a.Bekleyen.HasValue) { durum = "KAYDEDILMEDI (eski " + Fmt(a.Deger) + ")"; bg = PendingBg; }
            else if (a.Farkli) { durum = "degistirildi"; bg = ChangedBg; }
            else durum = "orijinal";
            if (a.Istemci) durum += "  | oyuna gider";
            row.Cells[4].Value = durum;
            row.Cells[1].Value = Fmt(a.Etkin);
            foreach (DataGridViewCell c in row.Cells) c.Style.BackColor = bg;
            row.Cells[1].Style.ForeColor = Gold;
        }

        void Edited(int rowIndex)
        {
            if (_filling || rowIndex < 0) return;
            var row = gAyar.Rows[rowIndex];
            var a = row.Tag as Ayar;
            if (a == null) return;
            double v;
            if (!TryNum(row.Cells[1].Value as string, out v)) { Status("Sayi yazin (ornek 1.5 ya da 1,5).", true); PaintRow(row); return; }
            if (v < a.EnAz || v > a.EnCok)
            {
                Status(a.Ad + ": " + Fmt(a.EnAz) + " ile " + Fmt(a.EnCok) + " arasinda olmali. Sinira cekildi.", true);
                v = Math.Max(a.EnAz, Math.Min(a.EnCok, v));
            }
            else Status(a.Ad + " = " + Fmt(v) + "  (KAYDET'e basinca gecerli olur)", false);
            a.Bekleyen = Math.Abs(v - a.Deger) > 1e-9 ? (double?)v : null;
            PaintRow(row);
            lbKat.Invalidate();
            Uyari();
        }

        void ShowDesc()
        {
            var a = gAyar.CurrentRow != null ? gAyar.CurrentRow.Tag as Ayar : null;
            if (a == null) { lblAciklama.Text = "Bir ayara tiklayin; ne ise yaradigi burada yazar."; return; }
            lblAciklama.Text = a.Ad + "   (" + a.Anahtar + ")\r\n" + (string.IsNullOrEmpty(a.Aciklama) ? "Ustteki satirlarin aciklamasina bakin." : a.Aciklama) +
                               "\r\nVarsayilan (orijinal): " + Fmt(a.Varsayilan) + "    Izin verilen: " + Fmt(a.EnAz) + " - " + Fmt(a.EnCok) +
                               (a.Istemci ? "    (bu deger oyun istemcisine de gider)" : "");
        }

        // Isabet tablosu: her kademede yuzdelerin toplami 100'u gecmemeli
        void Uyari()
        {
            var bad = new List<string>();
            for (int k = 1; k <= 9; k++)
            {
                double t = V("ISABET_" + k + "_BUYUK") + V("ISABET_" + k + "_BASARI") + V("ISABET_" + k + "_NORMAL");
                if (t > 100.0001) bad.Add("kademe " + k + " (" + Fmt(t) + ")");
            }
            for (int k = 1; k < 8; k++)
                if (V("ISABET_" + (k + 1) + "_ESIK") > V("ISABET_" + k + "_ESIK")) bad.Add("kademe " + (k + 1) + " esigi kademe " + k + "'den buyuk");
            lblUyari.Text = bad.Count == 0 ? "" : "Dikkat, isabet tablosu: " + string.Join(", ", bad) + ". Yuzde toplami 100'u gecerse fazla kisim sayilmaz; esikler buyukten kucuge sirali olmali.";
            lblUyari.Height = bad.Count == 0 ? 0 : 26;
        }

        double V(string key)
        {
            Ayar a;
            return _byKey.TryGetValue(key, out a) ? a.Etkin : 0;
        }

        void DrawKat(object sender, DrawItemEventArgs e)
        {
            if (e.Index < 0) return;
            string k = (string)lbKat.Items[e.Index];
            bool sel = (e.State & DrawItemState.Selected) != 0;
            e.Graphics.FillRectangle(new SolidBrush(sel ? Color.FromArgb(80, 70, 45) : GridBg), e.Bounds);
            IEnumerable<Ayar> l = k == TumKategoriler ? _ayarlar : k == SadeceDegisen ? _ayarlar.Where(a => a.Farkli) : _ayarlar.Where(a => a.Kategori == k);
            int fark = l.Count(a => a.Farkli), bek = l.Count(a => a.Bekleyen.HasValue);
            string t = k + (k == SadeceDegisen ? "  (" + fark + ")" : (fark > 0 ? "  [" + fark + " farkli]" : ""));
            TextRenderer.DrawText(e.Graphics, t, Font, new Rectangle(e.Bounds.X + 4, e.Bounds.Y + 3, e.Bounds.Width - 30, e.Bounds.Height), bek > 0 ? Gold : Color.Gainsboro, TextFormatFlags.Left | TextFormatFlags.EndEllipsis);
            if (bek > 0) TextRenderer.DrawText(e.Graphics, "*", Font, new Rectangle(e.Bounds.Right - 20, e.Bounds.Y + 3, 16, e.Bounds.Height), Gold, TextFormatFlags.Left);
        }

        // ================= hesap makinesi =================
        void Hesapla()
        {
            if (gHesap == null) return;
            gHesap.Rows.Clear();
            if (_ayarlar.Count == 0) { gHesap.Rows.Add("Once BAGLAN", "", "", "", "Hesap, veritabanindaki (ve kaydedilmemis) degerlerle yapilir."); return; }
            double hit = (double)nSaldiri.Value, ac = (double)nAc.Value, mod = (double)nSkill.Value / 100.0;
            int m = cbMod.SelectedIndex;

            if (m == 0 || m == 1)
            {
                string p = m == 0 ? "PVE_" : "PVP_";
                double B = Math.Min(30000, hit * V(p + "SALDIRI_KATSAYI") / Math.Max(1, ac + V(p + "AC_EK")));
                double bolen = m == 1 ? Math.Max(0.1, V("PVP_BOLEN")) : 1;
                Satir("Normal vurus (R)", B * V(p + "NORMAL_TABAN"), B * V(p + "NORMAL_TABAN") + B * V(p + "NORMAL_RASTGELE"), bolen, V(p + "NORMAL_CARPAN"), p,
                    "B = " + Fmt(Math.Round(B, 1)) + " (saldiri x " + Fmt(V(p + "SALDIRI_KATSAYI")) + " / (AC + " + Fmt(V(p + "AC_EK")) + "))");
                double H = B * mod;
                Satir("Yakin dovus skill (%" + nSkill.Value + ")", H, H + H * V(p + "SKILL_RASTGELE"), bolen, V(p + "SKILL_CARPAN"), p, "Warrior / rogue hancer / mage fire blade gibi");
                Satir("Ok skill (%" + nSkill.Value + ")", H * V(p + "OK_TABAN"), H * V(p + "OK_TABAN") + H * V(p + "OK_RASTGELE"), bolen, V(p + "OK_CARPAN"), p, "Okcu skilleri (delici ok haric)");
            }
            else
            {
                double B = Math.Min(30000, hit * V("NPC_SALDIRI_KATSAYI") / Math.Max(1, ac + V("NPC_AC_EK")));
                double max = V("NPC_MAX_KAT") * hit, c = V("NPC_HASAR_CARPAN") / 100.0;
                double mn = Math.Min(B * V("NPC_TABAN"), max), mx = Math.Min(B * V("NPC_TABAN") + B * V("NPC_RASTGELE"), max);
                gHesap.Rows.Add("Mob vurusu", N(mn * c), N((mn + mx) / 2 * c), N(mx * c), "B = " + Fmt(Math.Round(B, 1)) + ", tek vurus en fazla " + N(max * c));
                double kmn = Math.Min(mn * V("NPC_KRITIK_CARPAN"), max), kmx = Math.Min(mx * V("NPC_KRITIK_CARPAN"), max);
                gHesap.Rows.Add("Mob kritik (buyuk basari)", N(kmn * c), N((kmn + kmx) / 2 * c), N(kmx * c), "x" + Fmt(V("NPC_KRITIK_CARPAN")));
                double bc = c * V("NPC_BOSS_HASAR_CARPAN") / 100.0;
                gHesap.Rows.Add("Boss vurusu", N(mn * bc), N((mn + mx) / 2 * bc), N(mx * bc), "Boss ek carpani %" + Fmt(V("NPC_BOSS_HASAR_CARPAN")));
            }

            // isabet
            double oran = (double)nOran.Value * V("ISABET_ORAN_CARPAN") / 100.0;
            int kademe = 9;
            for (int k = 1; k <= 8; k++) if (oran >= V("ISABET_" + k + "_ESIK")) { kademe = k; break; }
            double b1 = V("ISABET_" + kademe + "_BUYUK"), b2 = V("ISABET_" + kademe + "_BASARI"), b3 = V("ISABET_" + kademe + "_NORMAL");
            double iska = Math.Max(0, 100 - b1 - b2 - b3);
            gHesap.Rows.Add("Isabet (kademe " + kademe + ")", "", "", "", "buyuk basari %" + Fmt(b1) + "   basari %" + Fmt(b2) + "   normal %" + Fmt(b3) + "   ISKA %" + Fmt(iska) +
                (m == 2 ? "   (mobda buyuk basari = kritik)" : "   (oyuncuda buyuk / basari / normal ayni hasar)"));
        }

        void Satir(string ad, double mn, double mx, double bolen, double carpanYuzde, string p, string not)
        {
            double c = carpanYuzde / 100.0 / bolen;
            double a = mn * c, b = mx * c;
            double enAz = V(p + "MIN_HASAR"), enCok = V(p + "MAX_HASAR");
            Func<double, double> sinir = x => { if (enAz > 0 && x < enAz) x = enAz; if (enCok > 0 && x > enCok) x = enCok; return x; };
            gHesap.Rows.Add(ad, N(sinir(a)), N(sinir((a + b) / 2)), N(sinir(b)), not + (bolen > 1 ? "   / " + Fmt(bolen) + " (PvP boleni)" : ""));
        }

        static string N(double x) { return Math.Round(Math.Max(0, x)).ToString("0", Inv); }

        // ================= yardimcilar =================
        static bool TryNum(string s, out double v)
        {
            v = 0;
            if (string.IsNullOrWhiteSpace(s)) return false;
            return double.TryParse(s.Trim().Replace(',', '.'), NumberStyles.Float, Inv, out v) && !double.IsNaN(v) && !double.IsInfinity(v);
        }

        static string Fmt(double v) { return v.ToString("0.####", Inv); }
        static string Kisalt(string s, int n) { return s == null ? "" : (s.Length <= n ? s : s.Substring(0, n)); }

        void Status(string t, bool err) { lblStatus.Text = t; lblStatus.ForeColor = err ? Color.FromArgb(255, 120, 100) : Color.FromArgb(150, 220, 140); }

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
                GridColor = Color.FromArgb(60, 55, 50), RowTemplate = { Height = 28 }, ColumnHeadersHeight = 32
            };
            g.DefaultCellStyle.BackColor = GridBg; g.DefaultCellStyle.ForeColor = Color.Gainsboro;
            g.DefaultCellStyle.SelectionBackColor = Color.FromArgb(80, 70, 45); g.DefaultCellStyle.SelectionForeColor = Color.White;
            g.ColumnHeadersDefaultCellStyle.BackColor = PanelBg; g.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            return g;
        }

        const string HelpText =
@"MYKO DENGE EDITORU - NASIL CALISIR?

Bu editor oyunun 'sayilarini' kod bilmeden degistirmek icindir: hasar formulleri, isabet tablosu,
Guard Tower, kim kime vurabilir kurallari ve oyun ici zamanlamalar. Hicbir ayar baska bir ayari
bozmaz; her satir tek bir seyi degistirir ve her satirin 'varsayilan' (orijinal oyun) degeri vardir.

1) Baglanma
   SQL sunucu adini yazin, BAGLAN. Tablo yoksa yeni Ebenezer'i bir kez acin; MYKO_DENGE tablosu ve
   tum ayarlar varsayilan degerleriyle kendiliginden olusur. Yeni bir surumde yeni ayar gelirse o da
   kendiliginden eklenir; sizin degistirdiginiz degerlere dokunulmaz.

2) Degistirme
   Soldan bolumu secin, 'Deger' sutununa yazin (1.5 ya da 1,5 olur). Sari satir = kaydedilmedi.
   Mavi satir = orijinalden farkli. KAYDET'e basin. Sunucu degerleri 10 saniye icinde KENDISI okur,
   yeniden baslatmak gerekmez. 'oyuna gider' yazan zamanlama ayarlari oyundaki herkese otomatik gider.

3) Geri alma
   - 'Secilileri / Bu bolumu / HEPSINI varsayilana dondur' -> orijinal oyun degerleri (sonra KAYDET).
   - 3. sekme 'Degisiklik gecmisi': her kayit buraya yazilir; bir satiri secip eski degerine donun.
   - 'Dosyaya yedekle' / 'Dosyadan yukle': ayarlarinizi .txt olarak saklayin, istediginiz zaman geri yukleyin.

4) Bolumler
   01 Isabet tablosu   : Saldiranin isabeti / hedefin kacinmasi = oran. Oran hangi esigin ustundeyse o
                         kademenin yuzdeleri kullanilir: buyuk basari, basari, normal. Toplam 100'den
                         azsa kalan ihtimal ISKA'dir. Oyuncu, mob, kule hepsi bu tabloyu kullanir.
   02 Oyuncu > Canavar : Oyuncunun moba vurdugu hasar. Carpanlar (%) en kolay ayardir: 'Ok skilleri
                         carpani' 120 = oklar moba %20 fazla vurur. 'Formul' satirlari ince ayardir.
   03 Oyuncu > Oyuncu  : PvP. 'Son hasar boleni' orijinal oyunda 3'tur (PvP bu yuzden dusuk).
   04 Canavar > Oyuncu : Mobun oyuncuya vurusu, kritik, boss carpani, mob buyuleri.
   05 Guard Tower      : Kule hasar alir mi (varsayilan HAYIR), kule hasari / sabit hasar, vurus araligi.
   06 Kim kime vurur   : Alan buyuleri sadece canavara (Moradon'daki satici / muhafiz / kule etkilenmez),
                         satici / muhafiz / kapi hasar alir mi, kendi ulkenin NPC'sine vurulur mu.
   07 Zamanlama (oyun) : Okcu R otomatik oku, skill animasyon kilidi, birakma animasyonu, ok ucus hizi,
                         Ignition hizi. Bunlar oyun istemcisinde calisir (yeni KnightOnLine.exe gerekir).
   08 Ticaret ve pazar : Oyuncular arasi ticaret (trade) ac / kapat, sag tik ile ticaret istegi, ticaret
                         mesafesi, Karus - El Morad ticareti, pazar (merchant) panosu ac / kapat, panonun
                         her yerden (Y tusu) acilmasi, panodan uzaktan ticaret ucreti.
   09 Level up         : Level up efekti ac / kapat, efekt numaralari (fx.tbl), sohbet mesaji.

5) Hesap makinesi (2. sekme)
   Saldiri, hedef AC ve skill % yazin: normal vurus / skill / ok icin en az - ortalama - en cok hasari
   ve isabet ihtimallerini gosterir. Kaydedilmemis degerler de hesaba katilir.

6) Diger editorler
   Skill basina hasar / sure / animasyon: Skill editoru (KOSkillEditor).
   Saldiri hizi, ok hizi, cast suresi (gameserver.ini): Skill editoru / karakter editoru 'Sunucu / Ayarlar'.
   Upgrade oranlari: Upgrade editoru. Harita / dogma yerleri: 3D harita editoru.
";
    }
}
