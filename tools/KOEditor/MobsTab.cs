using System;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace KOEditor
{
    public class MobInfo
    {
        public bool IsNpc;
        public short Sid, Level;
        public string Name;
        public int Hp, Money;
        public short DropTable;
        public string Zones = "";   // "21 Moradon x8, 1 ... x2"
        public int Spawned;         // tum haritalarda toplam
    }

    public class BossRow
    {
        public short Zone, Sid, Level;
        public string ZoneName, Name;
        public int Hp, Rows, Count;
        public bool Suggested;
    }

    // Mob / NPC listesi ve "ayni bostan haritada 1 tane" ayari
    public class MobListDb
    {
        const string SpawnBackup = "K_NPCPOS_YEDEK_MYKO"; // Harita sekmesiyle ayni yedek
        readonly string _cs;
        public MobListDb(string cs) { _cs = cs; }
        SqlConnection Open() { var c = new SqlConnection(_cs); c.Open(); return c; }

        Dictionary<short, string> ZoneNames(SqlConnection c)
        {
            var d = new Dictionary<short, string>();
            using (var cmd = new SqlCommand("SELECT ZoneNo, ISNULL(bz, strZoneName) FROM ZONE_INFO", c))
            using (var r = cmd.ExecuteReader())
                while (r.Read()) d[r.GetInt16(0)] = r.IsDBNull(1) ? "" : r.GetString(1).Trim();
            return d;
        }

        public List<MobInfo> ListAll()
        {
            var list = new List<MobInfo>();
            using (var c = Open())
            {
                var zn = ZoneNames(c);
                var spawns = new Dictionary<string, List<string>>();
                var totals = new Dictionary<string, int>();
                using (var cmd = new SqlCommand("SELECT CASE WHEN ActType >= 100 THEN 1 ELSE 0 END, NpcID, ZoneID, SUM(CAST(NumNPC AS int)) FROM K_NPCPOS " +
                                                "GROUP BY CASE WHEN ActType >= 100 THEN 1 ELSE 0 END, NpcID, ZoneID ORDER BY 2, 3", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        string key = r.GetInt32(0) + ":" + r.GetInt32(1);
                        short z = r.GetInt16(2);
                        int n = r.GetInt32(3);
                        string zname; zn.TryGetValue(z, out zname);
                        if (!spawns.ContainsKey(key)) { spawns[key] = new List<string>(); totals[key] = 0; }
                        spawns[key].Add(z + (string.IsNullOrEmpty(zname) ? "" : " " + zname) + " x" + n);
                        totals[key] += n;
                    }
                foreach (var t in new[] { "K_MONSTER", "K_NPC" })
                {
                    bool npc = t == "K_NPC";
                    using (var cmd = new SqlCommand("SELECT sSid, strName, sLevel, iHpPoint, iMoney, sItem FROM " + t + " ORDER BY sSid", c))
                    using (var r = cmd.ExecuteReader())
                        while (r.Read())
                        {
                            var m = new MobInfo
                            {
                                IsNpc = npc, Sid = r.GetInt16(0), Name = r.IsDBNull(1) ? "" : r.GetString(1).Trim(),
                                Level = Convert.ToInt16(r.GetValue(2)), Hp = Convert.ToInt32(r.GetValue(3)), Money = Convert.ToInt32(r.GetValue(4)),
                                DropTable = Convert.ToInt16(r.GetValue(5))
                            };
                            string key = (npc ? 1 : 0) + ":" + m.Sid;
                            if (spawns.ContainsKey(key)) { m.Zones = string.Join(", ", spawns[key].ToArray()); m.Spawned = totals[key]; }
                            list.Add(m);
                        }
                }
            }
            return list;
        }

        static readonly string[] BossWords = { "king", "queen", "leader", "founder", "boss", "lord", "emperor" };
        static readonly string[] KnownBosses = { "talos", "samma", "shaula", "lesath", "dragon tooth", "lobo", "lupus", "lycaon",
            "kekurikekukaka", "death mare", "atross", "attila", "orc bandit officer" };

        // Ayni haritada birden fazla dogan guclu moblar. Suggested = buyuk ihtimalle bos (isim / can).
        public List<BossRow> BossCandidates()
        {
            var list = new List<BossRow>();
            using (var c = Open())
            {
                var zn = ZoneNames(c);
                using (var cmd = new SqlCommand(
                    "SELECT p.ZoneID, m.sSid, RTRIM(m.strName), m.sLevel, m.iHpPoint, COUNT(*), SUM(CAST(p.NumNPC AS int)) " +
                    "FROM K_NPCPOS p JOIN K_MONSTER m ON m.sSid = p.NpcID WHERE p.ActType < 100 " +
                    "GROUP BY p.ZoneID, m.sSid, m.strName, m.sLevel, m.iHpPoint HAVING SUM(CAST(p.NumNPC AS int)) > 1 AND m.iHpPoint >= 5000 " +
                    "ORDER BY m.iHpPoint DESC, p.ZoneID", c))
                using (var r = cmd.ExecuteReader())
                    while (r.Read())
                    {
                        var b = new BossRow
                        {
                            Zone = r.GetInt16(0), Sid = r.GetInt16(1), Name = r.IsDBNull(2) ? "" : r.GetString(2), Level = Convert.ToInt16(r.GetValue(3)),
                            Hp = Convert.ToInt32(r.GetValue(4)), Rows = r.GetInt32(5), Count = r.GetInt32(6)
                        };
                        string zname; zn.TryGetValue(b.Zone, out zname); b.ZoneName = zname ?? "";
                        string n = b.Name.ToLowerInvariant();
                        b.Suggested = BossWords.Any(w => n.Contains(w)) || KnownBosses.Contains(n) || b.Hp >= 100000;
                        list.Add(b);
                    }
            }
            return list;
        }

        // Her secilen (harita, mob) icin tek dogma satiri birakir ve sayisini 1 yapar. Ilk seferde K_NPCPOS yedeklenir.
        public int LimitToOne(IEnumerable<BossRow> rows, out bool backedUp)
        {
            int n = 0;
            using (var c = Open())
            using (var tx = c.BeginTransaction())
            {
                using (var cmd = new SqlCommand("IF OBJECT_ID('" + SpawnBackup + "') IS NULL BEGIN SELECT * INTO " + SpawnBackup +
                                                " FROM K_NPCPOS; SELECT 1 END ELSE SELECT 0", c, tx))
                    backedUp = Convert.ToInt32(cmd.ExecuteScalar()) == 1;
                foreach (var b in rows)
                {
                    using (var cmd = new SqlCommand(
                        ";WITH x AS (SELECT ROW_NUMBER() OVER (ORDER BY NumNPC DESC, LeftX, TopZ) rn FROM K_NPCPOS WHERE ZoneID = @z AND NpcID = @n AND ActType < 100) " +
                        "DELETE FROM x WHERE rn > 1; UPDATE K_NPCPOS SET NumNPC = 1 WHERE ZoneID = @z AND NpcID = @n AND ActType < 100;", c, tx))
                    {
                        cmd.Parameters.Add("@z", SqlDbType.SmallInt).Value = b.Zone;
                        cmd.Parameters.Add("@n", SqlDbType.Int).Value = (int)b.Sid;
                        cmd.ExecuteNonQuery();
                        n++;
                    }
                }
                tx.Commit();
            }
            return n;
        }
    }

    // "Moblar" sekmesi: tum mob / NPC numaralari ve isimleri + boslari haritada 1 taneye indirme
    public class MobsTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);

        MobListDb _db;
        List<MobInfo> _all = new List<MobInfo>();
        List<MobInfo> _shown = new List<MobInfo>();
        ListView lvMobs, lvBoss;
        TextBox tbSearch;
        ComboBox cbKind;
        Label lblInfo, lblBoss;

        public MobsTab() : base("  Mob Listesi / Boslar  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;

            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 38, BackColor = PanelBg, Padding = new Padding(6, 6, 6, 0), WrapContents = false };
            top.Controls.Add(new Label { Text = "Ara (isim / no / harita):", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            tbSearch = new TextBox { Width = 200 };
            tbSearch.TextChanged += (s, e) => Filter();
            top.Controls.Add(tbSearch);
            cbKind = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 150, Margin = new Padding(10, 3, 0, 0) };
            cbKind.Items.AddRange(new object[] { "Mob + NPC", "Sadece moblar", "Sadece NPC'ler", "Sadece haritada olanlar" });
            cbKind.SelectedIndex = 0;
            cbKind.SelectedIndexChanged += (s, e) => Filter();
            top.Controls.Add(cbKind);
            var bExp = Btn("Listeyi dosyaya kaydet (.txt)", 210); bExp.Margin = new Padding(20, 0, 0, 0); bExp.Click += (s, e) => Export();
            top.Controls.Add(bExp);
            var bRef = Btn("Yenile", 70); bRef.Click += (s, e) => Reload(); top.Controls.Add(bRef);

            lvMobs = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, HideSelection = false, VirtualMode = true,
                BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvMobs.Columns.Add("Tur", 50); lvMobs.Columns.Add("No (ID)", 70); lvMobs.Columns.Add("Ad", 200); lvMobs.Columns.Add("Sv", 40);
            lvMobs.Columns.Add("Can (HP)", 80); lvMobs.Columns.Add("Para", 60); lvMobs.Columns.Add("Drop list.", 70); lvMobs.Columns.Add("Oyunda", 60);
            lvMobs.Columns.Add("Hangi haritada kac tane", 600);
            lvMobs.RetrieveVirtualItem += (s, e) => e.Item = Row(e.ItemIndex);

            // Alt: boslar
            var boss = new Panel { Dock = DockStyle.Bottom, Height = 290, BackColor = Color.FromArgb(40, 36, 32), Padding = new Padding(6) };
            var bt = new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold),
                Text = "BOSLAR: AYNI HARITADA 1 TANE  (haritada birden fazla dogan guclu moblar; isaretliler 1 taneye iner)" };
            lvBoss = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, CheckBoxes = true, HideSelection = false,
                BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvBoss.Columns.Add("Mob", 200); lvBoss.Columns.Add("No", 60); lvBoss.Columns.Add("Sv", 40); lvBoss.Columns.Add("Can", 80);
            lvBoss.Columns.Add("Harita", 200); lvBoss.Columns.Add("Simdi kac tane", 100); lvBoss.Columns.Add("Dogma yeri", 80);
            var bb = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 38, WrapContents = false, Padding = new Padding(0, 4, 0, 0) };
            var bApply = Btn("Isaretlileri 1 taneye indir", 220); bApply.Click += (s, e) => ApplyBoss(); bb.Controls.Add(bApply);
            var bAll = Btn("Hepsini isaretle", 130); bAll.Click += (s, e) => { foreach (ListViewItem li in lvBoss.Items) li.Checked = true; }; bb.Controls.Add(bAll);
            var bNone = Btn("Hicbiri", 80); bNone.Click += (s, e) => { foreach (ListViewItem li in lvBoss.Items) li.Checked = false; }; bb.Controls.Add(bNone);
            var bSug = Btn("Onerilenler", 110); bSug.Click += (s, e) => { foreach (ListViewItem li in lvBoss.Items) li.Checked = ((BossRow)li.Tag).Suggested; }; bb.Controls.Add(bSug);
            lblBoss = new Label { Dock = DockStyle.Bottom, Height = 34, ForeColor = Color.DarkGray,
                Text = "Isim (King, Queen, Leader ...) ya da cok yuksek can ile bos olduklari tahmin edilenler isaretli gelir; kontrol et. " +
                       "Ilk degisiklikte K_NPCPOS yedeklenir; Harita sekmesindeki 'orijinale dondur' geri alir. AI sunucusu yeniden baslayinca gecerli." };
            boss.Controls.Add(lvBoss);
            boss.Controls.Add(bt);
            boss.Controls.Add(lblBoss);
            boss.Controls.Add(bb);

            lblInfo = new Label { Dock = DockStyle.Bottom, Height = 24, TextAlign = ContentAlignment.MiddleLeft, BackColor = PanelBg, Text = "Once ustten 'Baglan'." };

            Controls.Add(lvMobs);
            Controls.Add(boss);
            Controls.Add(top);
            Controls.Add(lblInfo);
        }

        static Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 28, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        public void SetDb(Db db)
        {
            _db = db == null ? null : new MobListDb(db.ConnectionString);
            Reload();
        }

        void Reload()
        {
            _all = new List<MobInfo>(); lvBoss.Items.Clear();
            if (_db == null) { Filter(); return; }
            try
            {
                _all = _db.ListAll();
                Filter();
                lvBoss.BeginUpdate();
                foreach (var b in _db.BossCandidates())
                    lvBoss.Items.Add(new ListViewItem(new[] { b.Name, b.Sid.ToString(), b.Level.ToString(), b.Hp.ToString("N0"),
                        b.Zone + " " + b.ZoneName, b.Count.ToString(), b.Rows.ToString() }) { Tag = b, Checked = b.Suggested });
                lvBoss.EndUpdate();
            }
            catch (Exception ex) { lvBoss.EndUpdate(); lblInfo.Text = "Okunamadi: " + ex.Message; }
        }

        void Filter()
        {
            string f = tbSearch.Text.Trim();
            int k = cbKind.SelectedIndex;
            _shown = _all.Where(m =>
                (k == 0 || (k == 1 && !m.IsNpc) || (k == 2 && m.IsNpc) || (k == 3 && m.Spawned > 0)) &&
                (f.Length == 0 || m.Sid.ToString() == f || m.Name.IndexOf(f, StringComparison.OrdinalIgnoreCase) >= 0 ||
                 m.Zones.IndexOf(f, StringComparison.OrdinalIgnoreCase) >= 0)).ToList();
            lvMobs.VirtualListSize = _shown.Count;
            lvMobs.Invalidate();
            lblInfo.Text = _shown.Count + " kayit (toplam " + _all.Count(x => !x.IsNpc) + " mob, " + _all.Count(x => x.IsNpc) + " NPC). " +
                           "GM komutu: +mr <No> ile mob cagirilir.";
        }

        ListViewItem Row(int i)
        {
            if (i < 0 || i >= _shown.Count) return new ListViewItem("");
            var m = _shown[i];
            var li = new ListViewItem(new[] { m.IsNpc ? "NPC" : "Mob", m.Sid.ToString(), m.Name, m.Level.ToString(), m.Hp.ToString("N0"),
                m.IsNpc ? "" : m.Money.ToString(), m.IsNpc ? "" : m.DropTable.ToString(), m.Spawned > 0 ? m.Spawned.ToString() : "-", m.Zones });
            if (m.IsNpc) li.ForeColor = Color.FromArgb(120, 190, 255);
            return li;
        }

        void Export()
        {
            if (_all.Count == 0) { lblInfo.Text = "Liste bos. Once 'Baglan'."; return; }
            using (var d = new SaveFileDialog { FileName = "Mob_Listesi.txt", Filter = "Metin (*.txt)|*.txt" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                File.WriteAllText(d.FileName, BuildText(_shown), Encoding.UTF8);
                lblInfo.Text = _shown.Count + " kayit yazildi: " + d.FileName;
            }
        }

        public static string BuildText(IEnumerable<MobInfo> rows)
        {
            var sb = new StringBuilder();
            sb.AppendLine("Tur\tNo\tAd\tSeviye\tCan\tOyunda\tHaritalar");
            foreach (var m in rows)
                sb.AppendLine((m.IsNpc ? "NPC" : "Mob") + "\t" + m.Sid + "\t" + m.Name + "\t" + m.Level + "\t" + m.Hp + "\t" + m.Spawned + "\t" + m.Zones);
            return sb.ToString();
        }

        void ApplyBoss()
        {
            if (_db == null) return;
            var sel = lvBoss.CheckedItems.Cast<ListViewItem>().Select(li => (BossRow)li.Tag).ToList();
            if (sel.Count == 0) { lblInfo.Text = "Hicbir sey isaretli degil."; return; }
            if (MessageBox.Show(sel.Count + " bos, bulundugu haritada 1 taneye inecek (fazla dogma yerleri silinir). Devam?", "Boslar",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            try
            {
                bool bk;
                int n = _db.LimitToOne(sel, out bk);
                Reload();
                lblInfo.Text = n + " bos 1 taneye indi" + (bk ? " (orijinal dogma yerleri yedeklendi)" : "") + ". Sunucu sekmesinden yeniden baslat.";
            }
            catch (Exception ex) { MessageBox.Show("Uygulanamadi, hicbir sey degismedi.\r\n\r\n" + ex.Message, "Boslar"); }
        }
    }
}
