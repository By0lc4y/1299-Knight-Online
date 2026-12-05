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
        public bool Names;                 // deger yerine ad goster (element / animasyon)
        public bool Anim;                  // deger = karakter animasyonu numarasi (e_Ani)
        public string ExtraTable, ExtraKey; // MAGIC disi myko tablosu (or. MYKO_SKILL_GECIKME)
        public string[] Choices;           // secmeli deger (0, 1, ...) -> ad
        public bool Extra { get { return ExtraTable != null; } }
        public string DbTable { get { return Extra ? ExtraTable : TypeNo == 0 ? "MAGIC" : "MAGIC_TYPE" + TypeNo; } }
        public string DbKey { get { return Extra ? ExtraKey : TypeNo == 0 ? "MagicNum" : "iNum"; } }
        public string TblPrefix { get { return TypeNo == 0 ? "Skill_Magic_Main" : "Skill_Magic_" + TypeNo; } }
        public double Show(long raw) { return raw * Sign / Scale; }
        public long Raw(double shown) { return (long)Math.Round(shown * Scale) * Sign; }
        public string ShowText(long raw)
        {
            if (Names || Choices != null) return SkillModel.NameOf(this, (int)raw);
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
            // ---- animasyon (karakter) ----
            new Field { Key = "anim1", Label = "Hazirlama animasyonu", Group = "Karakter animasyonu", TypeNo = 0, TblCol = "iSelfAnimID1", Names = true, Anim = true,
                Help = "Skill hazirlanirken (cast) karakterin oynadigi hareket. 'yok' = hareketsiz (aninda) skill: bu skiller hazirlama beklemez." },
            new Field { Key = "animmod", Label = "Animasyon modu", Group = "Karakter animasyonu", TypeNo = 0, DbCol = "nMod", ExtraTable = "MYKO_SKILL_ANIM", ExtraKey = "nSkill",
                Choices = new[] { "Otomatik (sureye gore)", "Sure 0 da olsa animasyon" },
                Help = "Hazirlama suresi ile animasyonu birbirinden ayirir. 'Otomatik' = oyunun eski davranisi: hazirlama suresi 0 olunca hazirlama animasyonu hic oynamaz (or. mage 42 Fire Blade'de sadece kilic sallar). 'Sure 0 da olsa animasyon' = hazirlama suresi 0 iken de hazirlama animasyonu kendi hizinda oynar, hasar beklemeden gider; yani sureyi degistirmek skillin gorunusunu DEGISTIRMEZ. Hazirlama suresini 0 yaptiginizda editor bunu kendisi secer. Oyuna yeni KnightOnLine.exe ve sunucuyu yeniden baslatma (ya da +ayar_yenile) ile gecer." },
            new Field { Key = "animhiz", Label = "Animasyon hizi", Group = "Karakter animasyonu", TypeNo = 0, DbCol = "nYuzde", ExtraTable = "MYKO_SKILL_ANIMHIZ", ExtraKey = "nSkill", Unit = "%",
                Help = "Skillin karakter animasyonunun hizi, hazirlama suresinden AYRI. 100 = normal, 150 = 1.5 kat hizli, 50 = yarisi kadar yavas (10 - 500). Hazirlama animasyonu, birakma animasyonu ve yakin dovus kombo hareketlerine uygulanir. Hazirlama suresi (cast) yine skillin karakterden ne zaman cikacagini belirler: animasyon erken biterse skill cikana kadar son karede bekler. 0 = meslek ayari ('Meslek bekleme / animasyon hizi' dugmesi); o da 0 ise eski davranis (hazirlama animasyonu hazirlama suresine yayilir). Yeni KnightOnLine.exe ve sunucu yeniden baslatma (ya da +ayar_yenile) gerekir." },
            new Field { Key = "animsure", Label = "Animasyon suresi", Group = "Karakter animasyonu", TypeNo = 0, DbCol = "nMs", ExtraTable = "MYKO_SKILL_ANIMSURE", ExtraKey = "nSkill", Scale = 1000, Unit = "sn",
                Help = "Skillin TOPLAM karakter animasyonu suresi (hazirlama + birakma), hazirlama suresinden AYRI. Ornek: okcu skillerinde hazirlama 0.9 sn (ok 0.9 sn'de cikar), animasyon suresi 1.1 sn: ok ciktiktan sonra kalan 0.2 sn'de birakma animasyonu biter. Animasyon bitmeden yeni skill cikmaz; R / W / S ile kesilirse hemen cikar. 0 = kapali (eski davranis / animasyon hizi alani). 0.05 - 10 sn. Yeni KnightOnLine.exe ve sunucu yeniden baslatma (ya da +ayar_yenile) gerekir." },
            new Field { Key = "anim2", Label = "Birakma animasyonu", Group = "Karakter animasyonu", TypeNo = 0, TblCol = "iSelfAnimID2", Names = true, Anim = true,
                Help = "Skill ciktigi anda oynayan hareket. Bu hareket bitmeden sonraki skill cikmaz (R / W / S ile kesilebilir)." },
            new Field { Key = "t1act1", Label = "Kombo hareketi 1", Group = "Karakter animasyonu", TypeNo = 1, TblCol = "iAct1", Names = true, Anim = true, Help = "Yakin dovus skillinin 1. vurus hareketi." },
            new Field { Key = "t1act2", Label = "Kombo hareketi 2", Group = "Karakter animasyonu", TypeNo = 1, TblCol = "iAct2", Names = true, Anim = true, Help = "2. vurus hareketi (kombo vurus sayisi 2 ve ustuyse)." },
            new Field { Key = "t1act3", Label = "Kombo hareketi 3", Group = "Karakter animasyonu", TypeNo = 1, TblCol = "iAct3", Names = true, Anim = true, Help = "3. vurus hareketi (kombo vurus sayisi 3 ise)." },
            F("range", "Menzil", "Menzil ve alan", 0, "Range", "iValidDist", "Hedefin en fazla ne kadar uzakta olabilecegi (metre)."),
            // ---- yakin dovus (type 1) ----
            F("t1hit", "Silah hasari %", "Yakin dovus (warrior / rogue hancer)", 1, "Hit", "iPower", "Normal vurusun yuzde kaci kadar vurur. 100 = normal vurus, 150 = 1.5 kati, 200 = 2 kati.", 1, "%"),
            F("t1rate", "Isabet %", "Yakin dovus (warrior / rogue hancer)", 1, "HitRate", "iSuccessRatio", "Vurusun tutma ihtimali. 100 = normal, 200 = iki kat daha kolay tutar.", 1, "%"),
            F("t1add", "Ek hasar", "Yakin dovus (warrior / rogue hancer)", 1, "AddDamage", null, "Vurusa eklenen sabit hasar (sadece sunucuda)."),
            F("t1combo", "Kombo vurus sayisi", "Yakin dovus (warrior / rogue hancer)", 1, "ComboCount", "iNumCombo", "Skillin kac kere vurdugu."),
            F("t1cdmg", "Kombo hasari", "Yakin dovus (warrior / rogue hancer)", 1, "ComboDamage", "iComboDamage", "Her kombo vurusunun hasari."),
            new Field { Key = "gecikme", Label = "Kombo suresi", Group = "Kombo suresi (her skill)", TypeNo = 0, DbCol = "nGecikme", ExtraTable = "MYKO_SKILL_GECIKME", ExtraKey = "nSkill", Scale = 1000, Unit = "sn",
                Help = "Bir onceki skilden sonra bu skill en erken kac saniyede kullanilir (ok skilleri dahil: okun ne siklikla atilacagi). Erken basilirsa 'Skill failed'. Yakin dovusta: R / W / S ya da yere sol tik animasyonu keser (kombo), erken basilirsa animasyon 0.2 sn sonra kesilir. 0 = meslek kombo suresi (alttaki 'Meslek / R kombo sureleri' dugmesi); o da 0 ise yakin dovusta 0.8 sn, digerlerinde sinir yok. Sunucu yeniden baslayinca (ya da +ayar_yenile) gecerli olur." },
            new Field { Key = "bekleme", Label = "Gorunmez bekleme", Group = "Kombo suresi (her skill)", TypeNo = 0, DbCol = "nMs", ExtraTable = "MYKO_SKILL_BEKLEME", ExtraKey = "nSkill", Scale = 1000, Unit = "sn",
                Help = "Bu skill karakterden ciktiktan sonra HICBIR skill bu sure dolmadan cikmaz (sessizce bekler, 'Skill failed' yazmaz; tusa basili tutarsaniz sure bitince cikar). Buyu / ok skillerinde oyunun eski 0.3 sn (ok 0.1 sn) beklemesinin yerine gecer ve o sure normal vurus da yapilmaz. -1 = varsayilan: meslek ayari ('Meslek bekleme / animasyon hizi' dugmesi); o da yoksa eski davranis (buyulerde denge editorundeki 'Buyu ciktiktan sonra kisa bekleme', yakin dovusta yok). 0 = HIC bekleme yok (animasyon bitince hemen sonraki skill). Kombo suresinden farki: kombo suresi bu skilin ONCEKI skilden ne kadar sonra kullanilabilecegidir, gorunmez bekleme ise bu skilden SONRAKI her skilin beklemesidir." },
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

        public static string NameOf(Field f, int v)
        {
            if (f.Choices != null) return v >= 0 && v < f.Choices.Length ? f.Choices[v] : v.ToString();
            return f.Anim ? AnimName(v) : ElementName(v);
        }

        // Karakter animasyonlari (istemci GameDef.h e_Ani)
        public static readonly Dictionary<int, string> AnimNames = BuildAnimNames();
        static Dictionary<int, string> BuildAnimNames()
        {
            var d = new Dictionary<int, string>();
            string[] basic = { "Nefes (durus)", "Yurume", "Kosma", "Geri yurume", "Darbe 0", "Darbe 1", "Darbe 2", "Savunma", "Olum", "Olum (yere)", "Olum (yuvarlan)", "Oturma", "Oturma nefes", "Kalkma", "Yururken silahla vurus", "Yururken yumruk" };
            for (int i = 0; i < basic.Length; i++) d[i] = basic[i];
            for (int i = 0; i < 5; i++) { d[16 + i * 2] = "Buyu " + i + " hazirlama"; d[17 + i * 2] = "Buyu " + i + " birakma"; }
            d[26] = "Ok atma hazirlama"; d[27] = "Ok atma birakma"; d[28] = "Arbalet hazirlama"; d[29] = "Arbalet birakma"; d[30] = "Mizrak atma hazirlama"; d[31] = "Mizrak atma birakma";
            string[] w = { "Kilic", "Hancer", "Cift el", "Iki el kilic", "Topuz", "Iki el topuz / balta", "Balta", "Mizrak", "Teber", "Yumruk" };
            for (int i = 0; i < w.Length; i++)
            {
                int b = 32 + i * 6;
                d[b] = w[i] + " nefes A"; d[b + 1] = w[i] + " vurus A0"; d[b + 2] = w[i] + " vurus A1";
                d[b + 3] = w[i] + " nefes B"; d[b + 4] = w[i] + " vurus B0"; d[b + 5] = w[i] + " vurus B1";
            }
            d[92] = "Yay nefes"; d[93] = "Arbalet nefes"; d[94] = "Firlatici nefes"; d[95] = "Yay nefes B"; d[96] = "Yay vurus B0"; d[97] = "Yay vurus B1";
            d[98] = "Kalkan nefes A"; d[99] = "Kalkan vurus A0"; d[100] = "Kalkan vurus A1"; d[101] = "Kalkan nefes B"; d[102] = "Kalkan vurus B0"; d[103] = "Kalkan vurus B1";
            for (int i = 0; i < 3; i++) d[104 + i] = "Selam " + i;
            for (int i = 0; i < 5; i++) d[107 + i] = "Savas cigligi " + i;
            string[] sk = { "Balta", "Balta", "Balta", "Balta", "Hancer", "Hancer", "Cift el", "Cift el", "Topuz", "Topuz", "Topuz", "Topuz", "Teber", "Teber", "Mizrak", "Mizrak", "Kilic", "Kilic", "Kilic", "Kilic", "Iki el balta", "Iki el balta", "Iki el kilic", "Iki el kilic" };
            int[] no = { 0, 1, 2, 3, 0, 1, 0, 1, 0, 1, 2, 3, 0, 1, 0, 1, 0, 1, 2, 3, 0, 1, 0, 1 };
            for (int i = 0; i < sk.Length; i++) d[112 + i] = "Skill hareketi: " + sk[i] + " " + no[i];
            return d;
        }
        public static string AnimName(int v)
        {
            string n;
            if (v < 0) return "yok";
            return AnimNames.TryGetValue(v, out n) ? v + " " + n : v.ToString();
        }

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

                var main = Fields.Where(f => f.TypeNo == 0 && f.DbCol != null && !f.Extra).ToList();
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

                // myko: skill arasi gizli bekleme (0 = genel ayar). nSkill 0 satiri = genel bekleme.
                using (var cmd = new SqlCommand(DelayTableSql, c)) cmd.ExecuteNonQuery();
                foreach (var s in Skills) s.Db["gecikme"] = 0;
                GlobalDelayMs = DefaultDelayMs;
                KomboOzelMs = new int[6];
                using (var cmd = new SqlCommand("SELECT nSkill, nGecikme FROM MYKO_SKILL_GECIKME", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        int id = (int)ToLong(r[0]); long ms = ToLong(r[1]);
                        Skill s;
                        if (id == 0) GlobalDelayMs = (int)ms;
                        else if (id >= 1 && id <= 5) KomboOzelMs[id] = (int)ms;
                        else if (ById.TryGetValue(id, out s)) s.Db["gecikme"] = ms;
                    }

                // myko: gorunmez bekleme (ms) ve animasyon hizi (%). nSkill 1..4 = meslek ayari.
                MeslekBeklemeMs = new[] { -1, -1, -1, -1, -1 }; MeslekAnimHiz = new int[5];
                foreach (var tb in new[] { new { T = "MYKO_SKILL_BEKLEME", C = "nMs", K = "bekleme" }, new { T = "MYKO_SKILL_ANIMHIZ", C = "nYuzde", K = "animhiz" }, new { T = "MYKO_SKILL_ANIMSURE", C = "nMs", K = "animsure" } })
                {
                    using (var cmd = new SqlCommand(TekDegerTabloSql(tb.T, tb.C), c)) cmd.ExecuteNonQuery();
                    foreach (var s in Skills) s.Db[tb.K] = tb.K == "bekleme" ? -1000 : 0;
                    using (var cmd = new SqlCommand("SELECT nSkill, " + tb.C + " FROM " + tb.T, c))
                    using (var r = cmd.ExecuteReader())
                        while (r.Read())
                        {
                            int id = (int)ToLong(r[0]); long v = ToLong(r[1]);
                            Skill s;
                            if (id >= 1 && id <= 4) { if (tb.K == "bekleme") MeslekBeklemeMs[id] = (int)v; else if (tb.K == "animhiz") MeslekAnimHiz[id] = (int)v; }
                            else if (ById.TryGetValue(id, out s)) s.Db[tb.K] = v;
                        }
                }

                // myko: skill animasyon modu (0 = otomatik). Sunucu da acilirken bu tabloyu olusturur.
                using (var cmd = new SqlCommand(AnimTableSql, c)) cmd.ExecuteNonQuery();
                foreach (var s in Skills) s.Db["animmod"] = 0;
                using (var cmd = new SqlCommand("SELECT nSkill, nMod FROM MYKO_SKILL_ANIM", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        Skill s;
                        if (ById.TryGetValue((int)ToLong(r[0]), out s)) s.Db["animmod"] = ToLong(r[1]);
                    }

                for (int t = 1; t <= 4; t++)
                {
                    var fs = Fields.Where(f => f.TypeNo == t && f.DbCol != null && !f.Extra).ToList();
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

        public const int DefaultDelayMs = 1000;
        public int GlobalDelayMs = DefaultDelayMs;
        // MYKO_SKILL_GECIKME ozel satirlari: 1 warrior, 2 rogue, 3 mage, 4 priest meslek kombo suresi, 5 duz vurus (R)
        public static readonly string[] KomboOzelAdlari = { "", "Warrior (meslek kombo suresi)", "Rogue (meslek kombo suresi)", "Mage (meslek kombo suresi)", "Priest (meslek kombo suresi)", "Duz vurus (R) -> skill" };
        public int[] KomboOzelMs = new int[6];

        public string SaveKomboOzel(int[] ms)
        {
            if (ConnectionString == null) return "Bunun icin veritabanina baglanin.";
            using (var c = Open())
            {
                using (var cmd = new SqlCommand(DelayTableSql, c)) cmd.ExecuteNonQuery();
                for (int i = 1; i <= 5; i++)
                {
                    int v = Math.Max(0, Math.Min(10000, ms[i]));
                    using (var cmd = new SqlCommand("DELETE FROM MYKO_SKILL_GECIKME WHERE nSkill = @k; IF @v > 0 INSERT INTO MYKO_SKILL_GECIKME (nSkill, nGecikme) VALUES (@k, @v)", c))
                    {
                        cmd.Parameters.AddWithValue("@k", i);
                        cmd.Parameters.AddWithValue("@v", v);
                        cmd.ExecuteNonQuery();
                    }
                    KomboOzelMs[i] = v;
                }
            }
            return "Meslek / R kombo sureleri kaydedildi. Sunucuyu yeniden baslatin (ya da oyunda +ayar_yenile), sonra oyuna yeniden girin.";
        }
        // Meslek ayarlari (satir 1..4): skillde 0 yazanlar icin gorunmez bekleme (ms) ve animasyon hizi (%)
        public int[] MeslekBeklemeMs = { -1, -1, -1, -1, -1 }, MeslekAnimHiz = new int[5];
        static string TekDegerTabloSql(string t, string col) { return "IF OBJECT_ID('dbo." + t + "', 'U') IS NULL CREATE TABLE dbo." + t + " (nSkill int NOT NULL PRIMARY KEY, " + col + " int NOT NULL)"; }

        public string SaveMeslekBeklemeAnim(int[] ms, int[] yuzde)
        {
            if (ConnectionString == null) return "Bunun icin veritabanina baglanin.";
            using (var c = Open())
            {
                foreach (var tb in new[] { new { T = "MYKO_SKILL_BEKLEME", C = "nMs", V = ms, En = 0, Cok = 10000 }, new { T = "MYKO_SKILL_ANIMHIZ", C = "nYuzde", V = yuzde, En = 10, Cok = 500 } })
                {
                    using (var cmd = new SqlCommand(TekDegerTabloSql(tb.T, tb.C), c)) cmd.ExecuteNonQuery();
                    for (int i = 1; i <= 4; i++)
                    {
                        bool bek = tb.T == "MYKO_SKILL_BEKLEME";
                        // bekleme: -1 = varsayilan (satir yok), 0 = hic bekleme yok
                        int v = bek ? (tb.V[i] < 0 ? -1 : Math.Min(tb.Cok, tb.V[i])) : (tb.V[i] <= 0 ? 0 : Math.Max(tb.En, Math.Min(tb.Cok, tb.V[i])));
                        using (var cmd = new SqlCommand("DELETE FROM " + tb.T + " WHERE nSkill = @k; IF @v " + (bek ? ">=" : ">") + " 0 INSERT INTO " + tb.T + " (nSkill, " + tb.C + ") VALUES (@k, @v)", c))
                        {
                            cmd.Parameters.AddWithValue("@k", i);
                            cmd.Parameters.AddWithValue("@v", v);
                            cmd.ExecuteNonQuery();
                        }
                        if (tb.T == "MYKO_SKILL_BEKLEME") MeslekBeklemeMs[i] = v; else MeslekAnimHiz[i] = v;
                    }
                }
            }
            return "Meslek gorunmez bekleme / animasyon hizi kaydedildi. Sunucuyu yeniden baslatin (ya da oyunda +ayar_yenile), sonra oyuna yeniden girin.";
        }
        const string AnimTableSql = "IF OBJECT_ID('dbo.MYKO_SKILL_ANIM', 'U') IS NULL CREATE TABLE dbo.MYKO_SKILL_ANIM (nSkill int NOT NULL PRIMARY KEY, nMod int NOT NULL)";
        const string DelayTableSql = "IF OBJECT_ID('dbo.MYKO_SKILL_GECIKME', 'U') IS NULL CREATE TABLE dbo.MYKO_SKILL_GECIKME (nSkill int NOT NULL PRIMARY KEY, nGecikme int NOT NULL)";

        // Genel skill arasi bekleme (ms), hemen yazar.
        public string SaveGlobalDelay(int ms)
        {
            if (ConnectionString == null) return "Bunun icin veritabanina baglanin.";
            if (ms < 0 || ms > 10000) return "Genel bekleme 0 ile 10 sn arasinda olmali.";
            using (var c = Open())
            {
                using (var cmd = new SqlCommand(DelayTableSql, c)) cmd.ExecuteNonQuery();
                using (var cmd = new SqlCommand("DELETE FROM MYKO_SKILL_GECIKME WHERE nSkill = 0; INSERT INTO MYKO_SKILL_GECIKME (nSkill, nGecikme) VALUES (0, @v)", c))
                {
                    cmd.Parameters.AddWithValue("@v", ms);
                    cmd.ExecuteNonQuery();
                }
            }
            GlobalDelayMs = ms;
            return "Genel skill arasi bekleme " + (ms / 1000.0).ToString("0.0") + " sn olarak kaydedildi. Sunucuyu yeniden baslatin (ya da oyunda +ayar_yenile).";
        }

        // ---------------- kontrol ----------------
        public string Check(Field f, long raw)
        {
            if (f.Choices != null && (raw < 0 || raw >= f.Choices.Length)) return f.Label + ": gecersiz secim";
            if (f.Key == "animhiz" && raw != 0 && (raw < 10 || raw > 500)) return f.Label + ": 0 (varsayilan) ya da 10 ile 500 arasinda olmali";
            if (f.Key == "bekleme") { if (raw != -1000 && (raw < 0 || raw > 10000)) return f.Label + ": -1 (varsayilan), 0 (hic bekleme yok) ya da 10 sn'ye kadar olmali"; }
            else if (f.Key == "animsure") { if (raw != 0 && (raw < 50 || raw > 10000)) return f.Label + ": 0 (kapali) ya da 0.05 ile 10 sn arasinda olmali"; }
            else if (f.Extra && f.Choices == null && f.Key != "animhiz" && (raw < 0 || raw > 10000)) return f.Label + ": 0 ile 10 sn arasinda olmali";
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
                                if (f.Extra)
                                {
                                    // 0 = genel ayar: satir silinir (gorunmez beklemede -1 = varsayilan, 0 = hic bekleme)
                                    using (var cmd = new SqlCommand("DELETE FROM [" + f.DbTable + "] WHERE [" + f.DbKey + "] = @id" + ((f.Key == "bekleme" ? kv.Value >= 0 : kv.Value > 0) ? "; INSERT INTO [" + f.DbTable + "] ([" + f.DbKey + "], [" + f.DbCol + "]) VALUES (@id, @v)" : ""), c, tr))
                                    {
                                        cmd.Parameters.AddWithValue("@v", kv.Value);
                                        cmd.Parameters.AddWithValue("@id", s.Id);
                                        cmd.ExecuteNonQuery();
                                        nDb++;
                                    }
                                    continue;
                                }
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
                        var cols = Fields.Where(f => f.TypeNo == t && f.DbCol != null && !f.Extra).Select(f => f.DbCol).Distinct().ToList();
                        string sql = "UPDATE a SET " + string.Join(", ", cols.Select(x => "a.[" + x + "] = b.[" + x + "]")) +
                            " FROM [" + table + "] a JOIN [" + table + BackupSuffix + "] b ON a.[" + key + "] = b.[" + key + "]";
                        if (ids != null) sql += " WHERE a.[" + key + "] IN (" + (ids.Count == 0 ? "-1" : string.Join(",", ids)) + ")";
                        using (var cmd = new SqlCommand(sql, c, tr)) rows += cmd.ExecuteNonQuery();
                    }
                    // skill arasi bekleme: secili skillerde ozel sure silinir (genel sureye doner).
                    // TUM skillerde tablo tamamen bosaltilir: genel sure 1 sn'ye, okcu Multiple Shot / Arrow Shower
                    // 0.3 sn'ye doner (sunucu bir sonraki acilista varsayilanlari yeniden yazar).
                    using (var cmd = new SqlCommand("IF OBJECT_ID('dbo.MYKO_SKILL_GECIKME', 'U') IS NOT NULL DELETE FROM MYKO_SKILL_GECIKME" +
                        (ids != null ? " WHERE nSkill > 0 AND nSkill IN (" + (ids.Count == 0 ? "-1" : string.Join(",", ids)) + ")" : ""), c, tr))
                        rows += cmd.ExecuteNonQuery();
                    // gorunmez bekleme / animasyon hizi: secili skillerde silinir; TUM skillerde meslek ayarlari da silinir
                    foreach (var t2 in new[] { "MYKO_SKILL_BEKLEME", "MYKO_SKILL_ANIMHIZ", "MYKO_SKILL_ANIMSURE" })
                        using (var cmd = new SqlCommand("IF OBJECT_ID('dbo." + t2 + "', 'U') IS NOT NULL DELETE FROM " + t2 +
                            (ids != null ? " WHERE nSkill > 4 AND nSkill IN (" + (ids.Count == 0 ? "-1" : string.Join(",", ids)) + ")" : ""), c, tr))
                            rows += cmd.ExecuteNonQuery();
                    // animasyon modu: otomatige doner
                    using (var cmd = new SqlCommand("IF OBJECT_ID('dbo.MYKO_SKILL_ANIM', 'U') IS NOT NULL DELETE FROM MYKO_SKILL_ANIM" +
                        (ids != null ? " WHERE nSkill IN (" + (ids.Count == 0 ? "-1" : string.Join(",", ids)) + ")" : ""), c, tr))
                        rows += cmd.ExecuteNonQuery();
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
