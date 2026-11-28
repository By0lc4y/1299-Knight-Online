using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Linq;

namespace KOEditor
{
    public class GroupRow
    {
        public int Num;
        public int[] Items = new int[DropDb.GroupSize];
        public int Filled { get { return Items.Count(x => x != 0); } }
        public int UsedBy; // kac drop listesi kullaniyor
    }

    // Toplu islemler ve esya gruplari. Her yazma tek transaction icinde, ilk yazmada drop yedegi alinir
    // (DropDb.EnsureBackup: K_MONSTER_YEDEK_MYKO, K_MONSTER_ITEM_YEDEK_MYKO, MAKE_ITEM_GROUP_YEDEK_MYKO).
    public class BulkDb
    {
        readonly string _cs;
        readonly DropDb _drops;
        public BulkDb(string cs) { _cs = cs; _drops = new DropDb(cs); }

        SqlConnection Open() { var c = new SqlConnection(_cs); c.Open(); return c; }

        static string GroupCols { get { return string.Join(", ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i).ToArray()); } }

        // ================= esya gruplari =================
        public List<GroupRow> ListGroups()
        {
            var list = new List<GroupRow>();
            var used = new Dictionary<int, int>();
            using (var c = Open())
            {
                using (var cmd = new SqlCommand(
                    "SELECT g, COUNT(*) FROM (SELECT iItem02 AS g FROM K_MONSTER_ITEM WHERE iItem02 > 0 UNION ALL " +
                    "SELECT iItem01 FROM K_MONSTER_ITEM WHERE iItem01 > " + DropDb.ProducedItemMax + ") x GROUP BY g", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) used[r.GetInt32(0)] = r.GetInt32(1);
                using (var cmd = new SqlCommand("SELECT iItemGroupNum, " + GroupCols + " FROM MAKE_ITEM_GROUP ORDER BY iItemGroupNum", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var g = new GroupRow { Num = r.GetInt32(0) };
                        for (int i = 0; i < DropDb.GroupSize; i++) g.Items[i] = r.GetInt32(i + 1);
                        int u; g.UsedBy = used.TryGetValue(g.Num, out u) ? u : 0;
                        list.Add(g);
                    }
            }
            return list;
        }

        public int NextFreeGroup()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT ISNULL(MAX(iItemGroupNum), 0) + 1 FROM MAKE_ITEM_GROUP", c))
                return Math.Max(1000, Convert.ToInt32(cmd.ExecuteScalar()));
        }

        // Yoksa olusturur, varsa gunceller.
        public bool SaveGroup(int num, int[] items)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                bool b = _drops.EnsureBackup(c, tx);
                string sets = string.Join(", ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i + " = @g" + i).ToArray());
                string vals = string.Join(", ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "@g" + i).ToArray());
                using (var cmd = new SqlCommand(
                    "IF EXISTS (SELECT 1 FROM MAKE_ITEM_GROUP WHERE iItemGroupNum = @num) UPDATE MAKE_ITEM_GROUP SET " + sets + " WHERE iItemGroupNum = @num " +
                    "ELSE INSERT INTO MAKE_ITEM_GROUP (iItemGroupNum, " + GroupCols + ") VALUES (@num, " + vals + ")", c, tx))
                {
                    cmd.Parameters.Add("@num", SqlDbType.Int).Value = num;
                    for (int i = 0; i < DropDb.GroupSize; i++) cmd.Parameters.Add("@g" + (i + 1), SqlDbType.Int).Value = items[i];
                    cmd.ExecuteNonQuery();
                }
                tx.Commit();
                return b;
            }
        }

        public void DeleteGroup(int num)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                using (var cmd = new SqlCommand("DELETE FROM MAKE_ITEM_GROUP WHERE iItemGroupNum = @n", c, tx))
                {
                    cmd.Parameters.Add("@n", SqlDbType.Int).Value = num;
                    cmd.ExecuteNonQuery();
                }
                tx.Commit();
            }
        }

        // ================= toplu drop / para =================
        // Seviye araligindaki moblarin kullandigi drop listeleri (0 haric)
        // Mob secimi: seviye araligi + istenirse sadece bir haritada (K_NPCPOS) doganlar
        const string MobWhere = "(sLevel BETWEEN @lmin AND @lmax AND (@zone = 0 OR sSid IN (SELECT NpcID FROM K_NPCPOS WHERE ZoneID = @zone)))";
        const string TablesInRange = "SELECT DISTINCT sItem FROM K_MONSTER WHERE " + MobWhere + " AND sItem > 0";

        // 0 = tum haritalar
        public short ZoneFilter;

        void Range(SqlCommand cmd, int lmin, int lmax)
        {
            cmd.Parameters.Add("@lmin", SqlDbType.SmallInt).Value = (short)lmin;
            cmd.Parameters.Add("@lmax", SqlDbType.SmallInt).Value = (short)lmax;
            cmd.Parameters.Add("@zone", SqlDbType.SmallInt).Value = ZoneFilter;
        }

        // Bir esyayi her yerde baska bir esyayla degistirir (drop listeleri satir 3-5 + tum esya gruplari).
        public void ReplaceItem(int from, int to, out int tables, out int groups)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                using (var cmd = new SqlCommand("UPDATE K_MONSTER_ITEM SET " +
                    "iItem03 = CASE WHEN iItem03 = @a THEN @b ELSE iItem03 END, iItem04 = CASE WHEN iItem04 = @a THEN @b ELSE iItem04 END, " +
                    "iItem05 = CASE WHEN iItem05 = @a THEN @b ELSE iItem05 END WHERE @a IN (iItem03, iItem04, iItem05); SELECT @@ROWCOUNT;", c, tx))
                {
                    cmd.Parameters.Add("@a", SqlDbType.Int).Value = from;
                    cmd.Parameters.Add("@b", SqlDbType.Int).Value = to;
                    tables = Convert.ToInt32(cmd.ExecuteScalar());
                }
                string sets = string.Join(", ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i + " = CASE WHEN iItem_" + i + " = @a THEN @b ELSE iItem_" + i + " END").ToArray());
                string any = string.Join(" OR ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i + " = @a").ToArray());
                using (var cmd = new SqlCommand("UPDATE MAKE_ITEM_GROUP SET " + sets + " WHERE " + any + "; SELECT @@ROWCOUNT;", c, tx))
                {
                    cmd.Parameters.Add("@a", SqlDbType.Int).Value = from;
                    cmd.Parameters.Add("@b", SqlDbType.Int).Value = to;
                    groups = Convert.ToInt32(cmd.ExecuteScalar());
                }
                tx.Commit();
            }
        }

        // Secime giren moblar (onizleme listesi)
        public List<string> MobsInRange(int lmin, int lmax, int max)
        {
            var l = new List<string>();
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT TOP " + max + " sSid, RTRIM(strName), sLevel, sItem, iMoney FROM K_MONSTER WHERE " + MobWhere + " ORDER BY sLevel, strName", c))
            {
                Range(cmd, lmin, lmax);
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                        l.Add(r.GetInt16(2) + " sv  " + r.GetString(1) + "  [" + r.GetInt16(0) + "]  liste " + r.GetInt16(3) + ", para " + r.GetInt32(4));
            }
            return l;
        }

        public class Preview
        {
            public int Mobs, MobsNoTable, Tables, OutsideMobs;
        }

        // Islemden once: kac mob, kac liste etkilenir, listeleri paylasan aralik disi kac mob var.
        public Preview PreviewRange(int lmin, int lmax)
        {
            var p = new Preview();
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT (SELECT COUNT(*) FROM K_MONSTER WHERE " + MobWhere + "), " +
                "(SELECT COUNT(*) FROM K_MONSTER WHERE " + MobWhere + " AND sItem = 0), " +
                "(SELECT COUNT(*) FROM (" + TablesInRange + ") t), " +
                "(SELECT COUNT(*) FROM K_MONSTER WHERE sItem IN (" + TablesInRange + ") AND NOT " + MobWhere + ")", c))
            {
                Range(cmd, lmin, lmax);
                using (var r = cmd.ExecuteReader())
                    if (r.Read()) { p.Mobs = r.GetInt32(0); p.MobsNoTable = r.GetInt32(1); p.Tables = r.GetInt32(2); p.OutsideMobs = r.GetInt32(3); }
            }
            return p;
        }

