using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Linq;

namespace KOEditor
{
    // Mob / NPC dogma yerleri. AIServer bunlari acilista K_NPCPOS tablosundan okur
    // (AIServerApp::LoadNpcPosTable). Her satir bir "spawn grubu"dur:
    //   LeftX..RightX / TopZ..BottomZ : moblarin rastgele dogdugu alan (metre)
    //   LimitMinX..LimitMaxX / LimitMinZ..LimitMaxZ : moblarin gezebildigi alan
    //   NumNPC  : bu alanda kac tane
    //   RegTime : olunce kac saniyede yeniden dogar (15'ten az ise sunucu 30 yapar)
    //   ActType : < 100 ise K_MONSTER (mob), >= 100 ise K_NPC (NPC / tuccar / bekci)
    //   DotCnt + path : yuruyus yolu (4 haneli X, 4 haneli Z, ... ) hareket tipi 2 ve uzeri icin
    // Tabloda birincil anahtar yok, o yuzden bir bolge kaydedilirken o bolgenin satirlari silinip
    // ekrandakiler yeniden yazilir (tek transaction, ya hepsi ya hicbiri).
    public class SpawnRow
    {
        public short ZoneId;
        public int NpcId;
        public byte ActType, RegenType, DungeonFamily, SpecialType, TrapNumber;
        public int LeftX, TopZ, RightX, BottomZ;
        public int LimitMinZ, LimitMinX, LimitMaxX, LimitMaxZ;
        public byte NumNpc;
        public short RegTime;
        public int Direction;
        public byte DotCnt;
        public string Path; // null olabilir

        public bool IsNpc { get { return ActType >= 100; } }
        public int MinX { get { return Math.Min(LeftX, RightX); } }
        public int MaxX { get { return Math.Max(LeftX, RightX); } }
        public int MinZ { get { return Math.Min(TopZ, BottomZ); } }
        public int MaxZ { get { return Math.Max(TopZ, BottomZ); } }

        public SpawnRow Clone() { return (SpawnRow)MemberwiseClone(); }

        // Tum alani (dogma alani, gezme alani ve yuruyus yolu) birlikte kaydirir.
        public void Move(int dx, int dz)
        {
            LeftX += dx; RightX += dx; LimitMinX += dx; LimitMaxX += dx;
            TopZ += dz; BottomZ += dz; LimitMinZ += dz; LimitMaxZ += dz;
            Path = ShiftPath(Path, DotCnt, dx, dz);
        }

        // Dogma alanini degistirir; gezme alani ayni pay ile genisler/daralir.
        public void SetArea(int minX, int minZ, int maxX, int maxZ)
        {
            int padL = MinX - Math.Min(LimitMinX, LimitMaxX), padR = Math.Max(LimitMinX, LimitMaxX) - MaxX;
            int padB = MinZ - Math.Min(LimitMinZ, LimitMaxZ), padT = Math.Max(LimitMinZ, LimitMaxZ) - MaxZ;
            padL = Math.Max(0, padL); padR = Math.Max(0, padR); padB = Math.Max(0, padB); padT = Math.Max(0, padT);
            // Orijinal yon (Left > Right gibi) korunur, sunucu iki yonu de kabul eder.
            if (LeftX <= RightX) { LeftX = minX; RightX = maxX; } else { LeftX = maxX; RightX = minX; }
            if (TopZ <= BottomZ) { TopZ = minZ; BottomZ = maxZ; } else { TopZ = maxZ; BottomZ = minZ; }
            LimitMinX = minX - padL; LimitMaxX = maxX + padR;
            LimitMinZ = minZ - padB; LimitMaxZ = maxZ + padT;
        }

