using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

// Oyunun kendi dosyalarini (C:\KOVeri) okumak icin: .uif arayuz dosyalari, .dxt dokular, .tbl tablolar.
// Dosya bicimleri OpenKO istemci kaynak kodundan (N3Base) alinmistir. Hicbir oyun dosyasi bu programa gomulu degildir.
namespace KOEditor
{
    public class Tex
    {
        public int W, H;
        public int[] Argb; // satir satir, 0xAARRGGBB
    }

    public class UiNode
    {
        public int Type;          // eUI_TYPE
        public string Id = "";
        public int L, T, R, B;    // ekran koordinatlari
        public uint Style, Reserved;
        public string TexName;    // sadece image
        public float UL, UT, UR, UB;
        public int AreaType = -1; // sadece area
        public string Text;       // sadece string
        public List<UiNode> Children = new List<UiNode>();
        public const int TBase = 0, TButton = 1, TStatic = 2, TProgress = 3, TImage = 4, TScroll = 5,
            TString = 6, TTrack = 7, TEdit = 8, TArea = 9, TList = 14;
        public const int AreaSlot = 1, AreaInv = 2;
    }

    public static class KoFiles
    {
        // Windows'ta dosya adlari buyuk/kucuk harf duyarsizdir; baska sistemlerde test icin kendimiz arariz.
        public static string Resolve(string root, string rel)
        {
            if (string.IsNullOrEmpty(rel)) return null;
            string p = Path.Combine(root, rel.Replace('\\', Path.DirectorySeparatorChar));
            if (File.Exists(p)) return p;
            string cur = root;
            foreach (var part in rel.Split('\\', '/'))
            {
                if (part.Length == 0) continue;
                string found = null;
                if (Directory.Exists(cur))
                    foreach (var e in Directory.GetFileSystemEntries(cur))
                        if (string.Equals(Path.GetFileName(e), part, StringComparison.OrdinalIgnoreCase)) { found = e; break; }
                if (found == null) return null;
                cur = found;
            }
            return File.Exists(cur) ? cur : null;
        }

        static string ReadStr(BinaryReader r, int max)
        {
            int n = r.ReadInt32();
            if (n < 0 || n > max) throw new InvalidDataException("bad string length " + n);
            return n == 0 ? "" : Encoding.Default.GetString(r.ReadBytes(n));
        }

        // ---------------- NTF (.dxt) doku ----------------
        public static Tex LoadTexture(string path)
        {
            using (var r = new BinaryReader(File.OpenRead(path)))
            {
                int nl = r.ReadInt32();
                if (nl < 0 || nl > 1024) throw new InvalidDataException("bad name");
                r.ReadBytes(nl);
                var id = r.ReadBytes(4);
                if (id[0] != 'N' || id[1] != 'T' || id[2] != 'F') throw new InvalidDataException("not NTF");
                if (id[3] >= 7) throw new InvalidDataException("encrypted texture (NTF7) not supported");
                int w = r.ReadInt32(), h = r.ReadInt32(), fmt = r.ReadInt32();
                r.ReadInt32(); // mipmap
                if (w <= 0 || h <= 0 || w > 4096 || h > 4096) throw new InvalidDataException("bad size");
                var t = new Tex { W = w, H = h, Argb = new int[w * h] };
                switch (fmt)
                {
                    case 0x31545844: DecodeDxt(r.ReadBytes(Math.Max(8, w * h / 2)), t, 1); break; // DXT1
                    case 0x32545844:
                    case 0x33545844: DecodeDxt(r.ReadBytes(w * h), t, 3); break;                   // DXT2/3
                    case 0x34545844:
                    case 0x35545844: DecodeDxt(r.ReadBytes(w * h), t, 5); break;                   // DXT4/5
                    case 25: // A1R5G5B5
                    {
                        var b = r.ReadBytes(w * h * 2);
                        for (int i = 0; i < w * h; i++)
                        {
                            int v = b[i * 2] | (b[i * 2 + 1] << 8);
                            int a = (v & 0x8000) != 0 ? 255 : 0;
                            int rr = (v >> 10) & 31, gg = (v >> 5) & 31, bb = v & 31;
                            t.Argb[i] = (a << 24) | ((rr * 255 / 31) << 16) | ((gg * 255 / 31) << 8) | (bb * 255 / 31);
                        }
                        break;
                    }
                    case 26: // A4R4G4B4
                    {
                        var b = r.ReadBytes(w * h * 2);
                        for (int i = 0; i < w * h; i++)
                        {
                            int v = b[i * 2] | (b[i * 2 + 1] << 8);
                            t.Argb[i] = (((v >> 12) & 15) * 17 << 24) | (((v >> 8) & 15) * 17 << 16) | (((v >> 4) & 15) * 17 << 8) | ((v & 15) * 17);
                        }
                        break;
                    }
                    case 21: case 22: // A8R8G8B8 / X8R8G8B8
                    {
                        var b = r.ReadBytes(w * h * 4);
                        for (int i = 0; i < w * h; i++)
                            t.Argb[i] = BitConverter.ToInt32(b, i * 4) | (fmt == 22 ? unchecked((int)0xFF000000) : 0);
                        break;
                    }
                    case 20: // R8G8B8
                    {
                        var b = r.ReadBytes(w * h * 3);
                        for (int i = 0; i < w * h; i++)
                            t.Argb[i] = unchecked((int)0xFF000000) | (b[i * 3 + 2] << 16) | (b[i * 3 + 1] << 8) | b[i * 3];
                        break;
                    }
                    default: throw new InvalidDataException("unsupported texture format " + fmt);
                }
                return t;
            }
        }

