using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.IO;
using System.Linq;
using KOEditor;

namespace KOSkillEditor
{
    // Bir skill ozelligi: sunucu veritabanindaki sutunu ve oyun (.tbl) dosyasindaki karsiligi.
    public class Field
    {
        public string Key, Label, Group, Help, Unit;
        public int TypeNo;                 // 0 = her skill (MAGIC / Skill_Magic_Main), 1..4 = MAGIC_TYPEn / Skill_Magic_n
        public string DbCol, TblCol;       // yoksa null
        public double Scale = 1;           // gosterilen = ham / Scale (orn. 10 = saniyenin onda biri)
        public int Sign = 1;               // gosterilen = ham * Sign (buyu hasari eksi tutulur)
        public bool Names;                 // deger yerine ad goster (element)
        public string DbTable { get { return TypeNo == 0 ? "MAGIC" : "MAGIC_TYPE" + TypeNo; } }
        public string DbKey { get { return TypeNo == 0 ? "MagicNum" : "iNum"; } }
        public string TblPrefix { get { return TypeNo == 0 ? "Skill_Magic_Main" : "Skill_Magic_" + TypeNo; } }
        public double Show(long raw) { return raw * Sign / Scale; }
        public long Raw(double shown) { return (long)Math.Round(shown * Scale) * Sign; }
        public string ShowText(long raw)
        {
            if (Names) return SkillModel.ElementName((int)raw);
            double v = Show(raw);
            return Scale == 1 ? v.ToString("0") : v.ToString("0.0");
        }
    }

    public class Skill
    {
        public int Id, Code, Type1, Type2;
        public string Name = "", Desc = "", DbDesc = "";
        public readonly Dictionary<string, long> Db = new Dictionary<string, long>();
        public readonly Dictionary<string, long> Tbl = new Dictionary<string, long>();
        public readonly Dictionary<string, long> Pending = new Dictionary<string, long>();

        public bool Has(Field f) { return f.TypeNo == 0 || Type1 == f.TypeNo || Type2 == f.TypeNo; }
        public bool Available(Field f) { return Has(f) && (Db.ContainsKey(f.Key) || Tbl.ContainsKey(f.Key)); }

        public long? Value(Field f)
        {
            long v;
            if (Pending.TryGetValue(f.Key, out v)) return v;
            if (Db.TryGetValue(f.Key, out v)) return v;
            if (Tbl.TryGetValue(f.Key, out v)) return v;
            return null;
        }
        public long? Saved(Field f)
        {
            long v;
            if (Db.TryGetValue(f.Key, out v)) return v;
            if (Tbl.TryGetValue(f.Key, out v)) return v;
            return null;
        }
        public bool Mismatch(Field f)
        {
            long a, b;
            return Db.TryGetValue(f.Key, out a) && Tbl.TryGetValue(f.Key, out b) && a != b;
        }

        // Sinif / irk / meslek MAGIC.Skill sutunundan: orn. 1095 -> Karus (1), 109 = mage usta oncesi meslek, agac 5 (ates)
        public int Nation { get { return Code / 1000; } }
        public int ClassCode { get { return (Code / 10) % 100; } }
        public int Tree { get { return Code % 10; } }
        public int BaseClass // 1 warrior, 2 rogue, 3 mage, 4 priest, 0 diger
        {
            get
            {
                int c = ClassCode;
                if (c >= 1 && c <= 4) return c;
                if (c >= 5 && c <= 12) return (c - 5) / 2 + 1;
                return 0;
            }
        }
        public int Stage // 1 baslangic, 2 meslek, 3 usta
        {
            get { int c = ClassCode; return c == 0 ? 0 : c <= 4 ? 1 : (c % 2 == 1 ? 2 : 3); }
        }
        // Ayni skillin kopyalari (Karus / Elmorad, meslek / usta) ayni anahtari tasir
        public string Family { get { return Code == 0 ? "id" + Id : BaseClass + ":" + (Id % 1000) + ":" + Name.Trim().ToLowerInvariant(); } }
        public string ClassText { get { return SkillModel.ClassName(BaseClass) + " " + SkillModel.StageName(Stage) + " (" + (Nation == 1 ? "Karus" : Nation == 2 ? "Elmorad" : "-") + ")"; } }
        public string TreeText { get { return SkillModel.TreeName(BaseClass, Tree); } }
        public override string ToString() { return Id + "  " + Name; }
    }

