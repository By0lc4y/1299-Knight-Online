using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Linq;

namespace KOEditor
{
    // Envanterdeki bir yuva (slot). Sunucu her yuva icin 8 bayt (strItem) + 8 bayt seri (strSerial) saklar.
    public class InvSlot
    {
        public int ItemId;
        public short Durability;
        public short Count;
        public long Serial;
        public bool IsEmpty { get { return ItemId == 0; } }
    }

    public class CharInfo
    {
        public string Name;
        public string Account;
        public byte Nation, Race, Authority, Points, Zone;
        public short Class;
        public byte Level, Str, Sta, Dex, Intel, Cha;
        public int Exp, Loyalty, Gold, PX, PZ, PY;
        public byte[] RawItems;   // orijinal strItem baytlari
        public byte[] RawSerials; // orijinal strSerial baytlari
        public byte[] Skill = new byte[9];  // strSkill (sunucu 9 bayt okur): [0] bos skill puani, [5][6][7] agaclar, [8] master
        public InvSlot[] Slots = new InvSlot[Db.SlotTotal];
    }

    public class ItemRow
    {
        public int Num;
        public string Name;
        public byte Kind, Slot, Countable, ReqLevel, Race, ClassReq;
        public short Duration, Damage, Ac, Delay, Range, Weight;
        public byte ItemType, ReqStr, ReqSta, ReqDex, ReqIntel, ReqCha;
        public int SellPrice;
        public int[] Bonus = new int[ItemInfo.Bonuses.Length]; // ItemInfo.Bonuses sirasiyla
        public override string ToString() { return Num + "  " + Name; }
    }

    public class ZoneStart
    {
        public int ZoneId;
        public int KarusX, KarusZ, ElmoX, ElmoZ;
    }

    public class Db
    {
        public const int EquipSlots = 14;   // SLOT_MAX
        public const int BagSlots = 28;     // HAVE_MAX
        public const int SlotTotal = EquipSlots + BagSlots;
        public const int ItemBytes = SlotTotal * 8;
        public const int ItemCountMax = 9999; // ITEMCOUNT_MAX

        private readonly string _cs;
        public string ConnectionString { get { return _cs; } }

        public Db(string server, string user, string password)
        {
            var b = new SqlConnectionStringBuilder();
            b.DataSource = server;
            b.InitialCatalog = "KN_online";
            if (string.IsNullOrEmpty(user)) b.IntegratedSecurity = true;
            else { b.UserID = user; b.Password = password; }
            b.ConnectTimeout = 8;
            _cs = b.ConnectionString;
        }

        private SqlConnection Open()
        {
            var c = new SqlConnection(_cs);
            c.Open();
            return c;
        }

        // Ulke kuleleri: adlar ve ayarlar (db/06_guard_tower.sql ile ayni). Editor baglaninca kendiliginden calisir.
        public void MykoGuardTowerNames()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand(@"UPDATE K_NPC SET strName = 'Human Guard Tower', byGroup = 2, byActType = 0 WHERE sSid = 5300 AND (strName <> 'Human Guard Tower' OR byGroup <> 2 OR byActType <> 0);
UPDATE K_NPC SET strName = 'Karus Guard Tower', byGroup = 1, byActType = 0 WHERE sSid = 5400 AND (strName <> 'Karus Guard Tower' OR byGroup <> 1 OR byActType <> 0);", c))
                cmd.ExecuteNonQuery();
        }

        public void Test()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT COUNT(*) FROM USERDATA", c))
                cmd.ExecuteScalar();
        }