        static int C565(int v)
        {
            int r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
            return ((r * 255 / 31) << 16) | ((g * 255 / 63) << 8) | (b * 255 / 31);
        }

        static int Lerp(int c0, int c1, int n, int d)
        {
            int r = (((c0 >> 16) & 255) * (d - n) + ((c1 >> 16) & 255) * n) / d;
            int g = (((c0 >> 8) & 255) * (d - n) + ((c1 >> 8) & 255) * n) / d;
            int b = ((c0 & 255) * (d - n) + (c1 & 255) * n) / d;
            return (r << 16) | (g << 8) | b;
        }

        static void DecodeDxt(byte[] d, Tex t, int kind)
        {
            int bw = Math.Max(1, (t.W + 3) / 4), bh = Math.Max(1, (t.H + 3) / 4);
            int bs = kind == 1 ? 8 : 16;
            var col = new int[4];
            var alpha = new int[16];
            for (int by = 0; by < bh; by++)
                for (int bx = 0; bx < bw; bx++)
                {
                    int o = (by * bw + bx) * bs;
                    if (o + bs > d.Length) return;
                    for (int i = 0; i < 16; i++) alpha[i] = 255;
                    if (kind == 3)
                    {
                        for (int i = 0; i < 16; i++) { int v = (d[o + i / 2] >> ((i & 1) * 4)) & 15; alpha[i] = v * 17; }
                        o += 8;
                    }
                    else if (kind == 5)
                    {
                        int a0 = d[o], a1 = d[o + 1];
                        ulong bits = 0;
                        for (int i = 0; i < 6; i++) bits |= (ulong)d[o + 2 + i] << (8 * i);
                        for (int i = 0; i < 16; i++)
                        {
                            int c = (int)((bits >> (3 * i)) & 7);
                            int a;
                            if (c == 0) a = a0; else if (c == 1) a = a1;
                            else if (a0 > a1) a = ((8 - c) * a0 + (c - 1) * a1) / 7;
                            else if (c == 6) a = 0; else if (c == 7) a = 255;
                            else a = ((6 - c) * a0 + (c - 1) * a1) / 5;
                            alpha[i] = a;
                        }
                        o += 8;
                    }
                    int v0 = d[o] | (d[o + 1] << 8), v1 = d[o + 2] | (d[o + 3] << 8);
                    col[0] = C565(v0); col[1] = C565(v1);
                    bool transp = false;
                    if (kind != 1 || v0 > v1) { col[2] = Lerp(col[0], col[1], 1, 3); col[3] = Lerp(col[0], col[1], 2, 3); }
                    else { col[2] = Lerp(col[0], col[1], 1, 2); col[3] = 0; transp = true; }
                    uint idx = (uint)(d[o + 4] | (d[o + 5] << 8) | (d[o + 6] << 16) | (d[o + 7] << 24));
                    for (int i = 0; i < 16; i++)
                    {
                        int x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
                        if (x >= t.W || y >= t.H) continue;
                        int c = (int)((idx >> (2 * i)) & 3);
                        int a = (transp && c == 3) ? 0 : alpha[i];
                        t.Argb[y * t.W + x] = (a << 24) | col[c];
                    }
                }
        }