    public class SkillModel
    {
        public const string BackupSuffix = "_YEDEK_MYKO";
        public const string TblBackupDir = "_yedek_myko";

        public static readonly List<Field> Fields = new List<Field>
        {
            // ---- genel / maliyet ----
            F("lvl", "Gereken seviye", "Genel", 0, "SkillLevel", "iNeedLevel", "Skilli acmak icin gereken seviye ya da skill puani (agac skillerinde agaca verilen puan)."),
            F("mp", "MP bedeli", "Maliyet", 0, "Msp", "iExhaustMSP", "Skill her kullanildiginda harcanan mana (MP)."),
            F("hp", "HP bedeli", "Maliyet", 0, "HP", "iExhaustHP", "Skill her kullanildiginda harcanan can (HP). Cogu skillde 0."),
            F("succ", "Basari sansi %", "Genel", 0, "SuccessRate", "iPercentSuccess", "Skillin tutma sansi. 100 = her zaman tutar."),
            // ---- zamanlama ----
            F("cast", "Hazirlama suresi", "Zamanlama", 0, "CastTime", "iCastTime", "Skill basildiktan sonra karakterin buyu hazirladigi sure (cast). 0 = aninda. Oyundaki CAST_SURESI ayari bunu ayrica carpar (ok skilleri haric).", 10, "sn"),
            F("cd", "Bekleme suresi (cooldown)", "Zamanlama", 0, "ReCastTime", "iReCastTime", "Ayni skilli tekrar kullanabilmek icin beklenen sure. Kucuk = daha sik kullanilir.", 10, "sn"),
            F("range", "Menzil", "Menzil ve alan", 0, "Range", "iValidDist", "Hedefin en fazla ne kadar uzakta olabilecegi (metre)."),
            // ---- yakin dovus (type 1) ----
            F("t1hit", "Silah hasari %", "Yakin dovus (warrior / rogue hancer)", 1, "Hit", "iPower", "Normal vurusun yuzde kaci kadar vurur. 100 = normal vurus, 150 = 1.5 kati, 200 = 2 kati.", 1, "%"),
            F("t1rate", "Isabet %", "Yakin dovus (warrior / rogue hancer)", 1, "HitRate", "iSuccessRatio", "Vurusun tutma ihtimali. 100 = normal, 200 = iki kat daha kolay tutar.", 1, "%"),
            F("t1add", "Ek hasar", "Yakin dovus (warrior / rogue hancer)", 1, "AddDamage", null, "Vurusa eklenen sabit hasar (sadece sunucuda)."),
            F("t1combo", "Kombo vurus sayisi", "Yakin dovus (warrior / rogue hancer)", 1, "ComboCount", "iNumCombo", "Skillin kac kere vurdugu."),
            F("t1cdmg", "Kombo hasari", "Yakin dovus (warrior / rogue hancer)", 1, "ComboDamage", "iComboDamage", "Her kombo vurusunun hasari."),
            F("t1delay", "Vurus gecikmesi", "Yakin dovus (warrior / rogue hancer)", 1, "Delay", "iDelay", "Skillden sonraki bekleme (100 = normal). Oyun bunu pek kullanmaz."),
            // ---- ok (type 2) ----
            F("t2dmg", "Ok hasari %", "Ok (rogue okculuk)", 2, "AddDamage", "iPower", "Normal ok atisinin yuzde kaci kadar vurur. 100 = normal, 150 = 1.5 kati.", 1, "%"),
            F("t2rate", "Isabet %", "Ok (rogue okculuk)", 2, "HitRate", null, "Okun tutma ihtimali. 100 = normal (sadece sunucuda).", 1, "%"),
            F("t2range", "Menzil artisi %", "Ok (rogue okculuk)", 2, "AddRange", "iAddDist", "Yayin menzilinin yuzde kaci. 100 = normal menzil.", 1, "%"),
            F("t2arrow", "Ok sayisi", "Ok (rogue okculuk)", 2, "NeedArrow", "iNumArrow", "Bir atista harcanan / atilan ok sayisi (multiple shot = 3)."),
            F("t2plus", "Ek ok hasari", "Ok (rogue okculuk)", 2, "AddDamagePlus", "iAddDamage", "Oka eklenen sabit hasar."),
            // ---- buyu hasari (type 3) ----
            F("t3dmg", "Buyu hasari", "Buyu hasari / iyilestirme", 3, "FirstDamage", "iStartDamage", "Skill vurdugunda verilen hasar. Eksi deger yazarsaniz iyilestirme olur (priest heal skilleri eksi gorunur).", 1, "", -1),
            F("t3dot", "Sureli hasar (toplam)", "Buyu hasari / iyilestirme", 3, "TimeDamage", "iDuraDamage", "Zamanla verilen hasar (yanma, zehir...). Eksi = zamanla iyilestirme.", 1, "", -1),
            F("t3end", "Bitis hasari", "Buyu hasari / iyilestirme", 3, "EndDamage", null, "Sure bitince verilen hasar (sadece sunucuda, cogu skillde 0).", 1, "", -1),
            F("t3dur", "Etki suresi", "Buyu hasari / iyilestirme", 3, "Duration", "iDurationTime", "Sureli hasarin / etkinin kac saniye surdugu.", 1, "sn"),
            F("t3rad", "Alan yaricapi", "Menzil ve alan", 3, "Radius", "iRadius", "Alan skillerinde etki alaninin yaricapi (metre). 0 = tek hedef.", 1, "m"),
            F("t3attr", "Element", "Buyu hasari / iyilestirme", 3, "Attribute", "iAttribute", "1 ates, 2 buz, 3 yildirim, 4 buyu, 5 lanet, 6 zehir. Hedefin o elemente direnci hasari dusurur."),
            // ---- buff / debuff (type 4) ----
            F("t4dur", "Buff suresi", "Buff / debuff", 4, "Duration", "iDuration", "Buffun kac saniye surdugu.", 1, "sn"),
            F("t4rad", "Buff alani", "Buff / debuff", 4, "Radius", "iRadius", "Grup bufflarinda etki alani (metre). 0 = tek kisi."),
            F("t4as", "Saldiri hizi %", "Buff / debuff", 4, "AttackSpeed", "iAttackSpeed", "100 = degismez, 120 = %20 hizli vurur, 80 = yavaslatir.", 1, "%"),
            F("t4ms", "Yurume hizi %", "Buff / debuff", 4, "Speed", "iMoveSpeed", "100 = degismez, 150 = %50 hizli kosar (sprint / swift).", 1, "%"),
            F("t4ac", "Savunma (sabit)", "Buff / debuff", 4, "AC", "iAC", "Savunmaya eklenen sabit deger."),
            F("t4acp", "Savunma %", "Buff / debuff", 4, "ACPct", "iACPct", "100 = degismez, 120 = %20 fazla savunma.", 1, "%"),
            F("t4atk", "Saldiri gucu %", "Buff / debuff", 4, "Attack", "iAttack", "100 = degismez, 120 = %20 fazla vurur.", 1, "%"),
            F("t4mat", "Buyu gucu %", "Buff / debuff", 4, "MagicAttack", "iMagicAttack", "100 = degismez.", 1, "%"),
            F("t4hp", "Maks. HP (sabit)", "Buff / debuff", 4, "MaxHP", "iMaxHP", "Can sinirina eklenen sabit deger."),
            F("t4hpp", "Maks. HP %", "Buff / debuff", 4, "MaxHpPct", "iMaxHPPct", "100 = degismez.", 1, "%"),
            F("t4mp", "Maks. MP (sabit)", "Buff / debuff", 4, "MaxMP", "iMaxMP", "Mana sinirina eklenen sabit deger."),
            F("t4mpp", "Maks. MP %", "Buff / debuff", 4, "MaxMpPct", "iMaxMPPct", "100 = degismez.", 1, "%"),
            F("t4hit", "Isabet %", "Buff / debuff", 4, "HitRate", null, "100 = degismez (sadece sunucuda).", 1, "%"),
            F("t4avo", "Kacinma %", "Buff / debuff", 4, "AvoidRate", null, "100 = degismez (sadece sunucuda).", 1, "%"),
            F("t4str", "Guc (STR)", "Buff / debuff", 4, "Str", "iStr", "Eklenen guc puani."),
            F("t4sta", "Dayaniklilik (HP stat)", "Buff / debuff", 4, "Sta", "iSta", "Eklenen dayaniklilik puani."),
            F("t4dex", "Ceviklik (DEX)", "Buff / debuff", 4, "Dex", "iDex", "Eklenen ceviklik puani."),
            F("t4int", "Zeka (INT)", "Buff / debuff", 4, "Intel", "iInt", "Eklenen zeka puani."),
            F("t4cha", "Buyu gucu (MP stat)", "Buff / debuff", 4, "Cha", "iMAP", "Eklenen buyu gucu puani."),
            F("t4fr", "Ates direnci", "Direncler", 4, "FireR", "iFireResist", "Eklenen ates direnci."),
            F("t4cr", "Buz direnci", "Direncler", 4, "ColdR", "iColdResist", "Eklenen buz direnci."),
            F("t4lr", "Yildirim direnci", "Direncler", 4, "LightningR", "iLightningResist", "Eklenen yildirim direnci."),
            F("t4mr", "Buyu direnci", "Direncler", 4, "MagicR", "iMagicResist", "Eklenen buyu direnci."),
            F("t4dr", "Lanet direnci", "Direncler", 4, "DiseaseR", "iDeseaseResist", "Eklenen lanet direnci."),
            F("t4pr", "Zehir direnci", "Direncler", 4, "PoisonR", "iPoisonResist", "Eklenen zehir direnci."),
            F("t4exp", "Tecrube %", "Buff / debuff", 4, "ExpPct", "iExpPct", "100 = normal tecrube, 200 = iki kat.", 1, "%"),
        };

