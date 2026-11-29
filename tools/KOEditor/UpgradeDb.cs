using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Linq;

namespace KOEditor
{
    // ITEM_UPGRADE (ors / anvil). Sunucu: rand = 0..~10000, basari = nGenRate > rand  -> nGenRate / 100 = yuzde.
    // nOriginItem = esya numarasinin son 3 hanesi (Num % 1000), son hane arti seviyesi. nGiveItem = basarida numaraya eklenen.
    // Tablo sunucu acilirken okunur: degisiklik sunucu yeniden baslayinca gecerli olur.
    public class UpgradeRow
    {
        public int Index, Req1, Noah, Give;
        public short Npc, OriginType, Origin, Rate, OrigRate;
        public byte RateType;
        public int[] Req = new int[8];
        public int Level { get { return Origin % 10; } }
        public string LevelText
        {
            get
            {
                if (Give == 1) return "+" + Level + " -> +" + (Level + 1);
                if (Give == 0) return "+" + Level + " (yukseltme kapali)";
                return "ozel (" + Origin + ", +" + Give + ")";
            }
        }
    }

    public class ScrollInfo
    {
        public int Id; public string Name; public int Count;
        // Parsomen turu (isminden): arti yukseltme, taki, ozellik, element ...
        public string Category
        {
            get
            {
                string n = (Name ?? "").ToLowerInvariant();
                if (n.Contains("accessory")) return "Taki";
                if (n.Contains("upgrade") || n.Contains("trina")) return "Arti yukseltme";
                if (n.Contains("enchant")) return "Ozellik (Enchant)";
                if (n.Contains("elemental") || n.Contains("dispell")) return "Element";
                if (n.Contains("immune") || n.Contains("reduce")) return "Direnc / Azaltma";
                return "Diger";
            }
        }
        public int CategoryOrder { get { switch (Category) { case "Arti yukseltme": return 0; case "Taki": return 1; case "Ozellik (Enchant)": return 2; case "Element": return 3; case "Direnc / Azaltma": return 4; default: return 5; } } }
        public override string ToString() { return Id == 0 ? "Tum parsomenler" : "[" + Category + "]  " + Name + "  (" + Count + " satir)  [" + Id + "]"; }
    }

    public class UpgradeDb
    {
        public const string BackupTable = "ITEM_UPGRADE_YEDEK_MYKO";
        readonly string _cs;
        public UpgradeDb(string cs) { _cs = cs; }

        SqlConnection Open() { var c = new SqlConnection(_cs); c.Open(); return c; }

        public bool HasBackup()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT CASE WHEN OBJECT_ID('" + BackupTable + "') IS NULL THEN 0 ELSE 1 END", c))
                return Convert.ToInt32(cmd.ExecuteScalar()) == 1;
        }

