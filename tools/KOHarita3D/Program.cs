using System;
using System.Collections.Generic;
using System.Data.SqlClient;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using KOEditor;

namespace KOHarita3D
{
    // Myko 3D harita editoru: bilgisayarda kucuk bir web sunucusu acar (sadece 127.0.0.1),
    // tarayicida three.js ile araziyi 3D cizer, mob / NPC dogma yerlerini (K_NPCPOS) duzenletir.
    static class Program
    {
        [STAThread]
        static void Main(string[] args)
        {
            Application.EnableVisualStyles();
            Application.Run(new MainWindow(args));
        }
    }

    public class MainWindow : Form
    {
        TextBox tbServer, tbClient;
        CheckBox cbSqlLogin;
        Label lblState;
        TextBox tbLog;
        Button bStart;
        WebHost _host;

        static readonly Color Gold = Color.FromArgb(214, 178, 96);

        public MainWindow(string[] args)
        {
            Text = "Myko 3D Harita Editoru";
            ClientSize = new Size(640, 360);
            BackColor = Color.FromArgb(34, 31, 28);
            ForeColor = Color.Gainsboro;
            Font = new Font("Segoe UI", 9.5f);
            StartPosition = FormStartPosition.CenterScreen;

            int y = 14;
            Controls.Add(new Label { Text = "SQL sunucu:", Left = 14, Top = y + 3, Width = 100 });
            tbServer = new TextBox { Left = 120, Top = y, Width = 220, Text = @".\SQLEXPRESS" };
            Controls.Add(tbServer);
            cbSqlLogin = new CheckBox { Text = "knight/knight", Left = 350, Top = y + 1, Width = 140, Checked = true };
            Controls.Add(cbSqlLogin);
            y += 32;
            Controls.Add(new Label { Text = "Oyun klasoru:", Left = 14, Top = y + 3, Width = 100 });
            tbClient = new TextBox { Left = 120, Top = y, Width = 380, Text = @"C:\KnightOnline\KOVeri" };
            Controls.Add(tbClient);
            var bBrowse = new Button { Text = "Sec...", Left = 506, Top = y - 1, Width = 70, FlatStyle = FlatStyle.Flat };
            bBrowse.Click += (s, e) => { using (var d = new FolderBrowserDialog { SelectedPath = tbClient.Text }) if (d.ShowDialog(this) == DialogResult.OK) tbClient.Text = d.SelectedPath; };
            Controls.Add(bBrowse);
            y += 40;
            bStart = new Button { Text = "3D HARITAYI AC", Left = 120, Top = y, Width = 220, Height = 36, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 10.5f, FontStyle.Bold) };
            bStart.FlatAppearance.BorderColor = Gold;
            bStart.Click += (s, e) => Start();
            Controls.Add(bStart);
            lblState = new Label { Left = 350, Top = y + 8, Width = 280, ForeColor = Gold };
            Controls.Add(lblState);
            y += 48;
            tbLog = new TextBox { Left = 14, Top = y, Width = 612, Height = 360 - y - 14, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical,
                BackColor = Color.FromArgb(24, 22, 20), ForeColor = Color.Silver, BorderStyle = BorderStyle.FixedSingle };
            Controls.Add(tbLog);
            Log("Arazi oyun klasorundeki Zones\\*.gtd dosyasindan, harita resmi minimap'ten okunur. Binalar cizilmez.");
            Log("Degisiklikler K_NPCPOS tablosuna yazilir (ilk kayitta yedek alinir). AI sunucusu yeniden baslayinca gecerli olur.");
            Log("Tarayici: Chrome / Edge / Firefox (WebGL gerekir).");

            LoadSettings();
            FormClosing += (s, e) => { SaveSettings(); if (_host != null) _host.Stop(); };
            if (args.Length >= 2) { tbServer.Text = args[0]; tbClient.Text = args[1]; }
            if (args.Length >= 3 && args[2] == "--auto") Shown += (s, e) => Start();
        }