        static Field F(string key, string label, string group, int type, string db, string tbl, string help, double scale = 1, string unit = "", int sign = 1)
        {
            return new Field { Key = key, Label = label, Group = group, TypeNo = type, DbCol = db, TblCol = tbl, Help = help, Scale = scale, Unit = unit, Sign = sign, Names = key == "t3attr" };
        }

        public static Field Get(string key) { return Fields.First(f => f.Key == key); }

        public static string ElementName(int v)
        {
            switch (v) { case 0: return "-"; case 1: return "Ates"; case 2: return "Buz"; case 3: return "Yildirim"; case 4: return "Buyu"; case 5: return "Lanet"; case 6: return "Zehir"; default: return v.ToString(); }
        }
        public static string ClassName(int c)
        {
            switch (c) { case 1: return "Warrior"; case 2: return "Rogue"; case 3: return "Mage"; case 4: return "Priest"; default: return "Ozel"; }
        }
        public static string StageName(int s)
        {
            switch (s) { case 1: return "baslangic"; case 2: return "meslek"; case 3: return "usta"; default: return ""; }
        }
        public static string TreeName(int cls, int tree)
        {
            if (tree == 0) return "Temel";
            if (tree == 8) return "Master";
            string[][] n =
            {
                new[] { "Saldiri", "Savunma", "Ofke" },
                new[] { "Okculuk", "Suikast", "Kesif" },
                new[] { "Ates", "Buz", "Yildirim" },
                new[] { "Iyilestirme", "Destek", "Lanet" },
            };
            if (cls >= 1 && cls <= 4 && tree >= 5 && tree <= 7) return n[cls - 1][tree - 5];
            return "Agac " + tree;
        }
        public static string TypeName(int t)
        {
            switch (t)
            {
                case 1: return "yakin dovus"; case 2: return "ok"; case 3: return "buyu hasari"; case 4: return "buff";
                case 5: return "dirilt / temizle"; case 6: return "donusum"; case 7: return "hedef"; case 8: return "isinlanma"; case 9: return "ozel";
                default: return "";
            }
        }