        // ---------------- UIF arayuz dosyasi ----------------
        public static UiNode LoadUif(string path)
        {
            var data = File.ReadAllBytes(path);
            Exception last = null;
            foreach (int ver in new[] { 1264, 1098 })
            {
                try
                {
                    using (var r = new BinaryReader(new MemoryStream(data)))
                    {
                        var n = new UiNode { Type = UiNode.TBase };
                        ReadNode(r, n, ver);
                        return n;
                    }
                }
                catch (Exception ex) { last = ex; }
            }
            throw new InvalidDataException("uif okunamadi: " + (last != null ? last.Message : ""));
        }

        static void ReadNode(BinaryReader r, UiNode n, int ver)
        {
            // CN3BaseFileAccess::Load
            ReadStr(r, 256);
            // CN3UIBase::Load - once cocuklar
            int cc;
            if (ver >= 1264) { cc = r.ReadInt16(); r.ReadInt16(); } else cc = r.ReadInt32();
            if (cc < 0 || cc > 4096) throw new InvalidDataException("bad child count");
            for (int i = 0; i < cc; i++)
            {
                int type = r.ReadInt32();
                if (type < 0 || type > 14 || type == 10 || type == 11 || type == 12 || type == 13)
                    throw new InvalidDataException("unsupported ui type " + type);
                var c = new UiNode { Type = type };
                ReadNode(r, c, ver);
                n.Children.Add(c);
            }
            n.Id = ReadStr(r, 128);
            n.L = r.ReadInt32(); n.T = r.ReadInt32(); n.R = r.ReadInt32(); n.B = r.ReadInt32();
            r.ReadBytes(16); // movable rect
            n.Style = r.ReadUInt32(); n.Reserved = r.ReadUInt32();
            ReadStr(r, 1024); // tooltip
            ReadStr(r, 260); ReadStr(r, 260); // open/close sesleri

            switch (n.Type)
            {
                case UiNode.TImage:
                    n.TexName = ReadStr(r, 260);
                    n.UL = r.ReadSingle(); n.UT = r.ReadSingle(); n.UR = r.ReadSingle(); n.UB = r.ReadSingle();
                    r.ReadSingle(); // anim frame
                    break;
                case UiNode.TButton:
                    r.ReadBytes(16); ReadStr(r, 260); ReadStr(r, 260);
                    break;
                case UiNode.TStatic:
                    ReadStr(r, 260);
                    break;
                case UiNode.TEdit:
                    ReadStr(r, 260); ReadStr(r, 260);
                    break;
                case UiNode.TString:
                {
                    int fl = r.ReadInt32();
                    if (fl < 0 || fl > 32) throw new InvalidDataException("bad font");
                    if (fl > 0) { r.ReadBytes(fl); r.ReadInt32(); r.ReadInt32(); }
                    r.ReadInt32(); // color
                    int sl = r.ReadInt32();
                    if (sl < 0 || sl > 8192) throw new InvalidDataException("bad string");
                    n.Text = sl > 0 ? Encoding.Default.GetString(r.ReadBytes(sl)) : "";
                    if (ver >= 1264) { int ls = r.ReadInt32(); if (ls < 0 || ls > 128) throw new InvalidDataException("bad spacing"); }
                    break;
                }
                case UiNode.TArea:
                {
                    int at = r.ReadInt32();
                    if (at < 0 || at > 60) throw new InvalidDataException("bad area type");
                    n.AreaType = at;
                    break;
                }
                case UiNode.TList:
                {
                    int fl = r.ReadInt32();
                    if (fl < 0 || fl > 32) throw new InvalidDataException("bad font");
                    if (fl > 0) { r.ReadBytes(fl); r.ReadBytes(16); }
                    break;
                }
            }
        }

