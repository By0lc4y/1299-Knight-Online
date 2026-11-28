// TBL editorunde sutunlarin anlasilir Turkce adlari ve teknik (genelde dokunulmayan) sutunlar.
using System;
using System.Collections.Generic;

namespace KOEditor
{
    public static class TblLabels
    {
        // Alan adi -> Turkce baslik. Birimler parantez icinde.
        static readonly Dictionary<string, string> Common = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
        {
            { "dwID", "No" },
            { "szName", "Ad" },
            { "szEngName", "Ingilizce ad" },
            { "szDesc", "Aciklama" },
            { "szRemark", "Aciklama" },
            { "szHeader", "Ad oneki (Magic / Rare)" },
            { "szText", "Yazi" },
        };

        static readonly Dictionary<string, Dictionary<string, string>> PerTable = new Dictionary<string, Dictionary<string, string>>(StringComparer.OrdinalIgnoreCase)
        {
            { "Skill_Magic_Main", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" },
                { "iTarget", "Hedef (1 kendin, 2-3 dost, 4 parti, 7 dusman, 10 alan dusman, 13 cevren)" },
                { "iNeedLevel", "Gereken seviye" },
                { "iNeedSkill", "Gereken skill puani / meslek" },
                { "iExhaustMSP", "Harcanan MP" },
                { "iExhaustHP", "Harcanan HP" },
                { "dwNeedItem", "Gereken silah turu (/10)" },
                { "dwExhaustItem", "Harcanan esya (ok, tas ...)" },
                { "iCastTime", "Hazirlanma suresi (10 = 1 sn)" },
                { "iReCastTime", "Tekrar kullanma / cooldown (10 = 1 sn)" },
                { "iPercentSuccess", "Basari sansi %" },
                { "dw1stTableType", "Tur 1 (hangi Skill_Magic_N tablosu: 1 yakin, 2 ok, 3 alan/hasar, 4 buff ...)" },
                { "dw2ndTableType", "Tur 2 (ayni kodlar)" },
                { "iValidDist", "Menzil (metre)" },
            } },
            { "Skill_Magic_1", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iSuccessType", "Basari turu" }, { "iSuccessRatio", "Basari sansi %" },
                { "iPower", "Guc (hasar %)" }, { "iDelay", "Sonraki hareket gecikmesi (10 = 1 sn)" }, { "iComboType", "Kombo turu" },
                { "iNumCombo", "Kombo vurus sayisi" }, { "iComboDamage", "Kombo vurus hasari" }, { "iValidAngle", "Vurus acisi (derece)" },
                { "iAct1", "Hareket 1" }, { "iAct2", "Hareket 2" }, { "iAct3", "Hareket 3" },
            } },
            { "Skill_Magic_2", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iSuccessType", "Basari turu" }, { "iPower", "Guc (hasar %)" },
                { "iAddDamage", "Ek hasar" }, { "iAddDist", "Ek menzil (metre)" }, { "iNumArrow", "Ok sayisi" },
            } },
            { "Skill_Magic_3", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iRadius", "Alan yaricapi (metre)" }, { "iDDType", "Tur (hasar / iyilestirme)" },
                { "iStartDamage", "Ilk vurus hasari" }, { "iDuraDamage", "Sure boyunca hasar" }, { "iDurationTime", "Sure (saniye)" },
                { "iAttribute", "Element turu" },
            } },
            { "Skill_Magic_4", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iBuffType", "Buff turu" }, { "iRadius", "Alan yaricapi (metre)" },
                { "iDuration", "Sure (saniye)" }, { "iAttackSpeed", "Vurma hizi % (100 normal)" }, { "iMoveSpeed", "Yurume hizi % (100 normal)" },
                { "iAC", "Savunma (+ sabit)" }, { "iACPct", "Savunma % (100 normal)" }, { "iAttack", "Saldiri % (100 normal)" },
                { "iMagicAttack", "Buyu saldirisi % (100 normal)" }, { "iMaxHP", "Maks HP (+ sabit)" }, { "iMaxHPPct", "Maks HP % (100 normal)" },
                { "iMaxMP", "Maks MP (+ sabit)" }, { "iMaxMPPct", "Maks MP % (100 normal)" }, { "iStr", "STR +" }, { "iSta", "HP (STA) +" },
                { "iDex", "DEX +" }, { "iInt", "INT +" }, { "iMAP", "MP (MAGIC) +" }, { "iFireResist", "Ates direnci +" },
                { "iColdResist", "Buz direnci +" }, { "iLightningResist", "Simsek direnci +" }, { "iMagicResist", "Buyu direnci +" },
                { "iDeseaseResist", "Lanet direnci +" }, { "iPoisonResist", "Zehir direnci +" }, { "iExpPct", "Tecrube % (100 normal)" },
            } },
            { "Skill_Magic_6", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iSize", "Boyut %" }, { "iTransformID", "Donusulen model no" }, { "iDuration", "Sure (saniye)" },
                { "iMaxHP", "Maks HP" }, { "iMaxMP", "Maks MP" }, { "iSpeed", "Hareket hizi" }, { "iAttackSpeed", "Vurma hizi %" },
                { "iAttack", "Saldiri" }, { "iAC", "Savunma" }, { "iHitRate", "Isabet" }, { "iEvasionRate", "Kacinma" },
                { "iFireResist", "Ates direnci" }, { "iColdResist", "Buz direnci" }, { "iLightningResist", "Simsek direnci" },
                { "iMagicResist", "Buyu direnci" }, { "iCurseResist", "Lanet direnci" }, { "iPoisonResist", "Zehir direnci" },
                { "byNeedItem", "Gereken esya turu" }, { "dwClass", "Izinli meslekler" }, { "byNation", "Irk" },
            } },
            { "Skill_Magic_7", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Skill no" }, { "iRadius", "Alan yaricapi (metre)" },
            } },
            { "Item_Org", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Esya no" }, { "byExtIndex", "Uzanti dosyasi (Item_Ext_N)" }, { "byClass", "Esya turu" },
                { "byAttachPoint", "Giyildigi yer" }, { "byNeedRace", "Gereken irk" }, { "byNeedClass", "Gereken meslek" },
                { "siDamage", "Saldiri gucu" }, { "siAttackInterval", "Vurma hizi (100 = 1 sn, kucuk = hizli)" },
                { "siAttackRange", "Menzil (10 = 1 metre)" }, { "siWeight", "Agirlik (10 = 1)" }, { "siMaxDurability", "Maks dayaniklilik" },
                { "iPrice", "Alis fiyati" }, { "iSaleType", "Satis turu" }, { "siDefense", "Savunma" }, { "byContable", "Ust uste biner mi (0/1/2)" },
                { "cNeedLevel", "Gereken seviye" }, { "byNeedRank", "Gereken rutbe" }, { "byNeedTitle", "Gereken unvan" },
                { "byNeedStrength", "Gereken STR" }, { "byNeedStamina", "Gereken HP (STA)" }, { "byNeedDexterity", "Gereken DEX" },
                { "byNeedInteli", "Gereken INT" }, { "byNeedMagicAttack", "Gereken MAGIC" }, { "bySellGroup", "Satici grubu (NPC dukkani)" },
                { "byGrade", "Sinif (1 low, 2 middle, 3 high)" }, { "dwEffectID1", "Efekt 1" }, { "dwEffectID2", "Efekt 2" },
            } },
            { "Item_Ext_", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Uzanti no (esya no son 3 hane)" }, { "dwBaseID", "Ana esya no" }, { "byMagicOrRare", "Tur (magic / rare / unique / upgrade)" },
                { "siDamage", "Saldiri +" }, { "siAttackIntervalPercentage", "Vurma hizi % (100 normal)" }, { "siHitRate", "Isabet %" },
                { "siEvationRate", "Kacinma %" }, { "siMaxDurability", "Dayaniklilik +" }, { "siPriceMultiply", "Fiyat carpani" },
                { "siDefense", "Savunma +" }, { "siDefenseRateDagger", "Hancer savunmasi %" }, { "siDefenseRateSword", "Kilic savunmasi %" },
                { "siDefenseRateBlow", "Topuz savunmasi %" }, { "siDefenseRateAxe", "Balta savunmasi %" }, { "siDefenseRateSpear", "Mizrak savunmasi %" },
                { "siDefenseRateArrow", "Ok savunmasi %" }, { "byDamageFire", "Ates hasari +" }, { "byDamageIce", "Buz hasari +" },
                { "byDamageThuner", "Simsek hasari +" }, { "byDamagePoison", "Zehir hasari +" }, { "byStillHP", "HP calma" },
                { "byDamageMP", "MP hasari" }, { "byStillMP", "MP calma" }, { "byReturnPhysicalDamage", "Hasar yansitma" },
                { "siBonusStr", "STR +" }, { "siBonusSta", "HP (STA) +" }, { "siBonusDex", "DEX +" }, { "siBonusInt", "INT +" },
                { "siBonusMagicAttak", "MAGIC +" }, { "siBonusHP", "Maks HP +" }, { "siBonusMSP", "Maks MP +" },
                { "siRegistFire", "Ates direnci +" }, { "siRegistIce", "Buz direnci +" }, { "siRegistElec", "Simsek direnci +" },
                { "siRegistMagic", "Buyu direnci +" }, { "siRegistPoison", "Zehir direnci +" }, { "siRegistCurse", "Lanet direnci +" },
                { "siNeedLevel", "Gereken seviye +" }, { "siNeedStrength", "Gereken STR +" }, { "siNeedStamina", "Gereken HP +" },
                { "siNeedDexterity", "Gereken DEX +" }, { "siNeedInteli", "Gereken INT +" }, { "siNeedMagicAttack", "Gereken MAGIC +" },
            } },
            { "Zones", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
            {
                { "dwID", "Harita no" }, { "szTerrainFN", "Arazi dosyasi (.gtd)" }, { "szMiniMapFN", "Mini harita" },
                { "bIndicateEnemyPlayer", "Dusmani haritada goster" },
            } },
            { "NPC_Looks", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase) { { "dwID", "Gorunum no" } } },
            { "UPC_DefaultLooks", new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase) { { "dwID", "Gorunum no" } } },
        };

        // Teknik sutunlar: animasyon, efekt, ses, dosya, bilinmeyen alanlar. Varsayilan olarak gizli.
        static readonly string[] TechPrefixes =
        {
            "iIdk", "fIDK", "dwIDK", "byIDK", "cIDK", "byIdk", "iSelfAnim", "idwTargetAnim", "iSelfFX", "iSelfPart", "iFlyingFX",
            "iTargetFX", "iTargetPart", "dwIDResrc", "dwIDIcon", "dwSoundID", "szPartFNs", "iJoint", "iSndID", "szJointFN", "szAniFN",
            "szSkinFN", "szChrFN", "szFXPlugFN", "byIsRobeType", "bySoulBind", "dwUserSkillUse", "dwSkillSuccessRate", "dwMonsterFriendly",
            "dwRightHand", "dwLeftHand", "szColorMapFN", "szLightMapFN", "szObjectPostDataFN", "szOpdExtFN", "szSkySetting",
            "iFixedSundDirection", "szLightObjFN", "szGevFN", "szEnsFN", "szFlagFN", "szOpdSubFN", "szEvtSub", "iIIDK", "siNeedRank", "siNeedTitle",
        };

        static Dictionary<string, string> TableOf(TblSchema.Def def)
        {
            if (def == null) return null;
            Dictionary<string, string> d;
            return PerTable.TryGetValue(def.Prefix, out d) ? d : null;
        }

        /// Bilinen bir Turkce baslik varsa onu, yoksa null.
        public static string Label(TblSchema.Def def, int col)
        {
            if (def == null || col < 0 || col >= def.Names.Length) return null;
            string name = def.Names[col];
            var t = TableOf(def);
            string s;
            if (t != null && t.TryGetValue(name, out s)) return s;
            if (Common.TryGetValue(name, out s)) return s;
            return null;
        }

        public static bool IsTechnical(TblSchema.Def def, int col)
        {
            if (def == null || col < 0 || col >= def.Names.Length) return false;
            if (col == 0 || Label(def, col) != null) return false;
            string name = def.Names[col];
            foreach (var p in TechPrefixes)
                if (name.StartsWith(p, StringComparison.OrdinalIgnoreCase)) return true;
            return false;
        }

        /// Bu tablo skill numarasiyla mi baslar (skill adi sutunu eklenir)?
        public static bool IsSkillTable(TblSchema.Def def)
        {
            return def != null && def.Prefix.StartsWith("Skill_Magic_", StringComparison.OrdinalIgnoreCase)
                   && !def.Prefix.Equals("Skill_Magic_Main", StringComparison.OrdinalIgnoreCase);
        }
    }
}