        static string ShiftPath(string path, int dots, int dx, int dz)
        {
            if (string.IsNullOrEmpty(path) || dots <= 0) return path;
            var p = path.Trim();
            if (p.Length < dots * 8) return path;
            var sb = new System.Text.StringBuilder();
            for (int i = 0; i < dots; i++)
            {
                int x, z;
                if (!int.TryParse(p.Substring(i * 8, 4), out x) || !int.TryParse(p.Substring(i * 8 + 4, 4), out z)) return path;
                x = Math.Max(0, Math.Min(9999, x + dx));
                z = Math.Max(0, Math.Min(9999, z + dz));
                sb.Append(x.ToString("0000")).Append(z.ToString("0000"));
            }
            sb.Append(p.Substring(dots * 8));
            return sb.ToString();
        }
    }

    public class SpawnHit
    {
        public short ZoneId;
        public int NpcId, X, Z, Count;
        public bool IsNpc;
    }

    public class ZoneRow
    {
        public short ZoneNo;
        public string Name, MapFile;
        public override string ToString() { return ZoneNo + "  " + (string.IsNullOrEmpty(Name) ? MapFile : Name); }
    }

    public class NpcName
    {
        public short Sid;
        public string Name;
        public short Level;
        public bool IsNpc;
        public override string ToString() { return Sid + "  " + Name + (IsNpc ? "  (NPC)" : "  (sv " + Level + ")"); }
    }

    public class SpawnDb
    {
        const string Backup = "K_NPCPOS_YEDEK_MYKO";
        const string Cols = "ZoneID, NpcID, ActType, RegenType, DungeonFamily, SpecialType, TrapNumber, LeftX, TopZ, RightX, BottomZ, " +
                            "LimitMinZ, LimitMinX, LimitMaxX, LimitMaxZ, NumNPC, RegTime, byDirection, DotCnt, path";
        public const int RegTimeMin = 15;

        readonly string _cs;
        public SpawnDb(string cs) { _cs = cs; }

        SqlConnection Open() { var c = new SqlConnection(_cs); c.Open(); return c; }

        public List<ZoneRow> GetZones()
        {
            var list = new List<ZoneRow>();
            using (var c = Open())
            using (var cmd = new SqlCommand(
                "SELECT z.ZoneNo, z.bz, z.strZoneName FROM ZONE_INFO z ORDER BY CASE WHEN z.ZoneNo = 21 THEN 0 ELSE 1 END, z.ZoneNo", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read())
                    list.Add(new ZoneRow { ZoneNo = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).Trim(), MapFile = r.GetString(2).Trim() });
            return list;
        }

        // K_MONSTER ve K_NPC isimleri (ayni numara ikisinde de olabilir, o yuzden ayri sozluk)
        public void LoadNames(Dictionary<short, NpcName> mobs, Dictionary<short, NpcName> npcs)
        {
            mobs.Clear(); npcs.Clear();
            using (var c = Open())
            {
                using (var cmd = new SqlCommand("SELECT sSid, strName, sLevel FROM K_MONSTER", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var n = new NpcName { Sid = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).TrimEnd(), Level = r.GetInt16(2) };
                        mobs[n.Sid] = n;
                    }
                using (var cmd = new SqlCommand("SELECT sSid, strName, sLevel FROM K_NPC", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var n = new NpcName { Sid = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).TrimEnd(), Level = r.GetInt16(2), IsNpc = true };
                        npcs[n.Sid] = n;
                    }
            }
        }

