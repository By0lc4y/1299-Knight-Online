using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Linq;

namespace KOEditor
{
    // Mob drop tablolari (AIServer bunlari acilista okur, Npc.cpp CNpc::GiveNpcHaveItem):
    //  K_MONSTER.iMoney        : temel para. Duser: iMoney * (%70..%100), en fazla 32000.
    //  K_MONSTER.sItem         : drop listesi no -> K_MONSTER_ITEM.sIndex (birden fazla mob ayni listeyi kullanabilir)
    //  K_MONSTER_ITEM          : 5 satir (iItem0N, sPersent0N). Sans = sPersent / 10000. Her satir ayri zar atar.
    //     satir 1: no < 100 ise mob seviyesine gore rastgele uretilen esya, >= 100 ise MAKE_ITEM_GROUP no
    //     satir 2: MAKE_ITEM_GROUP no
    //     satir 3-5: dogrudan ITEM.Num (ok ise 20 adet)
    //  MAKE_ITEM_GROUP         : 30 esya sutunu, sans tutarsa biri rastgele secilir (0 = bos, bir sey dusmez).
    public class MobRow
    {
        public short Sid;
        public string Name;
        public short Level;
        public int Money;
        public short DropTable;
        // Ayni isimli moblar tek satirda: oyundaki tum kodlari (sSid). Sid = ilki.
        public short[] Sids;
        public short LevelMax;
        public int MoneyMin, MoneyMax;
        public bool TableMixed;
        public string Codes { get { return Sids == null ? Sid.ToString() : string.Join(", ", Sids.Select(x => x.ToString()).ToArray()); } }
        public bool Has(short sid) { return Sids == null ? sid == Sid : Array.IndexOf(Sids, sid) >= 0; }
        public override string ToString() { return Codes + "  " + Name; }
    }

    public class DropTable
    {
        public short Index;
        public int[] Items = new int[DropDb.SlotCount];
        public short[] Chances = new short[DropDb.SlotCount]; // 10000 = %100
        public bool Exists;
    }

    public class DropDb
    {
        public const int SlotCount = 5;
        public const int GroupSize = 30;
        public const int ChanceMax = 10000;
        public const int MoneyMax = 32767;   // daha buyugu sunucuda 32000'e kesilir
        public const int ProducedItemMax = 99; // satir 1'de bu ve alti "rastgele uretilen esya"
        public const int ArrowMin = 391010000, ArrowMax = 392010000;

        const string BackupSuffix = "_YEDEK_MYKO";

        private readonly string _cs;

        public DropDb(string connectionString) { _cs = connectionString; }

        private SqlConnection Open()
        {
            var c = new SqlConnection(_cs);
            c.Open();
            return c;
        }

        public static string SlotKind(int slot, int itemId)
        {
            if (slot == 0) return itemId > 0 && itemId <= ProducedItemMax ? "Rastgele uretim" : "Esya grubu";
            if (slot == 1) return "Esya grubu";
            return "Esya";
        }

        public static bool SlotIsGroup(int slot, int itemId)
        {
            return slot == 1 || (slot == 0 && itemId > ProducedItemMax);
        }

        // Ayni isimdeki moblar (farkli kodlar) tek satira toplanir.
        public List<MobRow> SearchMobs(string text)
        {
            var rows = SearchMobRows(text);
            var list = new List<MobRow>();
            foreach (var g in rows.GroupBy(m => (m.Name ?? "").Trim().ToUpperInvariant()))
            {
                var all = g.OrderBy(m => m.Sid).ToList();
                var f = all[0];
                list.Add(new MobRow
                {
                    Sid = f.Sid, Name = f.Name, Level = all.Min(m => m.Level), LevelMax = all.Max(m => m.Level),
                    Money = f.Money, MoneyMin = all.Min(m => m.Money), MoneyMax = all.Max(m => m.Money),
                    DropTable = f.DropTable, TableMixed = all.Any(m => m.DropTable != f.DropTable),
                    Sids = all.Select(m => m.Sid).ToArray()
                });
            }
            return list.OrderBy(m => m.Level).ThenBy(m => m.Sid).Take(500).ToList();
        }