        // ---------------- TBL tablo ----------------
        // Donus: her satir icin sutun degerleri (int/uint/string/float...).
        public static Dictionary<uint, object[]> LoadTable(string path)
        {
            var d = File.ReadAllBytes(path);
            ushort kr = 0x0816; const ushort c1 = 0x6081, c2 = 0x1608;
            for (int i = 0; i < d.Length; i++)
            {
                byte b = (byte)(d[i] ^ (kr >> 8));
                kr = (ushort)((d[i] + kr) * c1 + c2);
                d[i] = b;
            }
            var res = new Dictionary<uint, object[]>();
            using (var r = new BinaryReader(new MemoryStream(d)))
            {
                int nc = r.ReadInt32();
                if (nc <= 0 || nc > 512) throw new InvalidDataException("bad column count");
                var types = new int[nc];
                for (int i = 0; i < nc; i++) types[i] = r.ReadInt32();
                int rows = r.ReadInt32();
                for (int k = 0; k < rows; k++)
                {
                    var row = new object[nc];
                    for (int j = 0; j < nc; j++)
                    {
                        switch (types[j])
                        {
                            case 1: row[j] = (int)r.ReadSByte(); break;
                            case 2: row[j] = (int)r.ReadByte(); break;
                            case 3: row[j] = (int)r.ReadInt16(); break;
                            case 4: row[j] = (int)r.ReadUInt16(); break;
                            case 5: row[j] = r.ReadInt32(); break;
                            case 6: row[j] = (long)r.ReadUInt32(); break;
                            case 7: { int n = r.ReadInt32(); row[j] = n > 0 ? Encoding.Default.GetString(r.ReadBytes(n)) : ""; break; }
                            case 8: row[j] = r.ReadSingle(); break;
                            case 9: row[j] = r.ReadDouble(); break;
                            default: throw new InvalidDataException("bad column type");
                        }
                    }
                    res[(uint)Convert.ToInt64(row[0])] = row;
                }
            }
            return res;
        }
    }

    // Oyun istemcisinin veri klasoru (orn. C:\KOVeri). Yoksa editor yine calisir, sadece gorseller cikmaz.
    public class ClientData
    {
        public readonly string Root;
        Dictionary<uint, object[]> _org, _anvil;
        readonly Dictionary<int, Dictionary<uint, object[]>> _ext = new Dictionary<int, Dictionary<uint, object[]>>();
        readonly Dictionary<string, Tex> _tex = new Dictionary<string, Tex>(StringComparer.OrdinalIgnoreCase);
        public string LastError;

        public ClientData(string root) { Root = root; }

        public static bool LooksValid(string root)
        {
            return !string.IsNullOrEmpty(root) && Directory.Exists(root) && KoFiles.Resolve(root, @"UI") != null || 
                   (!string.IsNullOrEmpty(root) && Directory.Exists(Path.Combine(root, "UI")));
        }

        public Tex GetTexture(string rel)
        {
            if (string.IsNullOrEmpty(rel)) return null;
            Tex t;
            if (_tex.TryGetValue(rel, out t)) return t;
            try
            {
                var p = KoFiles.Resolve(Root, rel);
                t = p == null ? null : KoFiles.LoadTexture(p);
            }
            catch (Exception ex) { LastError = rel + ": " + ex.Message; t = null; }
            _tex[rel] = t;
            return t;
        }

        // ---------------- bolge haritasi (minimap + harita boyu) ----------------
        Dictionary<uint, object[]> _zones;

        // Data\Zones.tbl: [1] arazi dosyasi (.gtd), [7] minimap (.dxt). Minimap tum haritayi kaplar,
        // istemci gibi: u = x / boy, v = 1 - z / boy. Boy = (tile sayisi - 1) * 4 metre.
        public bool GetZoneMap(int zone, out Tex map, out float sizeMeters)
        {
            map = null; sizeMeters = 0;
            try
            {
                if (_zones == null)
                {
                    var p = KoFiles.Resolve(Root, @"Data\Zones.tbl");
                    _zones = p == null ? new Dictionary<uint, object[]>() : KoFiles.LoadTable(p);
                }
                object[] row;
                row = ZoneRow(zone);
                if (row == null) return false;
                map = GetTexture(row[7] as string);
                var gtd = KoFiles.Resolve(Root, row[1] as string);
                if (gtd != null) sizeMeters = ReadTerrainSize(gtd);
                return map != null || sizeMeters > 0;
            }
            catch (Exception ex) { LastError = "Zones.tbl: " + ex.Message; return false; }
        }