        public List<ScrollInfo> ListScrolls()
        {
            var l = new List<ScrollInfo>();
            using (var c = Open())
            using (var cmd = new SqlCommand(@"SELECT u.nReqItem1, MAX(i.strName), COUNT(*) FROM ITEM_UPGRADE u
 LEFT JOIN ITEM i ON i.Num = u.nReqItem1 GROUP BY u.nReqItem1 ORDER BY COUNT(*) DESC", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read())
                    l.Add(new ScrollInfo { Id = r.GetInt32(0), Name = r.IsDBNull(1) ? "Esya " + r.GetInt32(0) : r.GetString(1).TrimEnd(), Count = r.GetInt32(2) });
            return l;
        }

        public List<UpgradeRow> Load(int scroll)
        {
            bool bk = HasBackup();
            var l = new List<UpgradeRow>();
            using (var c = Open())
            using (var cmd = new SqlCommand(@"SELECT u.nIndex, u.nNPCNum, u.nOriginType, u.nOriginItem, u.nReqItem1, u.nReqItem2, u.nReqItem3,
 u.nReqItem4, u.nReqItem5, u.nReqItem6, u.nReqItem7, u.nReqItem8, u.nReqNoah, u.bRateType, u.nGenRate, u.nGiveItem, " +
                (bk ? "ISNULL(b.nGenRate, u.nGenRate)" : "u.nGenRate") + @"
 FROM ITEM_UPGRADE u " + (bk ? "LEFT JOIN " + BackupTable + " b ON b.nIndex = u.nIndex " : "") +
                (scroll != 0 ? "WHERE u.nReqItem1 = @s " : "") + "ORDER BY u.nOriginItem % 10, u.nIndex", c))
            {
                cmd.Parameters.Add("@s", SqlDbType.Int).Value = scroll;
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var u = new UpgradeRow
                        {
                            Index = r.GetInt32(0), Npc = r.GetInt16(1), OriginType = r.GetInt16(2), Origin = r.GetInt16(3),
                            Noah = r.GetInt32(12), RateType = r.GetByte(13), Rate = r.GetInt16(14), Give = r.GetInt16(15),
                            OrigRate = Convert.ToInt16(r.GetValue(16))
                        };
                        for (int i = 0; i < 8; i++) u.Req[i] = r.GetInt32(4 + i);
                        u.Req1 = u.Req[0];
                        l.Add(u);
                    }
            }
            return l;
        }

        bool EnsureBackup(SqlConnection c, SqlTransaction tx)
        {
            using (var cmd = new SqlCommand("IF OBJECT_ID('" + BackupTable + "') IS NULL BEGIN SELECT * INTO " + BackupTable +
                " FROM ITEM_UPGRADE; SELECT 1 END ELSE SELECT 0", c, tx))
                return Convert.ToInt32(cmd.ExecuteScalar()) == 1;
        }

        // Verilen satirlarin oranini yeni degere ayarlar (0..10000)
        public int SetRate(IEnumerable<int> indexes, int rate)
        {
            rate = Math.Max(0, Math.Min(10000, rate));
            return Exec(indexes, "nGenRate = @v", rate);
        }

        // Oranlari yuzde olarak olcekle: +15 -> her oran 1.15 kati (en fazla %100). 0 olan oran 0 kalir.
        public int ScaleRate(IEnumerable<int> indexes, int percent)
        {
            return Exec(indexes, "nGenRate = CASE WHEN nGenRate * (100.0 + @v) / 100 > 10000 THEN 10000 " +
                "WHEN nGenRate * (100.0 + @v) / 100 < 0 THEN 0 ELSE CAST(ROUND(nGenRate * (100.0 + @v) / 100, 0) AS smallint) END", percent);
        }

        int Exec(IEnumerable<int> indexes, string set, int v)
        {
            var ids = indexes.Distinct().ToArray();
            if (ids.Length == 0) return 0;
            int n = 0;
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                EnsureBackup(c, tx);
                for (int i = 0; i < ids.Length; i += 500)
                {
                    var part = ids.Skip(i).Take(500).Select(x => x.ToString()).ToArray();
                    using (var cmd = new SqlCommand("UPDATE ITEM_UPGRADE SET " + set + " WHERE nIndex IN (" + string.Join(",", part) + ")", c, tx))
                    {
                        cmd.Parameters.Add("@v", SqlDbType.Int).Value = v;
                        n += cmd.ExecuteNonQuery();
                    }
                }
                tx.Commit();
            }
            return n;
        }

        // ===== Esya sinifina gore oran (sunucu: MykoGm::UpgradeRateOverride) =====
        // MYKO_ESYA_SINIF: temel esya no -> 1 low, 2 middle, 3 high (oyunun Item_Org tablosundan)
        // MYKO_UPGRADE_SINIF: sinif + arti seviyesi (0 = +0 -> +1) -> oran 0..10000. Satiri olmayan seviye tablodaki orani kullanir.
        public const string GradeTables = @"
IF OBJECT_ID('dbo.MYKO_ESYA_SINIF', 'U') IS NULL
CREATE TABLE dbo.MYKO_ESYA_SINIF (nNum int NOT NULL PRIMARY KEY, bSinif tinyint NOT NULL);
IF OBJECT_ID('dbo.MYKO_UPGRADE_SINIF', 'U') IS NULL
CREATE TABLE dbo.MYKO_UPGRADE_SINIF (bSinif tinyint NOT NULL, bSeviye tinyint NOT NULL, nOran smallint NOT NULL,
 CONSTRAINT PK_MYKO_UPGRADE_SINIF PRIMARY KEY (bSinif, bSeviye));";

        void EnsureGrades(SqlConnection c)
        {
            using (var cmd = new SqlCommand(GradeTables, c)) cmd.ExecuteNonQuery();
        }