        List<MobRow> SearchMobRows(string text)
        {
            var list = new List<MobRow>();
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT TOP 5000 sSid, strName, sLevel, iMoney, sItem FROM K_MONSTER " +
                "WHERE (strName LIKE @t OR CAST(sSid AS varchar(12)) = @n) ORDER BY sLevel, sSid", c))
            {
                cmd.Parameters.Add("@t", SqlDbType.VarChar, 60).Value = "%" + (text ?? "") + "%";
                cmd.Parameters.Add("@n", SqlDbType.VarChar, 12).Value = (text ?? "").Trim();
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                        list.Add(new MobRow
                        {
                            Sid = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).TrimEnd(),
                            Level = r.GetInt16(2), Money = r.GetInt32(3), DropTable = r.GetInt16(4)
                        });
            }
            return list;
        }

        public DropTable GetDropTable(short index)
        {
            var t = new DropTable { Index = index };
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT iItem01, sPersent01, iItem02, sPersent02, iItem03, sPersent03, iItem04, sPersent04, iItem05, sPersent05 " +
                "FROM K_MONSTER_ITEM WHERE sIndex = @i", c))
            {
                cmd.Parameters.Add("@i", SqlDbType.SmallInt).Value = index;
                using (var r = cmd.ExecuteReader())
                    if (r.Read())
                    {
                        t.Exists = true;
                        for (int i = 0; i < SlotCount; i++)
                        {
                            t.Items[i] = r.GetInt32(i * 2);
                            t.Chances[i] = r.GetInt16(i * 2 + 1);
                        }
                    }
            }
            return t;
        }

        // Bu drop listesini kullanan moblar
        public List<MobRow> MobsUsingTable(short index)
        {
            var list = new List<MobRow>();
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT sSid, strName, sLevel, iMoney, sItem FROM K_MONSTER WHERE sItem = @i ORDER BY sSid", c))
            {
                cmd.Parameters.Add("@i", SqlDbType.SmallInt).Value = index;
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                        list.Add(new MobRow
                        {
                            Sid = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).TrimEnd(),
                            Level = r.GetInt16(2), Money = r.GetInt32(3), DropTable = r.GetInt16(4)
                        });
            }
            return list;
        }

        // Bu esya grubunu kullanan drop listelerinin sayisi (satir 1 veya 2)
        public int TablesUsingGroup(int group)
        {
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT COUNT(*) FROM K_MONSTER_ITEM WHERE iItem02 = @g OR (iItem01 = @g AND iItem01 > " + ProducedItemMax + ")", c))
            {
                cmd.Parameters.Add("@g", SqlDbType.Int).Value = group;
                return (int)cmd.ExecuteScalar();
            }
        }

        public int[] GetGroup(int group)
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT * FROM MAKE_ITEM_GROUP WHERE iItemGroupNum = @g", c))
            {
                cmd.Parameters.Add("@g", SqlDbType.Int).Value = group;
                using (var r = cmd.ExecuteReader())
                {
                    if (!r.Read()) return null;
                    var items = new int[GroupSize];
                    for (int i = 0; i < GroupSize; i++) items[i] = r.GetInt32(r.GetOrdinal("iItem_" + (i + 1)));
                    return items;
                }
            }
        }

        public bool GroupExists(int group) { return GetGroup(group) != null; }

        public HashSet<int> ExistingItems(IEnumerable<int> ids)
        {
            var set = new HashSet<int>();
            var arr = ids.Where(x => x > 0).Distinct().ToArray();
            if (arr.Length == 0) return set;
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT Num FROM ITEM WHERE Num IN (" + string.Join(",", arr.Select(x => x.ToString()).ToArray()) + ")", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read()) set.Add(r.GetInt32(0));
            return set;
        }

        // Ilk kayittan once orijinal tablolarin bir kopyasini alir (bir kere). Geri donmek icin RestoreBackup.
        public bool EnsureBackup(SqlConnection c, SqlTransaction tx)
        {
            using (var cmd = new SqlCommand("SELECT OBJECT_ID('K_MONSTER_ITEM" + BackupSuffix + "')", c, tx))
                if (!(cmd.ExecuteScalar() is DBNull)) return false;

            string sql =
                "SELECT sSid, iMoney, sItem INTO K_MONSTER" + BackupSuffix + " FROM K_MONSTER;" +
                "SELECT * INTO K_MONSTER_ITEM" + BackupSuffix + " FROM K_MONSTER_ITEM;" +
                "SELECT * INTO MAKE_ITEM_GROUP" + BackupSuffix + " FROM MAKE_ITEM_GROUP;";
            using (var cmd = new SqlCommand(sql, c, tx)) cmd.ExecuteNonQuery();
            return true;
        }

        public bool HasBackup()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT OBJECT_ID('K_MONSTER_ITEM" + BackupSuffix + "')", c))
                return !(cmd.ExecuteScalar() is DBNull);
        }

        public void RestoreBackup()
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                string sql =
                    "UPDATE m SET m.iMoney = b.iMoney, m.sItem = b.sItem FROM K_MONSTER m JOIN K_MONSTER" + BackupSuffix + " b ON b.sSid = m.sSid;" +
                    "DELETE FROM K_MONSTER_ITEM; INSERT INTO K_MONSTER_ITEM SELECT * FROM K_MONSTER_ITEM" + BackupSuffix + ";" +
                    "DELETE FROM MAKE_ITEM_GROUP; INSERT INTO MAKE_ITEM_GROUP SELECT * FROM MAKE_ITEM_GROUP" + BackupSuffix + ";";
                using (var cmd = new SqlCommand(sql, c, tx)) cmd.ExecuteNonQuery();
                tx.Commit();
            }
        }

        public short NextFreeTableIndex()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT ISNULL(MAX(sIndex), 0) + 1 FROM K_MONSTER_ITEM", c))
            {
                int next = Convert.ToInt32(cmd.ExecuteScalar());
                if (next > short.MaxValue) throw new InvalidOperationException("Bos drop listesi numarasi kalmadi.");
                return (short)next;
            }
        }

        // Mobun parasini ve drop listesini, listenin satirlarini (ve istenirse bir grubu) tek seferde kaydeder.
        // Hepsi olur ya da hicbiri olmaz (transaction). Ilk kayitta yedek alinir; yedek alindiysa true doner.
        public bool Save(short[] mobSids, int money, DropTable table, int groupNum, int[] groupItems)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                bool backedUp = EnsureBackup(c, tx);

                string inList = string.Join(",", mobSids.Select(x => x.ToString()).ToArray());
                using (var cmd = new SqlCommand("UPDATE K_MONSTER SET iMoney = @m, sItem = @i WHERE sSid IN (" + inList + ")", c, tx))
                {
                    cmd.Parameters.Add("@m", SqlDbType.Int).Value = money;
                    cmd.Parameters.Add("@i", SqlDbType.SmallInt).Value = table.Index;
                    if (cmd.ExecuteNonQuery() < 1) throw new InvalidOperationException("Mob bulunamadi: " + inList);
                }

                if (table.Index != 0)
                {
                    string cols = "", vals = "", sets = "";
                    for (int i = 0; i < SlotCount; i++)
                    {
                        string n = (i + 1).ToString("00");
                        cols += ", iItem" + n + ", sPersent" + n;
                        vals += ", @it" + i + ", @pc" + i;
                        sets += (i > 0 ? ", " : "") + "iItem" + n + " = @it" + i + ", sPersent" + n + " = @pc" + i;
                    }
                    string sql = "IF EXISTS (SELECT 1 FROM K_MONSTER_ITEM WHERE sIndex = @idx) " +
                                 "UPDATE K_MONSTER_ITEM SET " + sets + " WHERE sIndex = @idx " +
                                 "ELSE INSERT INTO K_MONSTER_ITEM (sIndex" + cols + ") VALUES (@idx" + vals + ")";
                    using (var cmd = new SqlCommand(sql, c, tx))
                    {
                        cmd.Parameters.Add("@idx", SqlDbType.SmallInt).Value = table.Index;
                        for (int i = 0; i < SlotCount; i++)
                        {
                            cmd.Parameters.Add("@it" + i, SqlDbType.Int).Value = table.Items[i];
                            cmd.Parameters.Add("@pc" + i, SqlDbType.SmallInt).Value = table.Chances[i];
                        }
                        cmd.ExecuteNonQuery();
                    }
                }

                if (groupItems != null && groupNum > 0)
                {
                    string sets = string.Join(", ", Enumerable.Range(1, GroupSize).Select(i => "iItem_" + i + " = @g" + i).ToArray());
                    using (var cmd = new SqlCommand("UPDATE MAKE_ITEM_GROUP SET " + sets + " WHERE iItemGroupNum = @num", c, tx))
                    {
                        cmd.Parameters.Add("@num", SqlDbType.Int).Value = groupNum;
                        for (int i = 0; i < GroupSize; i++) cmd.Parameters.Add("@g" + (i + 1), SqlDbType.Int).Value = groupItems[i];
                        if (cmd.ExecuteNonQuery() != 1) throw new InvalidOperationException("Esya grubu bulunamadi: " + groupNum);
                    }
                }

                tx.Commit();
                return backedUp;
            }
        }
    }
}