        // ---------------- veri ----------------
        public string ConnectionString;  // null = veritabani yok
        public string DataDir;           // oyun klasoru\Data, null = yok
        public readonly List<Skill> Skills = new List<Skill>();
        public readonly Dictionary<int, Skill> ById = new Dictionary<int, Skill>();
        public readonly Dictionary<string, List<string>> TblFiles = new Dictionary<string, List<string>>(); // prefix -> dosyalar
        readonly Dictionary<string, TblFile> _tbl = new Dictionary<string, TblFile>(StringComparer.OrdinalIgnoreCase);
        readonly Dictionary<string, Dictionary<string, string>> _dbTypes = new Dictionary<string, Dictionary<string, string>>();
        public string LoadReport = "";

        public static readonly string[] Prefixes = { "Skill_Magic_Main", "Skill_Magic_1", "Skill_Magic_2", "Skill_Magic_3", "Skill_Magic_4" };

        public static string ResolveDataDir(string gameDir)
        {
            if (string.IsNullOrEmpty(gameDir) || !Directory.Exists(gameDir)) return null;
            var d = Path.Combine(gameDir, "Data");
            if (Directory.Exists(d)) return d;
            if (Directory.GetFiles(gameDir, "*.tbl").Length > 0) return gameDir;
            return null;
        }