        // [sinif 1..3, seviye 0..9] -> oran (0..10000), -1 = ayarlanmamis
        public int[,] LoadGradeRates()
        {
            var r = new int[4, 10];
            for (int g = 0; g < 4; g++) for (int l = 0; l < 10; l++) r[g, l] = -1;
            using (var c = Open())
            {
                EnsureGrades(c);
                using (var cmd = new SqlCommand("SELECT bSinif, bSeviye, nOran FROM MYKO_UPGRADE_SINIF", c))
                using (var rd = cmd.ExecuteReader())
                    while (rd.Read())
                    {
                        int g = rd.GetByte(0), l = rd.GetByte(1);
                        if (g >= 1 && g <= 3 && l < 10) r[g, l] = rd.GetInt16(2);
                    }
            }
            return r;
        }

        public void SaveGradeRates(int[,] rates)
        {
            using (var c = Open())
            {
                EnsureGrades(c);
                using (var tx = c.BeginTransaction())
                {
                    using (var cmd = new SqlCommand("DELETE FROM MYKO_UPGRADE_SINIF", c, tx)) cmd.ExecuteNonQuery();
                    for (int g = 1; g <= 3; g++)
                        for (int l = 0; l < 10; l++)
                        {
                            if (rates[g, l] < 0) continue;
                            using (var cmd = new SqlCommand("INSERT INTO MYKO_UPGRADE_SINIF (bSinif, bSeviye, nOran) VALUES (@g, @l, @o)", c, tx))
                            {
                                cmd.Parameters.Add("@g", SqlDbType.TinyInt).Value = (byte)g;
                                cmd.Parameters.Add("@l", SqlDbType.TinyInt).Value = (byte)l;
                                cmd.Parameters.Add("@o", SqlDbType.SmallInt).Value = (short)Math.Max(0, Math.Min(10000, rates[g, l]));
                                cmd.ExecuteNonQuery();
                            }
                        }
                    tx.Commit();
                }
            }
        }