        // Esyayi araliktaki tum listelere ekler: listede zaten varsa (satir 3-5) sansini gunceller,
        // yoksa ilk bos satira (3, 4, 5) koyar. Bos satiri olmayan listelerin sayisi doner.
        public int AddItemToTables(int lmin, int lmax, int itemId, short chance, out int changed)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                string sql =
                    "DECLARE @t TABLE (idx smallint PRIMARY KEY); INSERT INTO @t " + TablesInRange + ";" +
                    // zaten var: sansi guncelle
                    "UPDATE m SET sPersent03 = CASE WHEN iItem03 = @it THEN @pc ELSE sPersent03 END, " +
                    "sPersent04 = CASE WHEN iItem04 = @it THEN @pc ELSE sPersent04 END, " +
                    "sPersent05 = CASE WHEN iItem05 = @it THEN @pc ELSE sPersent05 END " +
                    "FROM K_MONSTER_ITEM m JOIN @t t ON t.idx = m.sIndex WHERE @it IN (iItem03, iItem04, iItem05);" +
                    "DECLARE @upd int = @@ROWCOUNT;" +
                    // yok: ilk bos satir
                    "UPDATE m SET " +
                    " iItem03 = CASE WHEN iItem03 = 0 OR sPersent03 = 0 THEN @it ELSE iItem03 END," +
                    " sPersent03 = CASE WHEN iItem03 = 0 OR sPersent03 = 0 THEN @pc ELSE sPersent03 END," +
                    " iItem04 = CASE WHEN NOT (iItem03 = 0 OR sPersent03 = 0) AND (iItem04 = 0 OR sPersent04 = 0) THEN @it ELSE iItem04 END," +
                    " sPersent04 = CASE WHEN NOT (iItem03 = 0 OR sPersent03 = 0) AND (iItem04 = 0 OR sPersent04 = 0) THEN @pc ELSE sPersent04 END," +
                    " iItem05 = CASE WHEN NOT (iItem03 = 0 OR sPersent03 = 0) AND NOT (iItem04 = 0 OR sPersent04 = 0) AND (iItem05 = 0 OR sPersent05 = 0) THEN @it ELSE iItem05 END," +
                    " sPersent05 = CASE WHEN NOT (iItem03 = 0 OR sPersent03 = 0) AND NOT (iItem04 = 0 OR sPersent04 = 0) AND (iItem05 = 0 OR sPersent05 = 0) THEN @pc ELSE sPersent05 END " +
                    "FROM K_MONSTER_ITEM m JOIN @t t ON t.idx = m.sIndex " +
                    "WHERE @it NOT IN (iItem03, iItem04, iItem05) AND (iItem03 = 0 OR sPersent03 = 0 OR iItem04 = 0 OR sPersent04 = 0 OR iItem05 = 0 OR sPersent05 = 0);" +
                    "DECLARE @ins int = @@ROWCOUNT;" +
                    "SELECT @upd + @ins, (SELECT COUNT(*) FROM K_MONSTER_ITEM m JOIN @t t ON t.idx = m.sIndex WHERE @it NOT IN (iItem03, iItem04, iItem05));";
                using (var cmd = new SqlCommand(sql, c, tx))
                {
                    Range(cmd, lmin, lmax);
                    cmd.Parameters.Add("@it", SqlDbType.Int).Value = itemId;
                    cmd.Parameters.Add("@pc", SqlDbType.SmallInt).Value = chance;
                    using (var r = cmd.ExecuteReader())
                    {
                        r.Read();
                        changed = r.GetInt32(0);
                        int full = r.GetInt32(1);
                        r.Close();
                        tx.Commit();
                        return full;
                    }
                }
            }
        }

        // Esyayi listelerden (satir 3-5) ve istenirse tum esya gruplarindan cikarir.
        public void RemoveItem(int lmin, int lmax, bool allTables, int itemId, bool fromGroups, out int tables, out int groups)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                string where = allTables ? "" : " AND sIndex IN (" + TablesInRange + ")";
                string sql =
                    "UPDATE K_MONSTER_ITEM SET " +
                    " sPersent03 = CASE WHEN iItem03 = @it THEN 0 ELSE sPersent03 END, iItem03 = CASE WHEN iItem03 = @it THEN 0 ELSE iItem03 END," +
                    " sPersent04 = CASE WHEN iItem04 = @it THEN 0 ELSE sPersent04 END, iItem04 = CASE WHEN iItem04 = @it THEN 0 ELSE iItem04 END," +
                    " sPersent05 = CASE WHEN iItem05 = @it THEN 0 ELSE sPersent05 END, iItem05 = CASE WHEN iItem05 = @it THEN 0 ELSE iItem05 END " +
                    "WHERE @it IN (iItem03, iItem04, iItem05)" + where + "; SELECT @@ROWCOUNT;";
                using (var cmd = new SqlCommand(sql, c, tx))
                {
                    Range(cmd, lmin, lmax);
                    cmd.Parameters.Add("@it", SqlDbType.Int).Value = itemId;
                    tables = Convert.ToInt32(cmd.ExecuteScalar());
                }
                groups = 0;
                if (fromGroups)
                {
                    string sets = string.Join(", ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i + " = CASE WHEN iItem_" + i + " = @it THEN 0 ELSE iItem_" + i + " END").ToArray());
                    string any = string.Join(" OR ", Enumerable.Range(1, DropDb.GroupSize).Select(i => "iItem_" + i + " = @it").ToArray());
                    using (var cmd = new SqlCommand("UPDATE MAKE_ITEM_GROUP SET " + sets + " WHERE " + any + "; SELECT @@ROWCOUNT;", c, tx))
                    {
                        cmd.Parameters.Add("@it", SqlDbType.Int).Value = itemId;
                        groups = Convert.ToInt32(cmd.ExecuteScalar());
                    }
                }
                tx.Commit();
            }
        }

        // Araliktaki listelerin tum (bos olmayan) sanslarini yuzde ile degistirir (en fazla %100).
        public int ScaleChances(int lmin, int lmax, int percent)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                var sets = new List<string>();
                for (int i = 1; i <= DropDb.SlotCount; i++)
                {
                    string p = "sPersent0" + i;
                    sets.Add(p + " = CASE WHEN " + p + " <= 0 THEN " + p + " ELSE " +
                             "CAST(CASE WHEN " + p + " * @f / 100.0 > 10000 THEN 10000 WHEN " + p + " * @f / 100.0 < 1 THEN 1 ELSE ROUND(" + p + " * @f / 100.0, 0) END AS smallint) END");
                }
                using (var cmd = new SqlCommand("UPDATE K_MONSTER_ITEM SET " + string.Join(", ", sets.ToArray()) +
                                                " WHERE sIndex IN (" + TablesInRange + "); SELECT @@ROWCOUNT;", c, tx))
                {
                    Range(cmd, lmin, lmax);
                    cmd.Parameters.Add("@f", SqlDbType.Int).Value = percent;
                    int n = Convert.ToInt32(cmd.ExecuteScalar());
                    tx.Commit();
                    return n;
                }
            }
        }

        // Araliktaki tum moblarin parasini yuzde ile degistirir (0 - 32000).
        public int ScaleMoney(int lmin, int lmax, int percent)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                _drops.EnsureBackup(c, tx);
                using (var cmd = new SqlCommand(
                    "UPDATE K_MONSTER SET iMoney = CASE WHEN iMoney * @f / 100.0 > 32000 THEN 32000 WHEN iMoney * @f / 100.0 < 0 THEN 0 " +
                    "ELSE CAST(ROUND(iMoney * @f / 100.0, 0) AS int) END WHERE " + MobWhere + " AND iMoney > 0; SELECT @@ROWCOUNT;", c, tx))
                {
                    Range(cmd, lmin, lmax);
                    cmd.Parameters.Add("@f", SqlDbType.Int).Value = percent;
                    int n = Convert.ToInt32(cmd.ExecuteScalar());
                    tx.Commit();
                    return n;
                }
            }
        }
    }
}