        static string SettingsPath { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "KOEditor", "ayarlar.txt"); } }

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

        public void Log(string s)
        {
            if (InvokeRequired) { BeginInvoke(new Action<string>(Log), s); return; }
            tbLog.AppendText(DateTime.Now.ToString("HH:mm:ss") + "  " + s + "\r\n");
        }

        void Start()
        {
            try
            {
                var b = new SqlConnectionStringBuilder { DataSource = tbServer.Text.Trim(), InitialCatalog = "KN_online", ConnectTimeout = 8 };
                if (cbSqlLogin.Checked) { b.UserID = "knight"; b.Password = "knight"; } else b.IntegratedSecurity = true;
                using (var c = new SqlConnection(b.ConnectionString)) c.Open();
                if (!Directory.Exists(tbClient.Text)) Log("UYARI: oyun klasoru bulunamadi, arazi yerine duz zemin cizilir.");
                SaveSettings();
                if (_host != null) _host.Stop();
                _host = new WebHost(new SpawnDb(b.ConnectionString), Directory.Exists(tbClient.Text) ? new ClientData(tbClient.Text) : null, Log);
                int port = _host.Start();
                string url = "http://127.0.0.1:" + port + "/";
                lblState.Text = "Acik: " + url;
                Log("Tarayicida aciliyor: " + url + "  (bu pencere acik kalmali)");
                try { Process.Start(url); } catch (Exception ex) { Log("Tarayici acilamadi, adresi elle ac: " + ex.Message); }
            }
            catch (Exception ex)
            {
                Log("HATA: " + ex.Message);
                MessageBox.Show("Veritabanina baglanilamadi. SQL Server acik mi, sunucu adi dogru mu?\r\n\r\n" + ex.Message, Text);
            }
        }
    }

    // Cok kucuk HTTP sunucusu (HttpListener yonetici izni / URL kaydi istedigi icin TcpListener)
    public class WebHost
    {
        readonly SpawnDb _db;
        readonly ClientData _cd;
        readonly Action<string> _log;
        readonly object _lock = new object();
        readonly Dictionary<short, List<SpawnRow>> _loaded = new Dictionary<short, List<SpawnRow>>();
        TcpListener _tl;
        Thread _th;
        volatile bool _run;
        Dictionary<short, NpcName> _mobs = new Dictionary<short, NpcName>(), _npcs = new Dictionary<short, NpcName>();

        public WebHost(SpawnDb db, ClientData cd, Action<string> log) { _db = db; _cd = cd; _log = log; }

        public int Start()
        {
            _db.LoadNames(_mobs, _npcs);
            for (int port = 8137; port < 8160; port++)
            {
                try { _tl = new TcpListener(IPAddress.Loopback, port); _tl.Start(); _run = true; _th = new Thread(Loop) { IsBackground = true }; _th.Start(); return port; }
                catch (SocketException) { _tl = null; }
            }
            throw new Exception("Bos port bulunamadi (8137-8159).");
        }

        public void Stop() { _run = false; try { if (_tl != null) _tl.Stop(); } catch { } }

        void Loop()
        {
            while (_run)
            {
                TcpClient c;
                try { c = _tl.AcceptTcpClient(); }
                catch { break; }
                ThreadPool.QueueUserWorkItem(_ => Handle(c));
            }
        }

        void Handle(TcpClient c)
        {
            try
            {
                using (c)
                {
                    c.ReceiveTimeout = 15000;
                    var s = c.GetStream();
                    string head = ReadHeader(s);
                    if (head == null) return;
                    var lines = head.Split(new[] { "\r\n" }, StringSplitOptions.None);
                    var first = lines[0].Split(' ');
                    if (first.Length < 2) return;
                    string method = first[0], url = first[1];
                    int len = 0;
                    foreach (var l in lines)
                        if (l.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase)) int.TryParse(l.Substring(15).Trim(), out len);
                    byte[] body = new byte[Math.Max(0, Math.Min(len, 32 * 1024 * 1024))];
                    int got = 0;
                    while (got < body.Length) { int n = s.Read(body, got, body.Length - got); if (n <= 0) break; got += n; }

                    string path = url, query = "";
                    int q = url.IndexOf('?');
                    if (q >= 0) { path = url.Substring(0, q); query = url.Substring(q + 1); }
                    var qs = query.Split('&').Where(x => x.Contains('=')).ToDictionary(x => x.Substring(0, x.IndexOf('=')), x => Uri.UnescapeDataString(x.Substring(x.IndexOf('=') + 1)));

                    byte[] resp; string type; int code = 200;
                    try { Route(method, path, qs, body, out resp, out type); }
                    catch (Exception ex)
                    {
                        code = 500; type = "application/json; charset=utf-8";
                        resp = Encoding.UTF8.GetBytes(MiniJson.Serialize(new { hata = ex.Message }));
                        _log("HATA " + path + ": " + ex.Message);
                    }
                    if (resp == null) { code = 404; type = "text/plain"; resp = Encoding.ASCII.GetBytes("bulunamadi"); }
                    var h = Encoding.ASCII.GetBytes("HTTP/1.1 " + code + (code == 200 ? " OK" : " Hata") + "\r\nContent-Type: " + type +
                        "\r\nContent-Length: " + resp.Length + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
                    s.Write(h, 0, h.Length);
                    s.Write(resp, 0, resp.Length);
                }
            }
            catch { }
        }

        static string ReadHeader(NetworkStream s)
        {
            var ms = new MemoryStream();
            int b, m = 0;
            while ((b = s.ReadByte()) >= 0)
            {
                ms.WriteByte((byte)b);
                m = (b == '\r' || b == '\n') ? m + 1 : 0;
                if (m == 4) return Encoding.ASCII.GetString(ms.ToArray());
                if (ms.Length > 65536) return null;
            }
            return null;
        }

        // Sayfa dosyalari exe'nin yanindaki "web" klasorunden okunur (yalnizca bu listedekiler).
        static readonly HashSet<string> WebFiles = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
            { "index.html", "app.js", "three.module.min.js", "OrbitControls.js", "LICENSE-three.txt" };

        static byte[] Res(string name)
        {
            if (!WebFiles.Contains(name)) return null;
            string dir = Path.Combine(Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location), "web");
            string p = Path.Combine(dir, name);
            if (!File.Exists(p))
                return name == "index.html"
                    ? Encoding.UTF8.GetBytes("<meta charset=utf-8><p style='font:16px sans-serif'>web klasoru bulunamadi: " + dir +
                                             "<br>KOHarita3D.exe ile birlikte gelen web klasorunu ayni yere koy.</p>")
                    : null;
            return File.ReadAllBytes(p);
        }

        byte[] J(object o) { return Encoding.UTF8.GetBytes(MiniJson.Serialize(o)); }

        void Route(string method, string path, Dictionary<string, string> qs, byte[] body, out byte[] resp, out string type)
        {
            type = "application/json; charset=utf-8";
            resp = null;
            if (method == "GET" && (path == "/" || path == "/index.html")) { type = "text/html; charset=utf-8"; resp = Res("index.html"); return; }
            if (method == "GET" && path.EndsWith(".js")) { type = "text/javascript; charset=utf-8"; resp = Res(path.TrimStart('/')); return; }
            if (method == "GET" && path == "/LICENSE-three.txt") { type = "text/plain; charset=utf-8"; resp = Res("LICENSE-three.txt"); return; }

            short zone = 0;
            string zs;
            if (qs.TryGetValue("zone", out zs)) short.TryParse(zs, out zone);

            if (path == "/api/zones")
            {
                resp = J(_db.GetZones().Select(z => new { zone = z.ZoneNo, name = string.IsNullOrEmpty(z.Name) ? z.MapFile : z.Name }).ToList());
            }
            else if (path == "/api/names")
            {
                resp = J(new
                {
                    mobs = _mobs.Values.OrderBy(x => x.Sid).Select(x => new { id = x.Sid, name = x.Name, lvl = x.Level }).ToList(),
                    npcs = _npcs.Values.OrderBy(x => x.Sid).Select(x => new { id = x.Sid, name = x.Name, lvl = x.Level }).ToList()
                });
            }
            else if (path == "/api/terrain")
            {
                int n = 0; float size = 0; float[] h = null;
                lock (_lock) { if (_cd != null) { try { h = _cd.LoadHeights(zone, 257, out n, out size); } catch (Exception ex) { _log("Arazi okunamadi: " + ex.Message); } } }
                // ikili: int n, float boy, n*n float
                var ms = new MemoryStream();
                using (var w = new BinaryWriter(ms))
                {
                    w.Write(h == null ? 0 : n);
                    w.Write(size);
                    if (h != null) foreach (var v in h) w.Write(v);
                }
                type = "application/octet-stream";
                resp = ms.ToArray();
            }
            else if (path == "/api/minimap")
            {
                Tex tex = null; float size;
                lock (_lock) { if (_cd != null) _cd.GetZoneMap(zone, out tex, out size); }
                if (tex == null) { resp = null; return; }
                using (var bmp = new Bitmap(tex.W, tex.H, PixelFormat.Format32bppArgb))
                {
                    var bd = bmp.LockBits(new Rectangle(0, 0, tex.W, tex.H), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
                    System.Runtime.InteropServices.Marshal.Copy(tex.Argb, 0, bd.Scan0, tex.Argb.Length);
                    bmp.UnlockBits(bd);
                    var ms = new MemoryStream();
                    bmp.Save(ms, ImageFormat.Png);
                    type = "image/png";
                    resp = ms.ToArray();
                }
            }
            else if (path == "/api/spawns")
            {
                var rows = _db.GetZone(zone);
                lock (_lock) _loaded[zone] = rows;
                resp = J(new
                {
                    backup = _db.HasBackup(),
                    rows = rows.Select((r, i) => new
                    {
                        id = i, npc = r.NpcId, isNpc = r.IsNpc, act = r.ActType, name = NameOf(r), lvl = LevelOf(r),
                        num = (int)r.NumNpc, reg = (int)r.RegTime, minX = r.MinX, minZ = r.MinZ, maxX = r.MaxX, maxZ = r.MaxZ,
                        limMinX = Math.Min(r.LimitMinX, r.LimitMaxX), limMaxX = Math.Max(r.LimitMinX, r.LimitMaxX),
                        limMinZ = Math.Min(r.LimitMinZ, r.LimitMaxZ), limMaxZ = Math.Max(r.LimitMinZ, r.LimitMaxZ)
                    }).ToList()
                });
            }
            else if (path == "/api/find")
            {
                // Tum haritalarda isim / numara ile arama + hicbir haritada olmayan mob / NPC'ler
                string q;
                qs.TryGetValue("q", out q);
                q = (q ?? "").Trim();
                int num;
                bool isNum = int.TryParse(q, out num);
                Func<int, bool, bool> match = (id, npc) => q.Length > 0 &&
                    (isNum ? id == num : NameOf(id, npc).IndexOf(q, StringComparison.OrdinalIgnoreCase) >= 0);
                var zones = _db.GetZones().ToDictionary(z => z.ZoneNo, z => string.IsNullOrEmpty(z.Name) ? z.MapFile : z.Name);
                var hits = _db.FindAll().Where(h => match(h.NpcId, h.IsNpc)).OrderBy(h => h.IsNpc).ThenBy(h => h.ZoneId).ThenBy(h => h.NpcId).ToList();
                var placed = new HashSet<int>(hits.Select(h => h.NpcId));
                string zn;
                resp = J(new
                {
                    hits = hits.Take(80).Select(h => new
                    {
                        zone = (int)h.ZoneId, zoneName = zones.TryGetValue(h.ZoneId, out zn) ? zn : "", npc = h.NpcId, isNpc = h.IsNpc,
                        name = NameOf(h.NpcId, h.IsNpc), x = h.X, z = h.Z, num = h.Count
                    }).ToList(),
                    more = Math.Max(0, hits.Count - 80),
                    unplaced = _mobs.Values.Concat(_npcs.Values)
                        .Where(n => !placed.Contains(n.Sid) && match(n.Sid, n.IsNpc))
                        .OrderBy(n => n.IsNpc).ThenBy(n => n.Sid).Take(20)
                        .Select(n => new { id = (int)n.Sid, name = n.Name, isNpc = n.IsNpc, lvl = (int)n.Level }).ToList()
                });
            }
            else if (path == "/api/save" && method == "POST")
            {
                List<SpawnRow> orig;
                lock (_lock) _loaded.TryGetValue(zone, out orig);
                if (orig == null) throw new Exception("Once haritayi yukle.");
                var list = ((List<object>)MiniJson.Parse(Encoding.UTF8.GetString(body))).Cast<Dictionary<string, object>>().ToList();
                var outRows = new List<SpawnRow>();
                foreach (var d in list)
                {
                    int id = Convert.ToInt32(d["id"]);
                    int npc = Convert.ToInt32(d["npc"]);
                    bool isNpc = Convert.ToBoolean(d["isNpc"]);
                    int minX = Convert.ToInt32(d["minX"]), minZ = Convert.ToInt32(d["minZ"]), maxX = Convert.ToInt32(d["maxX"]), maxZ = Convert.ToInt32(d["maxZ"]);
                    int num = Math.Max(1, Math.Min(255, Convert.ToInt32(d["num"])));
                    int reg = Math.Max(SpawnDb.RegTimeMin, Math.Min(short.MaxValue, Convert.ToInt32(d["reg"])));
                    if (maxX < minX || maxZ < minZ) throw new Exception("Gecersiz alan (" + npc + ")");
                    if ((isNpc ? !_npcs.ContainsKey((short)npc) : !_mobs.ContainsKey((short)npc))) throw new Exception(npc + " numarali " + (isNpc ? "NPC" : "mob") + " yok.");
                    SpawnRow r;
                    if (id >= 0 && id < orig.Count)
                    {
                        r = orig[id].Clone();
                        int cx = (r.MinX + r.MaxX) / 2, cz = (r.MinZ + r.MaxZ) / 2;
                        int nx = (minX + maxX) / 2, nz = (minZ + maxZ) / 2;
                        // once kaydir (gezme alani ve yol da kayar), sonra alani ayarla
                        if (nx != cx || nz != cz) r.Move(nx - cx, nz - cz);
                        if (r.MinX != minX || r.MaxX != maxX || r.MinZ != minZ || r.MaxZ != maxZ) r.SetArea(minX, minZ, maxX, maxZ);
                        if (r.IsNpc != isNpc) r.ActType = (byte)(isNpc ? 100 : 1);
                    }
                    else
                    {
                        int x = (minX + maxX) / 2, z = (minZ + maxZ) / 2;
                        r = new SpawnRow { ZoneId = zone, ActType = (byte)(isNpc ? 100 : 1), LeftX = minX, RightX = maxX, TopZ = minZ, BottomZ = maxZ,
                            LimitMinX = minX - 10, LimitMaxX = maxX + 10, LimitMinZ = minZ - 10, LimitMaxZ = maxZ + 10 };
                    }
                    r.ZoneId = zone; r.NpcId = npc;
                    // degismeyen degerler oldugu gibi kalir (orijinal tabloda 15'ten kucuk sure vb. olabilir)
                    int rawNum = Convert.ToInt32(d["num"]), rawReg = Convert.ToInt32(d["reg"]);
                    if (!(id >= 0 && id < orig.Count && rawNum == orig[id].NumNpc)) r.NumNpc = (byte)num;
                    if (!(id >= 0 && id < orig.Count && rawReg == orig[id].RegTime)) r.RegTime = (short)reg;
                    outRows.Add(r);
                }
                bool bk = _db.SaveZone(zone, outRows);
                _log("Bolge " + zone + " kaydedildi: " + outRows.Count + " dogma yeri" + (bk ? " (ilk kayit: K_NPCPOS yedeklendi)" : "") + ".");
                resp = J(new { ok = true, count = outRows.Count, backup = bk });
            }
            else if (path == "/api/looks")
            {
                resp = J(_db.NpcLooks().Select(x => new { sid = x[0], name = x[1], pid = x[2] }).ToList());
            }
            else if (path == "/api/look" && method == "POST")
            {
                var d = (Dictionary<string, object>)MiniJson.Parse(Encoding.UTF8.GetString(body));
                int sid = Convert.ToInt32(d["sid"]), pid = Convert.ToInt32(d["pid"]);
                _db.SetNpcLook(sid, pid);
                _log("NPC " + sid + " gorunumu " + pid + " yapildi (sunucu yeniden baslayinca gecerli).");
                resp = J(new { ok = true });
            }
            else if (path == "/api/restore" && method == "POST")
            {
                if (!_db.HasBackup()) throw new Exception("Yedek yok (bu harita hic degistirilmemis).");
                _db.RestoreZone(zone);
                _log("Bolge " + zone + " orijinale dondu.");
                resp = J(new { ok = true });
            }
        }

        string NameOf(SpawnRow r) { return NameOf(r.NpcId, r.IsNpc); }

        string NameOf(int id, bool isNpc)
        {
            NpcName n;
            if (id < short.MinValue || id > short.MaxValue) return "? " + id;
            if ((isNpc ? _npcs : _mobs).TryGetValue((short)id, out n)) return n.Name;
            if ((isNpc ? _mobs : _npcs).TryGetValue((short)id, out n)) return n.Name; // tur alani tutmasa da adi bul
            return "? " + id;
        }

        int LevelOf(SpawnRow r)
        {
            NpcName n;
            var d = r.IsNpc ? _npcs : _mobs;
            return d.TryGetValue((short)r.NpcId, out n) ? n.Level : 0;
        }
    }
}