        // NPC gorunumleri: karakter seklindeki NPC'ler (kapi / ors gibi nesne NPC'ler haric) ve gorunum numaralari (sPid)
        public List<object[]> NpcLooks()
        {
            var l = new List<object[]>();
            using (var c = Open())
            using (var cmd = new SqlCommand(@"SELECT n.sSid, n.strName, n.sPid FROM K_NPC n
 WHERE NOT EXISTS (SELECT 1 FROM K_NPCPOS p WHERE p.NpcID = n.sSid AND p.ActType >= 100 AND p.SpecialType <> 0)
 ORDER BY n.strName, n.sSid", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read())
                    l.Add(new object[] { Convert.ToInt32(r.GetValue(0)), r.IsDBNull(1) ? "" : r.GetString(1).TrimEnd(), Convert.ToInt32(r.GetValue(2)) });
            return l;
        }

        // Bir NPC'nin gorunumunu baska bir NPC'ninkiyle degistirir (K_NPC.sPid). Ilk degisiklikte eski deger
        // MYKO_NPC_GORUNUM_YEDEK tablosuna yazilir. Sunucu yeniden baslayinca gecerli olur.
        public void SetNpcLook(int sid, int pid)
        {
            using (var c = Open())
            using (var cmd = new SqlCommand(@"IF OBJECT_ID('dbo.MYKO_NPC_GORUNUM_YEDEK', 'U') IS NULL
 CREATE TABLE dbo.MYKO_NPC_GORUNUM_YEDEK (sSid smallint NOT NULL PRIMARY KEY, sPid smallint NOT NULL);
IF NOT EXISTS (SELECT 1 FROM MYKO_NPC_GORUNUM_YEDEK WHERE sSid = @s)
 INSERT INTO MYKO_NPC_GORUNUM_YEDEK (sSid, sPid) SELECT sSid, sPid FROM K_NPC WHERE sSid = @s;
UPDATE K_NPC SET sPid = @p WHERE sSid = @s;", c))
            {
                cmd.Parameters.AddWithValue("@s", (short)sid);
                cmd.Parameters.AddWithValue("@p", (short)pid);
                cmd.ExecuteNonQuery();
            }
        }

        // Tum bolgelerdeki spawnlar (tum haritalarda arama icin): bolge, numara, tur, orta nokta
        public List<SpawnHit> FindAll()
        {
            var list = new List<SpawnHit>();
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT ZoneID, NpcID, ActType, LeftX, TopZ, RightX, BottomZ, NumNPC FROM K_NPCPOS", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read())
                    list.Add(new SpawnHit
                    {
                        ZoneId = r.GetInt16(0), NpcId = r.GetInt32(1), IsNpc = r.GetByte(2) >= 100,
                        X = (r.GetInt32(3) + r.GetInt32(5)) / 2, Z = (r.GetInt32(4) + r.GetInt32(6)) / 2, Count = r.GetByte(7)
                    });
            return list;
        }

        public List<SpawnRow> GetZone(short zone)
        {
            var list = new List<SpawnRow>();
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT " + Cols + " FROM K_NPCPOS WHERE ZoneID = @z", c))
            {
                cmd.Parameters.Add("@z", SqlDbType.SmallInt).Value = zone;
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                        list.Add(new SpawnRow
                        {
                            ZoneId = r.GetInt16(0), NpcId = r.GetInt32(1), ActType = r.GetByte(2), RegenType = r.GetByte(3),
                            DungeonFamily = r.GetByte(4), SpecialType = r.GetByte(5), TrapNumber = r.GetByte(6),
                            LeftX = r.GetInt32(7), TopZ = r.GetInt32(8), RightX = r.GetInt32(9), BottomZ = r.GetInt32(10),
                            LimitMinZ = r.GetInt32(11), LimitMinX = r.GetInt32(12), LimitMaxX = r.GetInt32(13), LimitMaxZ = r.GetInt32(14),
                            NumNpc = r.GetByte(15), RegTime = r.GetInt16(16), Direction = r.GetInt32(17), DotCnt = r.GetByte(18),
                            Path = r.IsDBNull(19) ? null : r.GetString(19)
                        });
            }
            return list;
        }

        public bool HasBackup()
        {
            using (var c = Open())
            using (var cmd = new SqlCommand("SELECT OBJECT_ID('" + Backup + "')", c))
                return !(cmd.ExecuteScalar() is DBNull);
        }

        bool EnsureBackup(SqlConnection c, SqlTransaction tx)
        {
            using (var cmd = new SqlCommand("SELECT OBJECT_ID('" + Backup + "')", c, tx))
                if (!(cmd.ExecuteScalar() is DBNull)) return false;
            using (var cmd = new SqlCommand("SELECT * INTO " + Backup + " FROM K_NPCPOS", c, tx)) cmd.ExecuteNonQuery();
            return true;
        }

        // Bolgenin tum satirlarini ekrandakilerle degistirir. Ilk kayitta tum tablonun yedegi alinir (true doner).
        public bool SaveZone(short zone, IList<SpawnRow> rows)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                bool backedUp = EnsureBackup(c, tx);
                using (var cmd = new SqlCommand("DELETE FROM K_NPCPOS WHERE ZoneID = @z", c, tx))
                {
                    cmd.Parameters.Add("@z", SqlDbType.SmallInt).Value = zone;
                    cmd.ExecuteNonQuery();
                }
                using (var cmd = new SqlCommand("INSERT INTO K_NPCPOS (" + Cols + ") VALUES (@z, @npc, @act, @rt, @df, @st, @tn, @lx, @tz, @rx, @bz, " +
                                                "@lminz, @lminx, @lmaxx, @lmaxz, @num, @reg, @dir, @dot, @path)", c, tx))
                {
                    var p = cmd.Parameters;
                    p.Add("@z", SqlDbType.SmallInt); p.Add("@npc", SqlDbType.Int); p.Add("@act", SqlDbType.TinyInt);
                    p.Add("@rt", SqlDbType.TinyInt); p.Add("@df", SqlDbType.TinyInt); p.Add("@st", SqlDbType.TinyInt); p.Add("@tn", SqlDbType.TinyInt);
                    p.Add("@lx", SqlDbType.Int); p.Add("@tz", SqlDbType.Int); p.Add("@rx", SqlDbType.Int); p.Add("@bz", SqlDbType.Int);
                    p.Add("@lminz", SqlDbType.Int); p.Add("@lminx", SqlDbType.Int); p.Add("@lmaxx", SqlDbType.Int); p.Add("@lmaxz", SqlDbType.Int);
                    p.Add("@num", SqlDbType.TinyInt); p.Add("@reg", SqlDbType.SmallInt); p.Add("@dir", SqlDbType.Int); p.Add("@dot", SqlDbType.TinyInt);
                    p.Add("@path", SqlDbType.Text);
                    foreach (var s in rows)
                    {
                        p["@z"].Value = zone; p["@npc"].Value = s.NpcId; p["@act"].Value = s.ActType;
                        p["@rt"].Value = s.RegenType; p["@df"].Value = s.DungeonFamily; p["@st"].Value = s.SpecialType; p["@tn"].Value = s.TrapNumber;
                        p["@lx"].Value = s.LeftX; p["@tz"].Value = s.TopZ; p["@rx"].Value = s.RightX; p["@bz"].Value = s.BottomZ;
                        p["@lminz"].Value = s.LimitMinZ; p["@lminx"].Value = s.LimitMinX; p["@lmaxx"].Value = s.LimitMaxX; p["@lmaxz"].Value = s.LimitMaxZ;
                        p["@num"].Value = s.NumNpc; p["@reg"].Value = s.RegTime; p["@dir"].Value = s.Direction; p["@dot"].Value = s.DotCnt;
                        p["@path"].Value = (object)s.Path ?? DBNull.Value;
                        cmd.ExecuteNonQuery();
                    }
                }
                tx.Commit();
                return backedUp;
            }
        }

        // Sadece bu bolgeyi yedekteki (editorle ilk kayittan onceki) haline dondurur.
        public void RestoreZone(short zone)
        {
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                using (var cmd = new SqlCommand("DELETE FROM K_NPCPOS WHERE ZoneID = @z; " +
                                                "INSERT INTO K_NPCPOS (" + Cols + ") SELECT " + Cols + " FROM " + Backup + " WHERE ZoneID = @z", c, tx))
                {
                    cmd.Parameters.Add("@z", SqlDbType.SmallInt).Value = zone;
                    cmd.ExecuteNonQuery();
                }
                tx.Commit();
            }
        }
    }
}