        // Sinif basina esya sayisi [0..3]
        public int[] GradeCounts()
        {
            var n = new int[4];
            using (var c = Open())
            {
                EnsureGrades(c);
                using (var cmd = new SqlCommand("SELECT bSinif, COUNT(*) FROM MYKO_ESYA_SINIF GROUP BY bSinif", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) { int g = r.GetByte(0); if (g < 4) n[g] = r.GetInt32(1); }
            }
            return n;
        }

        // Oyunun Item_Org tablosundaki siniflari sunucuya yazar (eskileri silinir)
        public int SaveItemGrades(Dictionary<int, byte> grades)
        {
            using (var c = Open())
            {
                EnsureGrades(c);
                using (var tx = c.BeginTransaction())
                {
                    using (var cmd = new SqlCommand("DELETE FROM MYKO_ESYA_SINIF", c, tx)) cmd.ExecuteNonQuery();
                    var all = grades.Where(kv => kv.Value >= 1 && kv.Value <= 3).ToList();
                    for (int i = 0; i < all.Count; i += 500)
                    {
                        var part = all.Skip(i).Take(500).Select(kv => "(" + kv.Key + "," + kv.Value + ")").ToArray();
                        using (var cmd = new SqlCommand("INSERT INTO MYKO_ESYA_SINIF (nNum, bSinif) VALUES " + string.Join(",", part), c, tx))
                            cmd.ExecuteNonQuery();
                    }
                    tx.Commit();
                    return all.Count;
                }
            }
        }

        // Tum oranlari yedekteki orijinal degerlere dondurur
        public int Restore()
        {
            if (!HasBackup()) return 0;
            using (var c = Open())
            using (var cmd = new SqlCommand("UPDATE u SET u.nGenRate = b.nGenRate FROM ITEM_UPGRADE u JOIN " + BackupTable +
                " b ON b.nIndex = u.nIndex WHERE u.nGenRate <> b.nGenRate", c))
                return cmd.ExecuteNonQuery();
        }
        // Oyunun Item_Org tablosunda NPC dukkaninda gorunen ama sunucunun ITEM tablosunda olmayan
        // esyalari (orn. Charon'un "Upgrade Scroll (Low / Middle class item)" kagitlari) sunucuya ekler.
        // Sunucu bu esyalari tanimazsa satin alma reddedilir. Sadece kullanilan/yenilen esyalar
        // (tur >= 90: kagit, iksir, tas ...) eklenir; silah / zirh eklenmez.
        // Yeni satir ayni turdeki mevcut bir esyadan kopyalanir, ad / fiyat / agirlik / etki oyunun tablosundan alinir.
        public List<string> AddMissingShopItems(Dictionary<uint, object[]> org)
        {
            string diag;
            return AddMissingShopItems(org, out diag);
        }

        public List<string> AddMissingShopItems(Dictionary<uint, object[]> org, out string diag)
        {
            var added = new List<string>();
            int seen = 0, skipped = 0;
            using (var c = Open())
            {
                var groups = new HashSet<int>();
                using (var cmd = new SqlCommand("SELECT DISTINCT iSellingGroup FROM K_NPC WHERE iSellingGroup > 0", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) groups.Add(Convert.ToInt32(r.GetValue(0)));

                var have = new HashSet<int>();
                using (var cmd = new SqlCommand("SELECT Num FROM ITEM", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) have.Add(r.GetInt32(0));

                var tplByKind = new Dictionary<int, int>();
                using (var cmd = new SqlCommand("SELECT Kind, MIN(Num) FROM ITEM GROUP BY Kind", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) tplByKind[Convert.ToInt32(r.GetValue(0))] = r.GetInt32(1);
                if (have.Contains(379016000)) tplByKind[98] = 379016000; // Upgrade Scroll

                foreach (var kv in org)
                {
                    var row = kv.Value;
                    if (row.Length < 37 || !(row[2] is string)) continue;
                    int sg = Convert.ToInt32(row[35]);
                    if (sg <= 0) continue;
                    int kind = Convert.ToInt32(row[10]);
                    // Charon (254) dukkani her zaman; diger dukkanlarda sadece kagit / iksir gibi esyalar
                    if (kind < 90 && sg != 254) continue;
                    int tpl;
                    if (!tplByKind.TryGetValue(kind, out tpl))
                    {
                        if (!have.Contains(379016000)) { skipped++; continue; }
                        tpl = 379016000;
                    }
                    int baseNum = (int)(Convert.ToInt64(row[0]) / 1000 * 1000);

                    foreach (int g in groups)
                    {
                        if (g / 1000 != sg) continue;
                        int num = baseNum + g % 1000;
                        if (sg == 254) seen++;
                        if (have.Contains(num)) continue;

                        string name = ((string)row[2]).Trim();
                        if (name.Length == 0) name = "Esya " + num;
                        if (name.Length > 50) name = name.Substring(0, 50);
                        Func<int, int, int, int> clamp = (v, lo, hi) => Math.Max(lo, Math.Min(hi, v));

                        const string sql = @"SELECT * INTO #myko_yeni FROM ITEM WHERE Num = @tpl;
UPDATE #myko_yeni SET Num = @num, strName = @name, BuyPrice = @price, SellPrice = @sale, Countable = @cnt,
 Weight = @w, Duration = @dur, Effect1 = @e1, Effect2 = @e2, ReqLevel = @lv, SellingGroup = @sg;
INSERT INTO ITEM SELECT * FROM #myko_yeni;
DROP TABLE #myko_yeni;";
                        using (var cmd = new SqlCommand(sql, c))
                        {
                            cmd.Parameters.AddWithValue("@tpl", tpl);
                            cmd.Parameters.AddWithValue("@num", num);
                            cmd.Parameters.AddWithValue("@name", name);
                            cmd.Parameters.AddWithValue("@price", Math.Max(0, Convert.ToInt32(row[20])));
                            cmd.Parameters.AddWithValue("@sale", Convert.ToInt32(row[21]));
                            cmd.Parameters.AddWithValue("@cnt", clamp(Convert.ToInt32(row[23]), 0, 255));
                            cmd.Parameters.AddWithValue("@w", clamp(Convert.ToInt32(row[18]), 0, short.MaxValue));
                            cmd.Parameters.AddWithValue("@dur", clamp(Convert.ToInt32(row[19]), short.MinValue, short.MaxValue));
                            cmd.Parameters.AddWithValue("@e1", (int)Convert.ToInt64(row[24]));
                            cmd.Parameters.AddWithValue("@e2", (int)Convert.ToInt64(row[25]));
                            cmd.Parameters.AddWithValue("@lv", clamp(Convert.ToInt32(row[26]), 0, 255));
                            cmd.Parameters.AddWithValue("@sg", clamp(sg, 0, 255));
                            cmd.ExecuteNonQuery();
                        }
                        have.Add(num);
                        added.Add(num + "  " + name + "  (" + Convert.ToInt32(row[20]) + " noah)");
                    }
                }
            }
            diag = "Charon dukkani (oyun tablosu): " + seen + " esya, sunucuya eklenen: " + added.Count +
                   (skipped > 0 ? ", eklenemeyen: " + skipped : "");
            return added;
        }
    }
}