        // Zones.tbl satiri. Bazi surumlerde numaralar 10 kati (21 -> 210), ikisine de bakilir.
        public object[] ZoneRow(int zone)
        {
            if (_zones == null)
            {
                var p = KoFiles.Resolve(Root, @"Data\Zones.tbl");
                _zones = p == null ? new Dictionary<uint, object[]>() : KoFiles.LoadTable(p);
            }
            object[] row;
            if (_zones.TryGetValue((uint)zone, out row) && row.Length >= 8) return row;
            if (_zones.TryGetValue((uint)(zone * 10), out row) && row.Length >= 8) return row;
            return null;
        }

        // Arazi yukseklikleri (.gtd): her `step` tile'da bir ornek. n x n float, metre. tileMeters = 4 * step.
        public float[] LoadHeights(int zone, int maxSamples, out int n, out float sizeMeters)
        {
            n = 0; sizeMeters = 0;
            var row = ZoneRow(zone);
            if (row == null) return null;
            var gtd = KoFiles.Resolve(Root, row[1] as string);
            if (gtd == null) return null;
            using (var r = new BinaryReader(File.OpenRead(gtd)))
            {
                int a = r.ReadInt32(), size;
                if (IsMapSize(a)) size = a;
                else
                {
                    int nl = r.ReadInt32();
                    r.ReadBytes(nl);
                    size = r.ReadInt32();
                    if (!IsMapSize(size)) return null;
                }
                sizeMeters = (size - 1) * 4f;
                int step = 1;
                while ((size - 1) / step + 1 > maxSamples) step *= 2;
                n = (size - 1) / step + 1;
                var h = new float[n * n];
                // MAPDATA: 8 bayt (float yukseklik + bit alanlari), x ana dizin: [x * size + z]
                var buf = r.ReadBytes(size * 8);
                for (int x = 0; x < size; x++)
                {
                    if (x > 0) buf = r.ReadBytes(size * 8);
                    if (buf.Length < size * 8) break;
                    if (x % step != 0) continue;
                    for (int z = 0; z < size; z += step)
                        h[(x / step) * n + z / step] = BitConverter.ToSingle(buf, z * 8);
                }
                return h;
            }
        }

        // N3Terrain::Load: (1264+ formatinda once surum + isim) sonra int tile sayisi.
        static float ReadTerrainSize(string path)
        {
            using (var r = new BinaryReader(File.OpenRead(path)))
            {
                int a = r.ReadInt32();
                if (IsMapSize(a)) return (a - 1) * 4f;
                if (a >= 0 && a <= 2)
                {
                    int nl = r.ReadInt32();
                    if (nl >= 0 && nl <= 30)
                    {
                        r.ReadBytes(nl);
                        int n = r.ReadInt32();
                        if (IsMapSize(n)) return (n - 1) * 4f;
                    }
                }
            }
            return 0;
        }

        static bool IsMapSize(int n) { return n > 1 && n - 1 <= 4096 && (n - 1) % 4 == 0; }

        public UiNode LoadInventoryUi(bool karus)
        {
            string[] names = karus
                ? new[] { @"UI_US\ka_inventory_us.uif", @"UI\ka_inventory.uif", @"UI_US\el_inventory_us.uif" }
                : new[] { @"UI_US\el_inventory_us.uif", @"UI\el_inventory.uif", @"UI_US\ka_inventory_us.uif" };
            foreach (var n in names)
            {
                var p = KoFiles.Resolve(Root, n);
                if (p == null) continue;
                try { return KoFiles.LoadUif(p); }
                catch (Exception ex) { LastError = n + ": " + ex.Message; }
            }
            return null;
        }

