using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace KOEditor
{
    // "Sunucu / Ayarlar" sekmesi:
    //  - Saldiri hizi: gameserver.ini [MYKO] SALDIRI_HIZI* anahtarlari (Ebenezer okur, istemciye gonderir).
    //    Oyunda (GM) "+ayar_yenile" yazinca sunucu kapanmadan aninda gecerli olur.
    //  - Sunucuyu yeniden baslat: tum sunucu exe'lerini kapatip baslat.cmd ile sirayla acar
    //    (spawn ve drop degisiklikleri icin gerekli).
    public class ServerTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);

        static readonly string[] Keys = { "SALDIRI_HIZI", "SALDIRI_HIZI_WARRIOR", "SALDIRI_HIZI_ROGUE", "SALDIRI_HIZI_MAGE", "SALDIRI_HIZI_PRIEST" };
        static readonly string[] Labels = { "Genel (herkes):", "Warrior:", "Rogue:", "Mage:", "Priest:" };
        // Kapatma sirasi: once oyuncularin bagli oldugu taraf
        static readonly string[] ServerExes = { "ItemManager", "Ebenezer", "AIServer", "Aujard", "VersionManager" };

        readonly string _settingsFile;
        TextBox tbDir;
        readonly NumericUpDown[] nSpeed = new NumericUpDown[5];
        NumericUpDown nArrow, nCast;
        Label lblResult, lblInfo, lblIni;

        public ServerTab(string settingsDir) : base("  Sunucu / Ayarlar  ")
        {
            _settingsFile = Path.Combine(settingsDir, "sunucu_klasoru.txt");
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;
            AutoScroll = true;
            Build();
            LoadDir();
            UpdateResult();
            ReadIni();
        }

        void Build()
        {
            int y = 12;
            Controls.Add(Title("SUNUCU KLASORU (Ebenezer.exe ve gameserver.ini burada)", y)); y += 24;
            tbDir = new TextBox { Left = 14, Top = y, Width = 460 };
            Controls.Add(tbDir);
            var bBrowse = Btn("Gozat...", 80); bBrowse.Left = 480; bBrowse.Top = y - 1;
            bBrowse.Click += (s, e) => {
                using (var d = new FolderBrowserDialog { SelectedPath = tbDir.Text })
                    if (d.ShowDialog(this) == DialogResult.OK) { tbDir.Text = d.SelectedPath; SaveDir(); ReadIni(); }
            };
            Controls.Add(bBrowse);
            var bRead = Btn("Oku", 60); bRead.Left = 566; bRead.Top = y - 1;
            bRead.Click += (s, e) => { SaveDir(); ReadIni(); };
            Controls.Add(bRead);
            y += 28;
            lblIni = new Label { Left = 14, Top = y, Width = 700, Height = 20, ForeColor = Color.Silver };
            Controls.Add(lblIni); y += 34;

            Controls.Add(Title("SALDIRI HIZI (%)", y)); y += 24;
            Controls.Add(new Label { Left = 14, Top = y, Width = 720, Height = 36, ForeColor = Color.Silver,
                Text = "100 = normal, 150 = %50 daha hizli, 50 = yari hiz. Karakterin hizi = Genel x Sinif / 100 (en az 25, en fazla 400).\r\n" +
                       "Silahlarin kendi hiz farki aynen kalir, hepsi ayni oranda hizlanir. Animasyon da hizlanir." });
            y += 42;
            for (int i = 0; i < 5; i++)
            {
                Controls.Add(new Label { Text = Labels[i], Left = 14, Top = y + 3, Width = 120 });
                nSpeed[i] = new NumericUpDown { Left = 140, Top = y, Width = 80, Minimum = 25, Maximum = 400, Value = 100 };
                nSpeed[i].ValueChanged += (s, e) => UpdateResult();
                Controls.Add(nSpeed[i]);
                y += 28;
                if (i == 0) y += 8;
            }
            lblResult = new Label { Left = 240, Top = y - 5 * 28 - 8, Width = 420, Height = 150, ForeColor = Color.YellowGreen };
            Controls.Add(lblResult);
            y += 6;

            Controls.Add(Title("SKILL AYARLARI (%)", y)); y += 24;
            Controls.Add(new Label { Text = "Ok skilleri hizi:", Left = 14, Top = y + 3, Width = 160 });
            nArrow = new NumericUpDown { Left = 180, Top = y, Width = 80, Minimum = 25, Maximum = 400, Value = 180 };
            Controls.Add(nArrow);
            Controls.Add(new Label { Left = 270, Top = y + 3, Width = 480, ForeColor = Color.Silver,
                Text = "100 = normal, 200 = 2 kat hizli (cekme, bekleme, cooldown). OK_HIZI" });
            y += 30;
            Controls.Add(new Label { Text = "Skill hazirlama suresi:", Left = 14, Top = y + 3, Width = 160 });
            nCast = new NumericUpDown { Left = 180, Top = y, Width = 80, Minimum = 25, Maximum = 400, Value = 200 };
            Controls.Add(nCast);
            Controls.Add(new Label { Left = 270, Top = y + 3, Width = 480, ForeColor = Color.Silver,
                Text = "100 = normal, 200 = 2 kat uzun, 150 = 1,5 kat. Ok skilleri haric. CAST_SURESI" });
            y += 36;

            var bSave = new Button { Text = "AYARLARI KAYDET", Left = 14, Top = y, Width = 220, Height = 34, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 10f, FontStyle.Bold) };
            bSave.FlatAppearance.BorderColor = Gold;
            bSave.Click += (s, e) => SaveIni();
            Controls.Add(bSave);
            var bDefault = Btn("Varsayilana dondur", 150); bDefault.Left = 244; bDefault.Top = y + 4;
            bDefault.Click += (s, e) =>
            {
                for (int i = 0; i < 5; i++) nSpeed[i].Value = 100;
                nArrow.Value = 180; nCast.Value = 200;
                UpdateResult();
                Info("Varsayilan degerler yazildi (hiz 100, ok 180, hazirlama 200). Kalici olmasi icin AYARLARI KAYDET'e bas.");
            };
            Controls.Add(bDefault);
            Controls.Add(new Label { Left = 404, Top = y + 2, Width = 360, Height = 34, ForeColor = Color.Silver,
                Text = "Kaydettikten sonra oyunda GM karakterle \"+ayar_yenile\" yaz: sunucu kapanmadan herkese hemen uygulanir." });
            y += 56;

            Controls.Add(Title("SUNUCUYU YENIDEN BASLAT", y)); y += 24;
            Controls.Add(new Label { Left = 14, Top = y, Width = 720, Height = 36, ForeColor = Color.Silver,
                Text = "Spawn (harita) ve drop degisiklikleri sunucu acilirken okunur. Bu tus tum sunucu pencerelerini kapatip\r\n" +
                       "baslat.cmd ile sirayla yeniden acar (yaklasik 1,5 dakika). Once oyundan cik ki karakterin kaydedilsin." });
            y += 42;
            var bRestart = new Button { Text = "SUNUCUYU YENIDEN BASLAT", Left = 14, Top = y, Width = 220, Height = 34, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(110, 50, 40), ForeColor = Color.White, Font = new Font("Segoe UI", 10f, FontStyle.Bold) };
            bRestart.FlatAppearance.BorderColor = Gold;
            bRestart.Click += (s, e) => Restart();
            Controls.Add(bRestart);
            var bStop = Btn("Sadece kapat", 120); bStop.Left = 244; bStop.Top = y + 4;
            bStop.Click += (s, e) => { if (Confirm("Tum sunucu pencereleri kapatilacak. Emin misin?")) Info(StopServers()); };
            Controls.Add(bStop);
            y += 50;
            lblInfo = new Label { Left = 14, Top = y, Width = 720, Height = 40, ForeColor = Gold };
            Controls.Add(lblInfo);
        }

        Label Title(string t, int y) { return new Label { Text = t, Left = 14, Top = y, Width = 700, ForeColor = Gold, Font = new Font("Segoe UI", 10f, FontStyle.Bold) }; }

        Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        void Info(string s) { lblInfo.Text = s; }

        bool Confirm(string s) { return MessageBox.Show(s, "Sunucu", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) == DialogResult.Yes; }

        // ================= klasor =================
        void LoadDir()
        {
            try { if (File.Exists(_settingsFile)) tbDir.Text = File.ReadAllText(_settingsFile).Trim(); } catch { }
            if (tbDir.Text.Length == 0)
                foreach (var d in new[] { @"C:\KnightOnline\KO1299\sunucu", @"C:\KO1299\sunucu" })
                    if (Directory.Exists(d)) { tbDir.Text = d; break; }
        }

        void SaveDir()
        {
            try { Directory.CreateDirectory(Path.GetDirectoryName(_settingsFile)); File.WriteAllText(_settingsFile, tbDir.Text.Trim()); } catch { }
        }

        string IniPath { get { return Path.Combine(tbDir.Text.Trim(), "gameserver.ini"); } }

        // ================= ini =================
        void ReadIni()
        {
            var p = IniPath;
            if (tbDir.Text.Trim().Length == 0 || !File.Exists(p))
            {
                lblIni.Text = "gameserver.ini bulunamadi. Sunucu klasorunu sec (icinde Ebenezer.exe olan klasor). Sunucu bir kere acilinca dosya olusur.";
                lblIni.ForeColor = Color.Orange;
                return;
            }
            var ini = IniFile.Read(p);
            for (int i = 0; i < 5; i++)
            {
                int v;
                string s = ini.Get("MYKO", Keys[i]);
                if (s == null || !int.TryParse(s.Trim(), out v)) v = 100;
                nSpeed[i].Value = Math.Max(25, Math.Min(400, v));
            }
            nArrow.Value = ReadPct(ini, "OK_HIZI", 180);
            nCast.Value  = ReadPct(ini, "CAST_SURESI", 200);
            lblIni.Text = "Okundu: " + p;
            lblIni.ForeColor = Color.YellowGreen;
            UpdateResult();
        }

        static int ReadPct(IniFile ini, string key, int def)
        {
            int v;
            string s = ini.Get("MYKO", key);
            if (s == null || !int.TryParse(s.Trim(), out v)) v = def;
            return Math.Max(25, Math.Min(400, v));
        }

        void UpdateResult()
        {
            if (lblResult == null || nSpeed.Any(n => n == null)) return;
            var sb = new StringBuilder("Sonuc (oyundaki saldiri hizi):\r\n");
            for (int i = 1; i < 5; i++)
            {
                int pct = Math.Max(25, Math.Min(400, (int)nSpeed[0].Value * (int)nSpeed[i].Value / 100));
                string how = pct == 100 ? "normal" : pct > 100 ? "%" + (pct - 100) + " daha hizli" : "%" + (100 - pct) + " daha yavas";
                sb.Append("  ").Append(Labels[i].TrimEnd(':')).Append(": %").Append(pct).Append("  (").Append(how)
                  .Append(", 1.00 sn'lik silah ").Append((100.0 / pct).ToString("0.00")).Append(" sn)\r\n");
            }
            lblResult.Text = sb.ToString();
        }

        void SaveIni()
        {
            var p = IniPath;
            if (!File.Exists(p))
            {
                MessageBox.Show("gameserver.ini bulunamadi:\r\n" + p + "\r\n\r\nUstte sunucu klasorunu sec. Dosya yoksa sunucuyu bir kere ac-kapat.", "Sunucu",
                    MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            try
            {
                var bak = p + ".yedek_myko";
                if (!File.Exists(bak)) File.Copy(p, bak);
                var ini = IniFile.Read(p);
                for (int i = 0; i < 5; i++) ini.Set("MYKO", Keys[i], ((int)nSpeed[i].Value).ToString());
                ini.Set("MYKO", "OK_HIZI", ((int)nArrow.Value).ToString());
                ini.Set("MYKO", "CAST_SURESI", ((int)nCast.Value).ToString());
                ini.Write(p);
                SaveDir();
                Info("Kaydedildi. Oyunda GM karakterle \"+ayar_yenile\" yaz (ya da sunucuyu yeniden baslat).");
            }
            catch (Exception ex) { MessageBox.Show("Kaydedilemedi:\r\n\r\n" + ex.Message, "Sunucu", MessageBoxButtons.OK, MessageBoxIcon.Error); }
        }

        // ================= yeniden baslat =================
        string StopServers()
        {
            var closed = new List<string>();
            foreach (var name in ServerExes)
                foreach (var pr in Process.GetProcessesByName(name))
                {
                    try { pr.Kill(); pr.WaitForExit(10000); closed.Add(name); }
                    catch { }
                    finally { pr.Dispose(); }
                }
            return closed.Count == 0 ? "Acik sunucu yoktu." : "Kapatildi: " + string.Join(", ", closed.Distinct().ToArray());
        }

        void Restart()
        {
            var dir = tbDir.Text.Trim();
            var cmd = Path.Combine(dir, "baslat.cmd");
            if (!File.Exists(cmd))
            {
                MessageBox.Show("baslat.cmd bulunamadi:\r\n" + cmd + "\r\n\r\nUstte sunucu klasorunu sec.", "Sunucu", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            if (!Confirm("Tum sunucu pencereleri kapatilip yeniden acilacak. Oyundaysan once cik. Devam?")) return;
            try
            {
                Cursor = Cursors.WaitCursor;
                string stopped = StopServers();
                System.Threading.Thread.Sleep(2000);
                SaveDir();
                Process.Start(new ProcessStartInfo("cmd.exe", "/c \"\"" + cmd + "\"\"") { WorkingDirectory = dir, UseShellExecute = true });
                Info(stopped + ". baslat.cmd calistirildi: sunucular sirayla aciliyor, siyah pencere 'Hepsi baslatildi' diyene kadar bekle.");
            }
            catch (Exception ex) { MessageBox.Show("Baslatilamadi:\r\n\r\n" + ex.Message, "Sunucu", MessageBoxButtons.OK, MessageBoxIcon.Error); }
            finally { Cursor = Cursors.Default; }
        }
    }

    // Basit ini okuyucu/yazici: diger satirlara ve yorumlara dokunmaz, sadece verilen anahtari degistirir/ekler.
    public class IniFile
    {
        readonly List<string> _lines;
        readonly Encoding _enc;
        IniFile(List<string> lines, Encoding enc) { _lines = lines; _enc = enc; }

        public static IniFile Read(string path)
        {
            var enc = Encoding.Default;
            return new IniFile(File.ReadAllLines(path, enc).ToList(), enc);
        }

        int SectionStart(string section)
        {
            for (int i = 0; i < _lines.Count; i++)
                if (string.Equals(_lines[i].Trim(), "[" + section + "]", StringComparison.OrdinalIgnoreCase)) return i;
            return -1;
        }

        int SectionEnd(int start)
        {
            int i = start + 1;
            while (i < _lines.Count && !_lines[i].TrimStart().StartsWith("[")) i++;
            return i;
        }

        int FindKey(string section, string key, out int start)
        {
            start = SectionStart(section);
            if (start < 0) return -1;
            int end = SectionEnd(start);
            for (int i = start + 1; i < end; i++)
            {
                int eq = _lines[i].IndexOf('=');
                if (eq > 0 && string.Equals(_lines[i].Substring(0, eq).Trim(), key, StringComparison.OrdinalIgnoreCase)) return i;
            }
            return -1;
        }

        public string Get(string section, string key)
        {
            int start;
            int i = FindKey(section, key, out start);
            return i < 0 ? null : _lines[i].Substring(_lines[i].IndexOf('=') + 1);
        }

        public void Set(string section, string key, string value)
        {
            int start;
            int i = FindKey(section, key, out start);
            if (i >= 0) { _lines[i] = key + "=" + value; return; }
            if (start < 0)
            {
                if (_lines.Count > 0 && _lines[_lines.Count - 1].Trim().Length > 0) _lines.Add("");
                _lines.Add("[" + section + "]");
                _lines.Add(key + "=" + value);
                return;
            }
            int end = SectionEnd(start);
            while (end > start + 1 && _lines[end - 1].Trim().Length == 0) end--;
            _lines.Insert(end, key + "=" + value);
        }

        public void Write(string path) { File.WriteAllLines(path, _lines, _enc); }
    }
}
