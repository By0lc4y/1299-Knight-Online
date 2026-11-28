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
        public override string ToString() { return Id == 0 ? "Tum parsomenler" : Name + "  (" + Count + " satir)  [" + Id + "]"; }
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

        // Tum oranlari yedekteki orijinal degerlere dondurur
        public int Restore()
        {
            if (!HasBackup()) return 0;
            using (var c = Open())
            using (var cmd = new SqlCommand("UPDATE u SET u.nGenRate = b.nGenRate FROM ITEM_UPGRADE u JOIN " + BackupTable +
                " b ON b.nIndex = u.nIndex WHERE u.nGenRate <> b.nGenRate", c))
                return cmd.ExecuteNonQuery();
        }
    }
}