        public List<string> ListCharacters(string filter)
        {
            var list = new List<string>();
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT TOP 1000 strUserId FROM USERDATA WHERE strUserId LIKE @f ORDER BY strUserId", c))
            {
                cmd.Parameters.Add("@f", SqlDbType.VarChar, 30).Value = "%" + (filter ?? "") + "%";
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) list.Add(r.GetString(0).TrimEnd());
            }
            return list;
        }

        public CharInfo Load(string name)
        {
            const string sql = @"SELECT u.Nation, u.Race, u.Class, u.[Level], u.Exp, u.Loyalty, u.Strong, u.Sta, u.Dex,
 u.Intel, u.Cha, u.Authority, u.Points, u.Gold, u.Zone, u.PX, u.PZ, u.PY,
 CAST(u.strItem AS varbinary(400)), CAST(u.strSerial AS varbinary(400)),
 CAST(u.strSkill AS varbinary(10)),
 (SELECT TOP 1 a.strAccountID FROM ACCOUNT_CHAR a WHERE a.strCharID1=u.strUserId OR a.strCharID2=u.strUserId OR a.strCharID3=u.strUserId)
 FROM USERDATA u WHERE u.strUserId=@n";
            using (var c = Open())
            using (var cmd = new SqlCommand(sql, c))
            {
                cmd.Parameters.Add("@n", SqlDbType.VarChar, 21).Value = name;
                using (var r = cmd.ExecuteReader())
                {
                    if (!r.Read()) return null;
                    var ci = new CharInfo();
                    ci.Name = name;
                    ci.Nation = r.GetByte(0); ci.Race = r.GetByte(1); ci.Class = r.GetInt16(2);
                    ci.Level = r.GetByte(3); ci.Exp = r.GetInt32(4); ci.Loyalty = r.GetInt32(5);
                    ci.Str = r.GetByte(6); ci.Sta = r.GetByte(7); ci.Dex = r.GetByte(8);
                    ci.Intel = r.GetByte(9); ci.Cha = r.GetByte(10); ci.Authority = r.GetByte(11);
                    ci.Points = r.GetByte(12); ci.Gold = r.GetInt32(13); ci.Zone = r.GetByte(14);
                    ci.PX = r.GetInt32(15); ci.PZ = r.GetInt32(16); ci.PY = r.GetInt32(17);
                    ci.RawItems = r.IsDBNull(18) ? new byte[0] : (byte[])r[18];
                    ci.RawSerials = r.IsDBNull(19) ? new byte[0] : (byte[])r[19];
                    if (!r.IsDBNull(20)) { var sk = (byte[])r[20]; Array.Copy(sk, ci.Skill, Math.Min(sk.Length, ci.Skill.Length)); }
                    ci.Account = r.IsDBNull(21) ? "" : r.GetString(21).TrimEnd();
                    DecodeSlots(ci);
                    return ci;
                }
            }
        }

        public static void DecodeSlots(CharInfo ci)
        {
            for (int i = 0; i < SlotTotal; i++)
            {
                var s = new InvSlot();
                int o = i * 8;
                if (ci.RawItems.Length >= o + 8)
                {
                    s.ItemId = BitConverter.ToInt32(ci.RawItems, o);
                    s.Durability = BitConverter.ToInt16(ci.RawItems, o + 4);
                    s.Count = BitConverter.ToInt16(ci.RawItems, o + 6);
                }
                if (ci.RawSerials.Length >= o + 8)
                    s.Serial = BitConverter.ToInt64(ci.RawSerials, o);
                if (s.ItemId <= 0) { s.ItemId = 0; s.Durability = 0; s.Count = 0; s.Serial = 0; }
                ci.Slots[i] = s;
            }
        }

        // Orijinal baytlarin uzunlugunu ve 42 yuvadan sonraki kismini korur.
        public static byte[] EncodeItems(CharInfo ci)
        {
            var b = new byte[Math.Max(ci.RawItems.Length, ItemBytes)];
            Array.Copy(ci.RawItems, b, ci.RawItems.Length);
            for (int i = 0; i < SlotTotal; i++)
            {
                var s = ci.Slots[i];
                Array.Copy(BitConverter.GetBytes(s.ItemId), 0, b, i * 8, 4);
                Array.Copy(BitConverter.GetBytes(s.Durability), 0, b, i * 8 + 4, 2);
                Array.Copy(BitConverter.GetBytes(s.Count), 0, b, i * 8 + 6, 2);
            }
            return b;
        }

        public static byte[] EncodeSerials(CharInfo ci)
        {
            var b = new byte[Math.Max(ci.RawSerials.Length, ItemBytes)];
            Array.Copy(ci.RawSerials, b, ci.RawSerials.Length);
            for (int i = 0; i < SlotTotal; i++)
                Array.Copy(BitConverter.GetBytes(ci.Slots[i].Serial), 0, b, i * 8, 8);
            return b;
        }

        public bool IsOnline(string name)
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT COUNT(*) FROM CURRENTUSER WHERE strCharID=@n", c))
            {
                cmd.Parameters.Add("@n", SqlDbType.VarChar, 21).Value = name;
                return Convert.ToInt32(cmd.ExecuteScalar()) > 0;
            }
        }

        public void Save(CharInfo ci)
        {
            const string sql = @"UPDATE USERDATA SET [Level]=@lv, Exp=@exp, Loyalty=@np, Strong=@str, Sta=@sta, Dex=@dex,
 Intel=@int, Cha=@cha, Authority=@auth, Points=@pts, Gold=@gold, Zone=@zone, PX=@px, PZ=@pz, PY=@py,
 strItem=CAST(@items AS varchar(400)), strSerial=CAST(@ser AS varchar(400)), Class=@cls, strSkill=CAST(@skill AS varchar(10)), UpdateTime=GETDATE()
 WHERE strUserId=@n";
            using (var c = Open())
            using (var cmd = new SqlCommand(sql, c))
            {
                var p = cmd.Parameters;
                p.Add("@lv", SqlDbType.TinyInt).Value = ci.Level;
                p.Add("@exp", SqlDbType.Int).Value = ci.Exp;
                p.Add("@np", SqlDbType.Int).Value = ci.Loyalty;
                p.Add("@str", SqlDbType.TinyInt).Value = ci.Str;
                p.Add("@sta", SqlDbType.TinyInt).Value = ci.Sta;
                p.Add("@dex", SqlDbType.TinyInt).Value = ci.Dex;
                p.Add("@int", SqlDbType.TinyInt).Value = ci.Intel;
                p.Add("@cha", SqlDbType.TinyInt).Value = ci.Cha;
                p.Add("@auth", SqlDbType.TinyInt).Value = ci.Authority;
                p.Add("@pts", SqlDbType.TinyInt).Value = ci.Points;
                p.Add("@gold", SqlDbType.Int).Value = ci.Gold;
                p.Add("@zone", SqlDbType.TinyInt).Value = ci.Zone;
                p.Add("@px", SqlDbType.Int).Value = ci.PX;
                p.Add("@pz", SqlDbType.Int).Value = ci.PZ;
                p.Add("@py", SqlDbType.Int).Value = ci.PY;
                p.Add("@items", SqlDbType.VarBinary, 400).Value = EncodeItems(ci);
                p.Add("@ser", SqlDbType.VarBinary, 400).Value = EncodeSerials(ci);
                p.Add("@cls", SqlDbType.SmallInt).Value = ci.Class;
                p.Add("@skill", SqlDbType.VarBinary, 10).Value = ci.Skill;
                p.Add("@n", SqlDbType.VarChar, 21).Value = ci.Name;
                if (cmd.ExecuteNonQuery() != 1) throw new Exception("Karakter bulunamadi: " + ci.Name);
            }
        }

        public List<ItemRow> SearchItems(string text, int[] kinds) { return SearchItems(text, kinds, -1, 1, 500); }

        // bonus >= 0 ise sadece o ozelligi en az minBonus olan esyalar, en yuksekten baslayarak. limit 0 = hepsi
        public List<ItemRow> SearchItems(string text, int[] kinds, int bonus, int minBonus, int limit = 500)
        {
            var list = new List<ItemRow>();
            string bcol = bonus >= 0 && bonus < ItemInfo.Bonuses.Length ? ItemInfo.Bonuses[bonus].Column : null;
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT " + (limit > 0 ? "TOP " + limit + " " : "") + ItemCols + " FROM ITEM " +
                "WHERE (strName LIKE @t OR CAST(Num AS varchar(12)) LIKE @t)" +
                (kinds != null && kinds.Length > 0 ? " AND Kind IN (" + string.Join(",", kinds.Select(k => k.ToString()).ToArray()) + ")" : "") +
                (bcol != null ? " AND [" + bcol + "] >= @mb" : "") +
                (bcol != null ? " ORDER BY [" + bcol + "] DESC, Num" : " ORDER BY Num"), c))
            {
                cmd.Parameters.Add("@t", SqlDbType.VarChar, 60).Value = "%" + (text ?? "") + "%";
                cmd.Parameters.Add("@mb", SqlDbType.Int).Value = Math.Max(1, minBonus);
                using (var r = cmd.ExecuteReader())
                    while (r.Read()) list.Add(ReadItem(r));
            }
            return list;
        }

        public Dictionary<int, ItemRow> GetItems(IEnumerable<int> ids)
        {
            var d = new Dictionary<int, ItemRow>();
            var arr = ids.Where(x => x > 0).Distinct().ToArray();
            if (arr.Length == 0) return d;
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT " + ItemCols + " FROM ITEM WHERE Num IN (" +
                string.Join(",", arr.Select(x => x.ToString()).ToArray()) + ")", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read()) { var it = ReadItem(r); d[it.Num] = it; }
            return d;
        }

        static readonly string ItemCols = "Num, strName, Kind, Slot, Countable, Duration, ReqLevel, Race, Class, Damage, Ac, Delay, " +
            string.Join(", ", ItemInfo.Bonuses.Select(b => "[" + b.Column + "]").ToArray()) +
            ", [Range], Weight, ItemType, ReqStr, ReqSta, ReqDex, ReqIntel, ReqCha, SellPrice";

        private static ItemRow ReadItem(SqlDataReader r)
        {
            var it = new ItemRow
            {
                Num = r.GetInt32(0), Name = r.GetString(1).TrimEnd(), Kind = r.GetByte(2),
                Slot = r.GetByte(3), Countable = r.GetByte(4), Duration = r.GetInt16(5),
                ReqLevel = r.GetByte(6), Race = r.GetByte(7), ClassReq = r.GetByte(8),
                Damage = r.GetInt16(9), Ac = r.GetInt16(10), Delay = r.GetInt16(11)
            };
            for (int i = 0; i < it.Bonus.Length; i++) it.Bonus[i] = Convert.ToInt32(r.GetValue(12 + i));
            int o = 12 + it.Bonus.Length;
            it.Range = Convert.ToInt16(r.GetValue(o)); it.Weight = Convert.ToInt16(r.GetValue(o + 1));
            it.ItemType = Convert.ToByte(r.GetValue(o + 2)); it.ReqStr = Convert.ToByte(r.GetValue(o + 3));
            it.ReqSta = Convert.ToByte(r.GetValue(o + 4)); it.ReqDex = Convert.ToByte(r.GetValue(o + 5));
            it.ReqIntel = Convert.ToByte(r.GetValue(o + 6)); it.ReqCha = Convert.ToByte(r.GetValue(o + 7));
            it.SellPrice = Convert.ToInt32(r.GetValue(o + 8));
            return it;
        }

        public List<ZoneStart> GetZones()
        {
            var list = new List<ZoneStart>();
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT ZoneID, sKarusX, sKarusZ, sElmoradX, sElmoradZ FROM START_POSITION ORDER BY ZoneID", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read())
                    list.Add(new ZoneStart
                    {
                        ZoneId = r.GetInt16(0), KarusX = r.GetInt16(1), KarusZ = r.GetInt16(2),
                        ElmoX = r.GetInt16(3), ElmoZ = r.GetInt16(4)
                    });
            return list;
        }
    }
}