        public void Load()
        {
            Skills.Clear(); ById.Clear(); TblFiles.Clear(); _tbl.Clear(); _dbTypes.Clear();
            var rep = new List<string>();
            if (ConnectionString != null) { LoadDb(); rep.Add("sunucu veritabani: " + Skills.Count + " skill"); }
            if (DataDir != null) { int n = LoadTbl(); rep.Add("oyun dosyalari: " + n + " skill (" + string.Join(", ", TblFiles.Values.SelectMany(x => x).Select(Path.GetFileName)) + ")"); }
            Skills.Sort((a, b) => a.Id.CompareTo(b.Id));
            LoadReport = string.Join("   |   ", rep);
        }

        SqlConnection Open() { var c = new SqlConnection(ConnectionString); c.Open(); return c; }

        public static string BuildConnection(string server, bool sqlLogin)
        {
            var b = new SqlConnectionStringBuilder { DataSource = server, InitialCatalog = "KN_online", ConnectTimeout = 8 };
            if (sqlLogin) { b.UserID = "knight"; b.Password = "knight"; } else b.IntegratedSecurity = true;
            return b.ConnectionString;
        }

        static long ToLong(object o) { return o == null || o is DBNull ? 0 : Convert.ToInt64(o); }

        void LoadDb()
        {
            using (var c = Open())
            {
                using (var cmd = new SqlCommand("SELECT TABLE_NAME, COLUMN_NAME, DATA_TYPE FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_NAME LIKE 'MAGIC%'", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        Dictionary<string, string> d;
                        string t = r.GetString(0).ToUpperInvariant();
                        if (!_dbTypes.TryGetValue(t, out d)) _dbTypes[t] = d = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
                        d[r.GetString(1)] = r.GetString(2).ToLowerInvariant();
                    }

                var main = Fields.Where(f => f.TypeNo == 0 && f.DbCol != null).ToList();
                string sql = "SELECT MagicNum, EnName, Description, Skill, Type1, Type2, " + string.Join(", ", main.Select(f => "[" + f.DbCol + "]")) + " FROM MAGIC";
                using (var cmd = new SqlCommand(sql, c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var s = new Skill
                        {
                            Id = (int)ToLong(r[0]),
                            Name = r[1] is DBNull ? "" : Convert.ToString(r[1]).Trim(),
                            DbDesc = r[2] is DBNull ? "" : Convert.ToString(r[2]).Trim(),
                            Code = (int)ToLong(r[3]), Type1 = (int)ToLong(r[4]), Type2 = (int)ToLong(r[5])
                        };
                        for (int i = 0; i < main.Count; i++) s.Db[main[i].Key] = ToLong(r[6 + i]);
                        Skills.Add(s); ById[s.Id] = s;
                    }

                for (int t = 1; t <= 4; t++)
                {
                    var fs = Fields.Where(f => f.TypeNo == t && f.DbCol != null).ToList();
                    using (var cmd = new SqlCommand("SELECT iNum, " + string.Join(", ", fs.Select(f => "[" + f.DbCol + "]")) + " FROM MAGIC_TYPE" + t, c))
                    using (var r = cmd.ExecuteReader())
                        while (r.Read())
                        {
                            Skill s;
                            if (!ById.TryGetValue((int)ToLong(r[0]), out s)) continue;
                            if (s.Type1 != t && s.Type2 != t) continue;
                            for (int i = 0; i < fs.Count; i++) s.Db[fs[i].Key] = ToLong(r[1 + i]);
                        }
                }
            }
        }

        static List<string> FindTbl(string dir, string prefix)
        {
            var list = new List<string>();
            foreach (var p in Directory.GetFiles(dir, "*.tbl"))
            {
                var def = TblSchema.Find(Path.GetFileName(p));
                if (def != null && def.Prefix == prefix) list.Add(p);
            }
            list.Sort(StringComparer.OrdinalIgnoreCase);
            return list;
        }

        int LoadTbl()
        {
            int count = 0;
            foreach (var prefix in Prefixes)
            {
                var files = FindTbl(DataDir, prefix);
                if (files.Count == 0) continue;
                TblFiles[prefix] = files;
                var def = TblSchema.Defs.First(d => d.Prefix == prefix);
                // ilk dosyadan oku (birden fazla dil dosyasi varsa hepsine yazilir)
                var t = TblFile.Load(files[0]);
                foreach (var f in files) if (!_tbl.ContainsKey(f)) _tbl[f] = f == files[0] ? t : TblFile.Load(f);
                int type = prefix == "Skill_Magic_Main" ? 0 : prefix[prefix.Length - 1] - '0';
                var fs = Fields.Where(f => f.TypeNo == type && f.TblCol != null).Select(f => new { F = f, I = Array.IndexOf(def.Names, f.TblCol) }).Where(x => x.I >= 0 && x.I < t.Types.Length).ToList();
                int iName = Array.IndexOf(def.Names, "szEngName"), iDesc = Array.IndexOf(def.Names, "szDesc"), iT1 = Array.IndexOf(def.Names, "dw1stTableType"), iT2 = Array.IndexOf(def.Names, "dw2ndTableType"), iNameLocal = Array.IndexOf(def.Names, "szName");
                foreach (var row in t.Rows)
                {
                    int id = (int)Convert.ToInt64(row[0]);
                    Skill s;
                    if (!ById.TryGetValue(id, out s))
                    {
                        if (type != 0) continue;
                        s = new Skill { Id = id };
                        if (iT1 >= 0) s.Type1 = Convert.ToInt32(row[iT1]);
                        if (iT2 >= 0) s.Type2 = Convert.ToInt32(row[iT2]);
                        s.Code = id / 100; // veritabani yoksa sinif kodunu numaradan tahmin et (orn. 109509 -> 1095)
                        Skills.Add(s); ById[id] = s;
                    }
                    if (type == 0)
                    {
                        count++;
                        if (string.IsNullOrEmpty(s.Name) || s.Name.Contains("?"))
                        {
                            string n = iName >= 0 ? Convert.ToString(row[iName]).Trim() : "";
                            if (n.Length == 0 && iNameLocal >= 0) n = Convert.ToString(row[iNameLocal]).Trim();
                            if (n.Length > 0) s.Name = n;
                        }
                        if (iDesc >= 0) s.Desc = Convert.ToString(row[iDesc]).Trim();
                    }
                    else if (s.Type1 != type && s.Type2 != type) continue;
                    foreach (var x in fs) s.Tbl[x.F.Key] = Convert.ToInt64(row[x.I]);
                }
            }
            return count;
        }

        // ---------------- kontrol ----------------
        public string Check(Field f, long raw)
        {
            if (f.DbCol != null && ConnectionString != null)
            {
                Dictionary<string, string> d; string ty;
                if (_dbTypes.TryGetValue(f.DbTable, out d) && d.TryGetValue(f.DbCol, out ty))
                {
                    if (ty == "tinyint" && (raw < 0 || raw > 255)) return f.Label + ": 0 ile " + f.ShowText(255) + " arasinda olmali";
                    if (ty == "smallint" && (raw < short.MinValue || raw > short.MaxValue)) return f.Label + ": " + f.ShowText(short.MinValue) + " ile " + f.ShowText(short.MaxValue) + " arasinda olmali";
                }
            }
            if (f.TblCol != null && TblFiles.ContainsKey(f.TblPrefix))
            {
                var file = TblFiles[f.TblPrefix][0];
                var def = TblSchema.Defs.First(d => d.Prefix == f.TblPrefix);
                int i = Array.IndexOf(def.Names, f.TblCol);
                string why;
                if (i >= 0 && i < _tbl[file].Types.Length && !TblFile.InRange(_tbl[file].Types[i], raw, out why))
                    return f.Label + ": oyun dosyasinda " + why + " olabilir";
            }
            return null;
        }

        public IEnumerable<Skill> Changed { get { return Skills.Where(s => s.Pending.Count > 0); } }

        // ---------------- kayit ----------------
        // Ilk kayitta: veritabaninda MAGIC_YEDEK_MYKO vb. tablolar, Data\_yedek_myko klasorunde .tbl kopyalari olusur.
        public string Save()
        {
            var changed = Changed.ToList();
            if (changed.Count == 0) return "Degisiklik yok.";
            int nDb = 0, nTbl = 0;

            if (ConnectionString != null)
            {
                using (var c = Open())
                {
                    using (var tr = c.BeginTransaction())
                    {
                        foreach (var t in new[] { "MAGIC", "MAGIC_TYPE1", "MAGIC_TYPE2", "MAGIC_TYPE3", "MAGIC_TYPE4" })
                            using (var cmd = new SqlCommand("IF OBJECT_ID('" + t + BackupSuffix + "') IS NULL SELECT * INTO [" + t + BackupSuffix + "] FROM [" + t + "]", c, tr))
                                cmd.ExecuteNonQuery();
                        foreach (var s in changed)
                            foreach (var kv in s.Pending)
                            {
                                var f = Get(kv.Key);
                                if (f.DbCol == null || !s.Db.ContainsKey(f.Key)) continue;
                                using (var cmd = new SqlCommand("UPDATE [" + f.DbTable + "] SET [" + f.DbCol + "] = @v WHERE [" + f.DbKey + "] = @id", c, tr))
                                {
                                    cmd.Parameters.AddWithValue("@v", kv.Value);
                                    cmd.Parameters.AddWithValue("@id", s.Id);
                                    nDb += cmd.ExecuteNonQuery();
                                }
                            }
                        tr.Commit();
                    }
                }
            }

            if (DataDir != null)
            {
                var touched = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                foreach (var prefix in TblFiles.Keys)
                {
                    var def = TblSchema.Defs.First(d => d.Prefix == prefix);
                    foreach (var file in TblFiles[prefix])
                    {
                        var t = _tbl[file];
                        var index = new Dictionary<int, object[]>();
                        foreach (var row in t.Rows) index[(int)Convert.ToInt64(row[0])] = row;
                        foreach (var s in changed)
                        {
                            object[] row;
                            if (!index.TryGetValue(s.Id, out row)) continue;
                            foreach (var kv in s.Pending)
                            {
                                var f = Get(kv.Key);
                                if (f.TblCol == null || f.TblPrefix != prefix || !s.Tbl.ContainsKey(f.Key)) continue;
                                int i = Array.IndexOf(def.Names, f.TblCol);
                                if (i < 0 || i >= row.Length) continue;
                                row[i] = t.Types[i] == 6 ? (object)kv.Value : (object)(int)kv.Value;
                                touched.Add(file);
                                nTbl++;
                            }
                        }
                    }
                }
                foreach (var file in touched)
                {
                    var bdir = Path.Combine(Path.GetDirectoryName(file), TblBackupDir);
                    Directory.CreateDirectory(bdir);
                    var bfile = Path.Combine(bdir, Path.GetFileName(file));
                    if (!File.Exists(bfile)) File.Copy(file, bfile);
                    var tmp = file + ".yeni";
                    File.WriteAllBytes(tmp, _tbl[file].Encode());
                    File.Copy(tmp, file, true);
                    File.Delete(tmp);
                }
            }

            foreach (var s in changed)
            {
                foreach (var kv in s.Pending)
                {
                    if (s.Db.ContainsKey(kv.Key) && ConnectionString != null) s.Db[kv.Key] = kv.Value;
                    if (s.Tbl.ContainsKey(kv.Key) && DataDir != null) s.Tbl[kv.Key] = kv.Value;
                }
                s.Pending.Clear();
            }
            return changed.Count + " skill kaydedildi (sunucu: " + nDb + " deger, oyun dosyasi: " + nTbl + " deger).";
        }

        // Secilen skillleri (ids == null ise hepsini) ilk kayittan onceki haline dondurur ve hemen yazar.
        public string RestoreOriginal(ICollection<int> ids)
        {
            var parts = new List<string>();
            if (ConnectionString != null)
            {
                using (var c = Open())
                using (var tr = c.BeginTransaction())
                {
                    int rows = 0; bool any = false;
                    for (int t = 0; t <= 4; t++)
                    {
                        string table = t == 0 ? "MAGIC" : "MAGIC_TYPE" + t, key = t == 0 ? "MagicNum" : "iNum";
                        using (var chk = new SqlCommand("SELECT OBJECT_ID('" + table + BackupSuffix + "')", c, tr))
                            if (chk.ExecuteScalar() is DBNull) continue;
                        any = true;
                        var cols = Fields.Where(f => f.TypeNo == t && f.DbCol != null).Select(f => f.DbCol).Distinct().ToList();
                        string sql = "UPDATE a SET " + string.Join(", ", cols.Select(x => "a.[" + x + "] = b.[" + x + "]")) +
                            " FROM [" + table + "] a JOIN [" + table + BackupSuffix + "] b ON a.[" + key + "] = b.[" + key + "]";
                        if (ids != null) sql += " WHERE a.[" + key + "] IN (" + (ids.Count == 0 ? "-1" : string.Join(",", ids)) + ")";
                        using (var cmd = new SqlCommand(sql, c, tr)) rows += cmd.ExecuteNonQuery();
                    }
                    tr.Commit();
                    parts.Add(any ? "sunucu: " + rows + " satir geri alindi" : "sunucuda yedek yok (hic kaydedilmemis, zaten orijinal)");
                }
            }
            if (DataDir != null)
            {
                int files = 0;
                var set = ids == null ? null : new HashSet<int>(ids);
                foreach (var prefix in TblFiles.Keys)
                    foreach (var file in TblFiles[prefix])
                    {
                        var bfile = Path.Combine(Path.GetDirectoryName(file), TblBackupDir, Path.GetFileName(file));
                        if (!File.Exists(bfile)) continue;
                        if (set == null) { File.Copy(bfile, file, true); files++; continue; }
                        var orig = TblFile.Load(bfile);
                        var cur = TblFile.Load(file);
                        if (orig.Types.Length != cur.Types.Length) continue;
                        var o = new Dictionary<int, object[]>();
                        foreach (var r in orig.Rows) o[(int)Convert.ToInt64(r[0])] = r;
                        for (int k = 0; k < cur.Rows.Count; k++)
                        {
                            int id = (int)Convert.ToInt64(cur.Rows[k][0]);
                            object[] or;
                            if (!set.Contains(id) || !o.TryGetValue(id, out or)) continue;
                            for (int j = 0; j < or.Length; j++) if (cur.Types[j] != 7) cur.Rows[k][j] = or[j];
                        }
                        File.WriteAllBytes(file + ".yeni", cur.Encode());
                        File.Copy(file + ".yeni", file, true);
                        File.Delete(file + ".yeni");
                        files++;
                    }
                parts.Add(files > 0 ? "oyun dosyalari: " + files + " dosya geri alindi" : "oyun dosyalarinin yedegi yok (zaten orijinal)");
            }
            return string.Join(", ", parts);
        }
    }
}