        // Item_Org: esya no (temel, Num / 1000 * 1000) -> satir. Sutun 37 (indeks 36) = sinif (1 low, 2 middle, 3 high)
        public Dictionary<uint, object[]> ItemOrg() { LoadTables(); return _org; }

        bool LoadTables()
        {
            if (_org != null) return _org.Count > 0;
            _org = new Dictionary<uint, object[]>();
            try
            {
                var p = KoFiles.Resolve(Root, @"Data\Item_Org_us.tbl") ?? KoFiles.Resolve(Root, @"Data\Item_Org.tbl");
                if (p != null) _org = KoFiles.LoadTable(p);
                var overlay = KoFiles.Resolve(Root, @"Data\NTT\Item_Org_us.tbl");
                if (overlay != null)
                {
                    var anvil = KoFiles.Resolve(Root, @"Data\NTT\Anvil_us.tbl");
                    if (anvil != null) _anvil = KoFiles.LoadTable(anvil);
                    var indices = new HashSet<int>();
                    for (int i = 24; i < 159; i++)
                        if (File.Exists(Path.Combine(Root, @"Data\NTT\Item_Ext_" + i + "_us.tbl"))) indices.Add(i);
                    foreach (var pair in KoFiles.LoadTable(overlay))
                        if (pair.Value.Length == 37 && pair.Key % 1000 == 0 && !_org.ContainsKey(pair.Key)
                            && indices.Contains(Convert.ToInt32(pair.Value[1]))) _org.Add(pair.Key, pair.Value);
                }
            }
            catch (Exception ex) { LastError = "Item_Org: " + ex.Message; }
            return _org.Count > 0;
        }

        Dictionary<uint, object[]> Ext(int idx)
        {
            Dictionary<uint, object[]> e;
            if (_ext.TryGetValue(idx, out e)) return e;
            e = null;
            try
            {
                var p = KoFiles.Resolve(Root, @"Data\Item_Ext_" + idx + "_us.tbl") ?? KoFiles.Resolve(Root, @"Data\Item_Ext_" + idx + ".tbl");
                if (idx >= 24) p = KoFiles.Resolve(Root, @"Data\NTT\Item_Ext_" + idx + "_us.tbl");
                if (p != null) e = KoFiles.LoadTable(p);
            }
            catch (Exception ex) { LastError = "Item_Ext_" + idx + ": " + ex.Message; }
            _ext[idx] = e;
            return e;
        }

        // Istemcinin MakeResrcFileNameForUPC mantigi: simge = UI\ItemIcon_a_bbbb_cc_d.dxt
        public string IconPath(int itemNum)
        {
            if (itemNum <= 0 || !LoadTables()) return null;
            object[] org;
            if (!_org.TryGetValue((uint)(itemNum / 1000 * 1000), out org)) return null;
            long icon = Convert.ToInt64(org[7]);
            int extIdx = Convert.ToInt32(org[1]);
            var ext = Ext(extIdx);
            object[] er;
            if ((extIdx >= 24 && _anvil != null && _anvil.TryGetValue((uint)itemNum, out er))
                || (ext != null && ext.TryGetValue((uint)(itemNum % 1000), out er)))
            {
                long ei = Convert.ToInt64(er[6]);
                if (ei != 0) icon = ei;
            }
            if (icon == 0) return null;
            var rel = string.Format(@"UI\ItemIcon_{0}_{1:0000}_{2:00}_{3}.dxt", icon / 10000000, (icon / 1000) % 10000, (icon / 10) % 100, icon % 10);
            return extIdx >= 24 && File.Exists(Path.Combine(Root, "NTT", rel)) ? Path.Combine("NTT", rel) : rel;
        }

        public Tex GetIcon(int itemNum)
        {
            return GetTexture(IconPath(itemNum));
        }

        // Simge neden cikmadi? (editorde kullaniciya gostermek icin)
        public string IconProblem(int itemNum)
        {
            if (!LoadTables()) return "Oyun klasorunde Data\\Item_Org_us.tbl okunamadi" + (LastError != null ? " (" + LastError + ")" : "") + ".";
            var path = IconPath(itemNum);
            if (path == null) return "Bu esya oyunun esya tablosunda (Item_Org) yok, oyunda da gorunmez.";
            if (KoFiles.Resolve(Root, path) == null) return "Simge dosyasi bulunamadi: " + path;
            if (GetTexture(path) == null) return "Simge okunamadi: " + (LastError ?? path);
            return null;
        }
    }

    // Arayuz agacini bir piksel tuvaline cizer (oyundaki cizim sirasi: dosyadaki sira).
    public static class UiRender
    {
        public static int[] Compose(UiNode root, ClientData cd, out int w, out int h)
        {
            w = Math.Max(1, root.R - root.L); h = Math.Max(1, root.B - root.T);
            var canvas = new int[w * h];
            Draw(root, cd, canvas, w, h, root.L, root.T);
            return canvas;
        }

        // Cizilmeyecek alt agaclar: cop kutusu onay penceresi, karakter onizleme alani vb.
        static bool Skip(UiNode n)
        {
            if (n.Type == UiNode.TArea) return true;
            var id = n.Id.ToLowerInvariant();
            return id.Contains("destroy") || id.Contains("samma");
        }

        static void Draw(UiNode n, ClientData cd, int[] cv, int w, int h, int ox, int oy)
        {
            if (Skip(n)) return;
            if (n.Type == UiNode.TImage)
            {
                var t = cd.GetTexture(n.TexName);
                if (t != null) Blit(t, n, cv, w, h, ox, oy);
                // animasyonlu resimlerde sadece ilk kare
                bool anim = (n.Style & 0x10000) != 0 && n.Children.Exists(c => c.Type == UiNode.TImage);
                foreach (var c in n.Children)
                {
                    if (anim && c.Type == UiNode.TImage && c.Reserved != 0) continue;
                    Draw(c, cd, cv, w, h, ox, oy);
                }
                return;
            }
            foreach (var c in n.Children)
            {
                // dugmelerde sadece normal durum (Reserved 0) resmi
                if (n.Type == UiNode.TButton && c.Type == UiNode.TImage && c.Reserved != 0) continue;
                // ilerleme/kaydirma cubuklarinda arka plan disinda cizme
                Draw(c, cd, cv, w, h, ox, oy);
            }
        }

        static void Blit(Tex t, UiNode n, int[] cv, int w, int h, int ox, int oy)
        {
            int dw = n.R - n.L, dh = n.B - n.T;
            if (dw <= 0 || dh <= 0) return;
            float u0 = n.UL * t.W, v0 = n.UT * t.H, u1 = n.UR * t.W, v1 = n.UB * t.H;
            for (int y = 0; y < dh; y++)
            {
                int cy = n.T - oy + y;
                if (cy < 0 || cy >= h) continue;
                int sy = (int)(v0 + (v1 - v0) * (y + 0.5f) / dh);
                if (sy < 0) sy = 0; if (sy >= t.H) sy = t.H - 1;
                for (int x = 0; x < dw; x++)
                {
                    int cx = n.L - ox + x;
                    if (cx < 0 || cx >= w) continue;
                    int sx = (int)(u0 + (u1 - u0) * (x + 0.5f) / dw);
                    if (sx < 0) sx = 0; if (sx >= t.W) sx = t.W - 1;
                    int src = t.Argb[sy * t.W + sx];
                    int a = (src >> 24) & 255;
                    if (a == 0) continue;
                    int di = cy * w + cx;
                    if (a == 255) { cv[di] = src; continue; }
                    int dst = cv[di];
                    int da = (dst >> 24) & 255;
                    int r = (((src >> 16) & 255) * a + ((dst >> 16) & 255) * (255 - a)) / 255;
                    int g = (((src >> 8) & 255) * a + ((dst >> 8) & 255) * (255 - a)) / 255;
                    int b = ((src & 255) * a + (dst & 255) * (255 - a)) / 255;
                    int oa = a + da * (255 - a) / 255;
                    cv[di] = (oa << 24) | (r << 16) | (g << 8) | b;
                }
            }
        }

        public static IEnumerable<UiNode> All(UiNode n)
        {
            yield return n;
            foreach (var c in n.Children)
                foreach (var x in All(c)) yield return x;
        }
    }
}
