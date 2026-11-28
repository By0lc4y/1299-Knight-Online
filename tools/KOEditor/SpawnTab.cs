using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    // "Harita / Spawnlar" sekmesi: bir bolgedeki tum mob ve NPC dogma yerlerini harita uzerinde gosterir.
    // Tasi, boyutlandir, ekle, sil, mob/NPC degistir. Hicbir sey KAYDET'e basmadan veritabanina yazilmaz.
    public class SpawnTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);

        SpawnDb _db;
        ClientData _cd;
        readonly Dictionary<short, NpcName> _mobs = new Dictionary<short, NpcName>();
        readonly Dictionary<short, NpcName> _npcs = new Dictionary<short, NpcName>();
        ZoneRow _zone;
        List<SpawnRow> _rows = new List<SpawnRow>();
        bool _dirty, _loading;

        ComboBox cbZone;
        CheckBox chkMobs, chkNpcs;
        TextBox tbFilter, tbSearch, tbGlobal;
        ContextMenuStrip cmGlobal;
        ListView lvRows;
        MapView map;
        Label lblSel, lblCoord, lblInfo, lblMapState;
        NumericUpDown nId, nCount, nRegen, nX1, nZ1, nX2, nZ2, nMarkX, nMarkZ;
        ListBox lbSearch;
        Button btnSave, btnDelete, btnCopy;
        Panel detail;

        public SpawnTab() : base("  Harita / Spawnlar  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;
            Controls.Add(BuildCenter());
            Controls.Add(BuildRight());
            Controls.Add(BuildList());
            Controls.Add(BuildBottom());
            Controls.Add(BuildTop());
            ShowSelected();
        }

        public void SetDb(Db db)
        {
            _db = db == null ? null : new SpawnDb(db.ConnectionString);
            _rows = new List<SpawnRow>(); _zone = null; _dirty = false;
            cbZone.Items.Clear();
            if (_db == null) { RefreshAll(); return; }
            try
            {
                _db.LoadNames(_mobs, _npcs);
                foreach (var z in _db.GetZones()) cbZone.Items.Add(z);
                if (cbZone.Items.Count > 0) cbZone.SelectedIndex = 0; // Moradon once gelir
            }
            catch (Exception ex) { Fail(ex, "Bolgeler okunamadi."); }
        }

        public void SetClientData(ClientData cd)
        {
            _cd = cd;
            if (_zone != null) LoadMapImage();
        }

        // ================= yerlesim =================
        Control BuildTop()
        {
            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 38, Padding = new Padding(6, 6, 6, 0), BackColor = PanelBg, WrapContents = false };
            top.Controls.Add(new Label { Text = "Bolge:", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            cbZone = new ComboBox { Width = 190, DropDownStyle = ComboBoxStyle.DropDownList };
            cbZone.SelectedIndexChanged += (s, e) => {
                var z = cbZone.SelectedItem as ZoneRow;
                if (_loading || z == null || (_zone != null && z.ZoneNo == _zone.ZoneNo)) return;
                if (!ConfirmDiscard()) { _loading = true; cbZone.SelectedItem = cbZone.Items.Cast<ZoneRow>().FirstOrDefault(x => x.ZoneNo == _zone.ZoneNo); _loading = false; return; }
                LoadZone(z);
            };
            top.Controls.Add(cbZone);
            chkMobs = new CheckBox { Text = "Moblar (kirmizi)", Checked = true, AutoSize = true, Margin = new Padding(14, 5, 0, 0) };
            chkNpcs = new CheckBox { Text = "NPC'ler (mavi)", Checked = true, AutoSize = true, Margin = new Padding(8, 5, 0, 0) };
            chkMobs.CheckedChanged += (s, e) => RefreshAll();
            chkNpcs.CheckedChanged += (s, e) => RefreshAll();
            top.Controls.Add(chkMobs);
            top.Controls.Add(chkNpcs);
            top.Controls.Add(new Label { Text = "Tum haritalarda ara:", AutoSize = true, Margin = new Padding(14, 6, 4, 0), ForeColor = Gold });
            tbGlobal = new TextBox { Width = 150, Margin = new Padding(0, 3, 0, 0) };
            tbGlobal.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; GlobalSearch(); } };
            top.Controls.Add(tbGlobal);
            var bFind = Btn("Bul", 50);
            bFind.Click += (s, e) => GlobalSearch();
            top.Controls.Add(bFind);
            cmGlobal = new ContextMenuStrip { ShowImageMargin = false };

            var bFit = Btn("Haritayi sigdir", 110);
            bFit.Margin = new Padding(14, 0, 0, 0);
            bFit.Click += (s, e) => map.Fit();
            top.Controls.Add(bFit);
            var bReload = Btn("Yeniden oku", 96);
            bReload.Click += (s, e) => { if (_zone != null && ConfirmDiscard()) LoadZone(_zone); };
            top.Controls.Add(bReload);
            var bRestore = Btn("Bu bolgeyi orijinale dondur", 200);
            bRestore.Margin = new Padding(14, 0, 0, 0);
            bRestore.Click += (s, e) => RestoreZone();
            top.Controls.Add(bRestore);
            lblMapState = new Label { AutoSize = true, Margin = new Padding(14, 6, 0, 0), ForeColor = Color.Silver };
            top.Controls.Add(lblMapState);
            return top;
        }

        Control BuildList()
        {
            var p = new Panel { Dock = DockStyle.Left, Width = 300 };
            tbFilter = new TextBox { Dock = DockStyle.Top };
            tbFilter.TextChanged += (s, e) => FillList();
            var lbl = new Label { Text = "Listede ara (isim / no):", Dock = DockStyle.Top, Height = 18, ForeColor = Gold };
            lvRows = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false,
                BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lvRows.Columns.Add("Ad", 120);
            lvRows.Columns.Add("No", 48);
            lvRows.Columns.Add("Adet", 38);
            lvRows.Columns.Add("Sn", 40);
            lvRows.Columns.Add("X,Z", 62);
            lvRows.SelectedIndexChanged += (s, e) => {
                if (_loading || lvRows.SelectedItems.Count == 0) return;
                var r = (SpawnRow)lvRows.SelectedItems[0].Tag;
                if (map.Selected == r) return;
                map.Selected = r;
                map.CenterOn(r);
                ShowSelected();
            };
            p.Controls.Add(lvRows);
            p.Controls.Add(tbFilter);
            p.Controls.Add(lbl);
            return p;
        }

        Control BuildCenter()
        {
            var p = new Panel { Dock = DockStyle.Fill, Padding = new Padding(6, 0, 6, 0) };
            map = new MapView { Dock = DockStyle.Fill };
            map.LabelOf = r => NameOf(r);
            map.SelectionChanged += () => { ShowSelected(); SelectInList(map.Selected); };
            map.RowEdited += r => { MarkDirty(); ShowSelected(); UpdateListRow(r); };
            map.PlaceRequested += (x, z) => AddNew(x, z, false);
            map.MouseWorld += (x, z) => lblCoord.Text = "Fare: X " + x + "  Z " + z;
            lblCoord = new Label { Dock = DockStyle.Bottom, Height = 20, ForeColor = Color.Silver,
                Text = "Tekerlek = yakinlastir, bos yeri surukle = kaydir, kutuyu surukle = tasi, kose = boyut, cift tik = yeni ekle" };
            p.Controls.Add(map);
            p.Controls.Add(lblCoord);
            return p;
        }

        Control BuildRight()
        {
            detail = new Panel { Dock = DockStyle.Right, Width = 280, AutoScroll = true, Padding = new Padding(6), BackColor = DarkBg };
            int y = 4;
            lblSel = new Label { Left = 6, Top = y, Width = 260, Height = 44, ForeColor = Gold, Font = new Font("Segoe UI", 10.5f, FontStyle.Bold) };
            detail.Controls.Add(lblSel); y += 48;

            nId = Num(detail, "Mob / NPC no:", ref y, 0, short.MaxValue);
            nId.ValueChanged += (s, e) => Edited(r => r.NpcId = (int)nId.Value);
            nCount = Num(detail, "Kac tane:", ref y, 1, 255);
            nCount.ValueChanged += (s, e) => Edited(r => r.NumNpc = (byte)nCount.Value);
            nRegen = Num(detail, "Dogma suresi (sn):", ref y, SpawnDb.RegTimeMin, short.MaxValue);
            nRegen.ValueChanged += (s, e) => Edited(r => r.RegTime = (short)nRegen.Value);

            detail.Controls.Add(new Label { Text = "Dogma alani (metre):", Left = 6, Top = y, Width = 260, ForeColor = Gold }); y += 22;
            nX1 = Num(detail, "X baslangic:", ref y, 0, 9999);
            nX2 = Num(detail, "X bitis:", ref y, 0, 9999);
            nZ1 = Num(detail, "Z baslangic:", ref y, 0, 9999);
            nZ2 = Num(detail, "Z bitis:", ref y, 0, 9999);
            EventHandler area = (s, e) => Edited(r => r.SetArea((int)Math.Min(nX1.Value, nX2.Value), (int)Math.Min(nZ1.Value, nZ2.Value),
                                                              (int)Math.Max(nX1.Value, nX2.Value), (int)Math.Max(nZ1.Value, nZ2.Value)));
            nX1.ValueChanged += area; nX2.ValueChanged += area; nZ1.ValueChanged += area; nZ2.ValueChanged += area;

            btnCopy = Btn("Kopyala", 84); btnCopy.Left = 6; btnCopy.Top = y; btnCopy.Click += (s, e) => CopySelected(); detail.Controls.Add(btnCopy);
            btnDelete = Btn("Sil", 84); btnDelete.Left = 96; btnDelete.Top = y; btnDelete.Click += (s, e) => DeleteSelected(); detail.Controls.Add(btnDelete);
            y += 36;

            detail.Controls.Add(new Label { Text = "Mob / NPC degistir veya ekle:", Left = 6, Top = y, Width = 260, ForeColor = Gold }); y += 20;
            tbSearch = new TextBox { Left = 6, Top = y, Width = 256 };
            tbSearch.KeyDown += (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; Search(); } };
            detail.Controls.Add(tbSearch); y += 26;
            lbSearch = new ListBox { Left = 6, Top = y, Width = 256, Height = 130, IntegralHeight = false, BackColor = GridBg, ForeColor = Color.White };
            lbSearch.DoubleClick += (s, e) => UsePicked();
            detail.Controls.Add(lbSearch); y += 134;
            var bUse = Btn("Seciliyi bununla degistir", 256); bUse.Left = 6; bUse.Top = y; bUse.Click += (s, e) => UsePicked(); detail.Controls.Add(bUse); y += 30;
            var bAddMid = Btn("Bunu haritanin ortasina ekle", 256); bAddMid.Left = 6; bAddMid.Top = y;
            bAddMid.Click += (s, e) => AddNew((int)(map.MapSize / 2), (int)(map.MapSize / 2), true); detail.Controls.Add(bAddMid); y += 40;

            detail.Controls.Add(new Label { Text = "Oyundaki konum (+konum yaz, sayilari gir):", Left = 6, Top = y, Width = 266, ForeColor = Gold }); y += 22;
            nMarkX = Num(detail, "X:", ref y, 0, 9999);
            nMarkZ = Num(detail, "Z:", ref y, 0, 9999);
            EventHandler mark = (s, e) => { map.Marker = new PointF((float)nMarkX.Value, (float)nMarkZ.Value); map.Invalidate(); };
            nMarkX.ValueChanged += mark; nMarkZ.ValueChanged += mark;
            var bMove = Btn("Seciliyi buraya tasi", 256); bMove.Left = 6; bMove.Top = y; bMove.Click += (s, e) => MoveSelectedToMarker(); detail.Controls.Add(bMove); y += 30;
            var bAddHere = Btn("Listeden secili mobu buraya ekle", 256); bAddHere.Left = 6; bAddHere.Top = y;
            bAddHere.Click += (s, e) => AddNew((int)nMarkX.Value, (int)nMarkZ.Value, true); detail.Controls.Add(bAddHere);
            return detail;
        }

        Control BuildBottom()
        {
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 44, Padding = new Padding(6), BackColor = PanelBg };
            btnSave = new Button { Text = "BOLGEYI KAYDET", Dock = DockStyle.Right, Width = 190, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White, Font = new Font("Segoe UI", 10.5f, FontStyle.Bold) };
            btnSave.FlatAppearance.BorderColor = Gold;
            btnSave.Click += (s, e) => Save();
            lblInfo = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft,
                Text = "Once ustten 'Baglan'. Degisiklikler sunucu yeniden baslayinca gecerli olur." };
            bottom.Controls.Add(lblInfo);
            bottom.Controls.Add(btnSave);
            return bottom;
        }

        NumericUpDown Num(Panel p, string label, ref int y, int min, int max)
        {
            p.Controls.Add(new Label { Text = label, Left = 6, Top = y + 3, Width = 130 });
            var n = new NumericUpDown { Left = 140, Top = y, Width = 100, Minimum = min, Maximum = max };
            p.Controls.Add(n);
            y += 28;
            return n;
        }

        Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 26, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(70, 62, 50), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        void Info(string s) { lblInfo.Text = s; }

        void Fail(Exception ex, string what)
        {
            MessageBox.Show(what + "\r\n\r\n" + ex.Message, "Harita", MessageBoxButtons.OK, MessageBoxIcon.Error);
            Info("HATA: " + what);
        }

        // ================= yukleme =================
        void LoadZone(ZoneRow z)
        {
            try
            {
                Cursor = Cursors.WaitCursor;
                _zone = z;
                _rows = _db.GetZone(z.ZoneNo);
                _dirty = false;
                map.Selected = null;
                LoadMapImage();
                RefreshAll();
                map.Fit();
                UpdateSaveButton();
                Info(z + ": " + _rows.Count(r => !r.IsNpc) + " mob grubu, " + _rows.Count(r => r.IsNpc) + " NPC.");
            }
            catch (Exception ex) { Fail(ex, "Bolge okunamadi."); }
            finally { Cursor = Cursors.Default; }
        }

        void LoadMapImage()
        {
            Tex tex = null; float size = 0;
            if (_cd != null && _zone != null) _cd.GetZoneMap(_zone.ZoneNo, out tex, out size);
            if (map.Background != null) { map.Background.Dispose(); map.Background = null; }
            if (tex != null) map.Background = InventoryView.ToBitmap(tex.Argb, tex.W, tex.H);
            if (size <= 0)
            {
                // Arazi dosyasi okunamazsa: spawnlarin en uzak noktasina gore 512/1024/2048/4096
                int far = _rows.Count == 0 ? 0 : _rows.Max(r => Math.Max(r.MaxX, r.MaxZ));
                size = 512; while (size < far && size < 4096) size *= 2;
            }
            map.MapSize = size;
            lblMapState.Text = tex != null ? "Harita resmi: oyun klasorunden (" + (int)size + " m)"
                             : (_cd == null ? "Oyun klasoru yok: harita resmi yerine izgara" : "Bu bolgenin harita resmi bulunamadi: izgara") +
                               " (" + (int)size + " m)";
            lblMapState.ForeColor = tex != null ? Color.YellowGreen : Color.Orange;
        }

        void RefreshAll()
        {
            map.ShowMobs = chkMobs.Checked;
            map.ShowNpcs = chkNpcs.Checked;
            map.Rows = _rows;
            if (map.Selected != null && !_rows.Contains(map.Selected)) map.Selected = null;
            map.Invalidate();
            FillList();
            ShowSelected();
        }

        string NameOf(SpawnRow r) { return NameOf(r.NpcId, r.IsNpc); }

        string NameOf(int id, bool isNpc)
        {
            NpcName n;
            if (id < short.MinValue || id > short.MaxValue) return "?? " + id;
            if ((isNpc ? _npcs : _mobs).TryGetValue((short)id, out n)) return n.Name;
            if ((isNpc ? _mobs : _npcs).TryGetValue((short)id, out n)) return n.Name; // tur alani yanlis olsa da adi bul
            return "?? " + id;
        }

        // Tum bolgelerde isim ya da numaraya gore mob / NPC arar (ornek: "guard tower", "531").
        // Sonuclar kutunun altinda acilir; tiklayinca o bolge acilir ve spawn secilir.
        void GlobalSearch()
        {
            if (_db == null) { Info("Once veritabanina baglan."); return; }
            string t = tbGlobal.Text.Trim();
            if (t.Length == 0) { Info("Aranacak mob / NPC adini ya da numarasini yaz."); return; }
            int num;
            bool isNum = int.TryParse(t, out num);
            Func<int, bool, bool> match = (id, npc) => isNum ? id == num : NameOf(id, npc).IndexOf(t, StringComparison.OrdinalIgnoreCase) >= 0;

            List<SpawnHit> all;
            try { Cursor = Cursors.WaitCursor; all = _db.FindAll(); }
            catch (Exception ex) { Fail(ex, "Spawnlar okunamadi."); return; }
            finally { Cursor = Cursors.Default; }

            var zones = cbZone.Items.Cast<ZoneRow>().ToDictionary(z => z.ZoneNo, z => z);
            var hits = all.Where(h => match(h.NpcId, h.IsNpc)).OrderBy(h => h.IsNpc).ThenBy(h => h.ZoneId).ThenBy(h => h.NpcId).ToList();

            cmGlobal.Items.Clear();
            foreach (var h in hits.Take(60))
            {
                ZoneRow z;
                string zn = zones.TryGetValue(h.ZoneId, out z) ? z.ToString() : "Bolge " + h.ZoneId;
                var hh = h;
                var it = new ToolStripMenuItem(zn + "  |  " + NameOf(h.NpcId, h.IsNpc) + " (" + h.NpcId + ")  x" + h.Count + "  @ " + h.X + "," + h.Z);
                it.ForeColor = h.IsNpc ? Color.RoyalBlue : Color.Black;
                it.Click += (s, e) => GoTo(hh);
                cmGlobal.Items.Add(it);
            }
            if (hits.Count > 60) cmGlobal.Items.Add(new ToolStripMenuItem("... " + (hits.Count - 60) + " sonuc daha, aramayi daralt") { Enabled = false });

            // Haritada hic olmayan ama adi tutan mob / NPC'ler: sagdaki "ekle" kutusuna gonder
            var placed = new HashSet<int>(hits.Select(h => h.NpcId));
            var unplaced = _mobs.Values.Concat(_npcs.Values)
                .Where(n => !placed.Contains(n.Sid) && (isNum ? n.Sid == num : n.Name.IndexOf(t, StringComparison.OrdinalIgnoreCase) >= 0))
                .OrderBy(n => n.IsNpc).ThenBy(n => n.Sid).Take(15).ToList();
            if (unplaced.Count > 0)
            {
                if (cmGlobal.Items.Count > 0) cmGlobal.Items.Add(new ToolStripSeparator());
                cmGlobal.Items.Add(new ToolStripMenuItem("Hicbir haritada yok (tikla = sagdaki kutudan ekle):") { Enabled = false });
                foreach (var n in unplaced)
                {
                    var nn = n;
                    var it = new ToolStripMenuItem("   " + n);
                    it.Click += (s, e) => PrepareAdd(nn);
                    cmGlobal.Items.Add(it);
                }
            }

            if (cmGlobal.Items.Count == 0) { Info("\"" + t + "\" bulunamadi (ne haritalarda ne mob / NPC listesinde)."); return; }
            Info(hits.Count + " spawn bulundu" + (unplaced.Count > 0 ? ", " + unplaced.Count + " tanesi hicbir haritada yok" : "") + ".");
            cmGlobal.Show(tbGlobal, new Point(0, tbGlobal.Height));
        }

        void GoTo(SpawnHit h)
        {
            if (_zone == null || _zone.ZoneNo != h.ZoneId)
            {
                var z = cbZone.Items.Cast<ZoneRow>().FirstOrDefault(x => x.ZoneNo == h.ZoneId);
                if (z == null) { Info("Bolge " + h.ZoneId + " listede yok."); return; }
                if (!ConfirmDiscard()) return;
                _loading = true; cbZone.SelectedItem = z; _loading = false;
                LoadZone(z);
            }
            if (h.IsNpc && !chkNpcs.Checked) chkNpcs.Checked = true;
            if (!h.IsNpc && !chkMobs.Checked) chkMobs.Checked = true;
            var r = _rows.Where(x => x.NpcId == h.NpcId)
                         .OrderBy(x => Math.Abs((x.MinX + x.MaxX) / 2 - h.X) + Math.Abs((x.MinZ + x.MaxZ) / 2 - h.Z)).FirstOrDefault();
            if (r == null) return;
            tbFilter.Text = "";
            map.Selected = r;
            map.CenterOn(r);
            SelectInList(r);
            ShowSelected();
            map.Invalidate();
            Info(NameOf(r) + " (" + r.NpcId + ") secildi ve haritada ortalandi.");
        }

        void PrepareAdd(NpcName n)
        {
            tbSearch.Text = n.Sid.ToString();
            Search();
            foreach (var o in lbSearch.Items)
                if (o == n || ((NpcName)o).Sid == n.Sid && ((NpcName)o).IsNpc == n.IsNpc) { lbSearch.SelectedItem = o; break; }
            Info(n.Name + " hicbir haritada yok. Sagda secili: haritada istedigin yere cift tikla ya da \"Bunu haritanin ortasina ekle\" ile ekleyebilirsin.");
        }

        void FillList()
        {
            _loading = true;
            lvRows.BeginUpdate();
            lvRows.Items.Clear();
            string f = tbFilter.Text.Trim();
            foreach (var r in _rows)
            {
                if (!map.Visible_(r)) continue;
                string name = NameOf(r);
                if (f.Length > 0 && name.IndexOf(f, StringComparison.OrdinalIgnoreCase) < 0 && r.NpcId.ToString() != f) continue;
                var li = new ListViewItem(new[] { name, r.NpcId.ToString(), r.NumNpc.ToString(), r.RegTime.ToString(), "" }) { Tag = r };
                li.ForeColor = r.IsNpc ? Color.FromArgb(140, 200, 255) : Color.White;
                SetCoordText(li, r);
                lvRows.Items.Add(li);
                if (r == map.Selected) li.Selected = true;
            }
            lvRows.EndUpdate();
            _loading = false;
        }

        static void SetCoordText(ListViewItem li, SpawnRow r)
        {
            li.SubItems[4].Text = ((r.MinX + r.MaxX) / 2) + "," + ((r.MinZ + r.MaxZ) / 2);
        }

        void UpdateListRow(SpawnRow r)
        {
            foreach (ListViewItem li in lvRows.Items)
                if (li.Tag == r)
                {
                    li.SubItems[0].Text = NameOf(r); li.SubItems[1].Text = r.NpcId.ToString();
                    li.SubItems[2].Text = r.NumNpc.ToString(); li.SubItems[3].Text = r.RegTime.ToString();
                    SetCoordText(li, r);
                }
        }

        void SelectInList(SpawnRow r)
        {
            _loading = true;
            foreach (ListViewItem li in lvRows.Items)
            {
                li.Selected = li.Tag == r;
                if (li.Selected) li.EnsureVisible();
            }
            _loading = false;
        }

        void ShowSelected()
        {
            var r = map.Selected;
            _loading = true;
            foreach (var n in new[] { nId, nCount, nRegen, nX1, nX2, nZ1, nZ2 }) n.Enabled = r != null;
            btnCopy.Enabled = btnDelete.Enabled = r != null;
            if (r == null)
                lblSel.Text = _zone == null ? "Bolge secilmedi" : "Haritada veya listede bir mob / NPC sec";
            else
            {
                lblSel.Text = NameOf(r) + (r.IsNpc ? "  (NPC)" : "  (mob)") + "\r\nhareket tipi " + (r.ActType % 100) +
                              (r.DotCnt > 0 ? ", yuruyus yolu " + r.DotCnt + " nokta" : "");
                nId.Value = Clamp(nId, r.NpcId);
                nCount.Value = Clamp(nCount, r.NumNpc);
                nRegen.Value = Clamp(nRegen, r.RegTime);
                nX1.Value = Clamp(nX1, r.MinX); nX2.Value = Clamp(nX2, r.MaxX);
                nZ1.Value = Clamp(nZ1, r.MinZ); nZ2.Value = Clamp(nZ2, r.MaxZ);
            }
            _loading = false;
        }

        static decimal Clamp(NumericUpDown n, int v) { return Math.Max(n.Minimum, Math.Min(n.Maximum, v)); }

        // ================= duzenleme =================
        void Edited(Action<SpawnRow> change)
        {
            if (_loading || map.Selected == null) return;
            change(map.Selected);
            MarkDirty();
            if (map.Selected != null) lblSel.Text = NameOf(map.Selected) + (map.Selected.IsNpc ? "  (NPC)" : "  (mob)");
            UpdateListRow(map.Selected);
            map.Invalidate();
        }

        void Search()
        {
            lbSearch.BeginUpdate();
            lbSearch.Items.Clear();
            string t = tbSearch.Text.Trim();
            short num;
            bool isNum = short.TryParse(t, out num);
            foreach (var n in _mobs.Values.Concat(_npcs.Values)
                         .Where(n => t.Length == 0 || (isNum ? n.Sid == num : n.Name.IndexOf(t, StringComparison.OrdinalIgnoreCase) >= 0))
                         .OrderBy(n => n.IsNpc).ThenBy(n => n.Level).ThenBy(n => n.Sid).Take(400))
                lbSearch.Items.Add(n);
            lbSearch.EndUpdate();
            Info(lbSearch.Items.Count + " sonuc. Cift tik = secili spawni bununla degistir.");
        }

        NpcName Picked()
        {
            var n = lbSearch.SelectedItem as NpcName;
            if (n == null) Info("Once sagdaki arama kutusuna isim yaz, Enter'a bas ve listeden birini sec.");
            return n;
        }

        void UsePicked()
        {
            var n = Picked();
            var r = map.Selected;
            if (n == null) return;
            if (r == null) { Info("Haritada degistirilecek bir spawn sec ya da 'ekle' tuslarindan birini kullan."); return; }
            r.NpcId = n.Sid;
            if (n.IsNpc && r.ActType < 100) r.ActType = (byte)Math.Min(255, r.ActType + 100);
            if (!n.IsNpc && r.ActType >= 100) r.ActType = (byte)(r.ActType - 100);
            MarkDirty();
            UpdateListRow(r);
            ShowSelected();
            map.Invalidate();
        }

        void AddNew(int x, int z, bool fromList)
        {
            if (_zone == null) { Info("Once bir bolge sec."); return; }
            var n = lbSearch.SelectedItem as NpcName;
            if (n == null)
            {
                if (fromList) { Picked(); return; }
                Info("Yeni eklemek icin once sagdaki aramadan bir mob / NPC sec, sonra haritaya cift tikla.");
                return;
            }
            var r = new SpawnRow { ZoneId = _zone.ZoneNo, NpcId = n.Sid, NumNpc = 1, RegTime = 30 };
            if (n.IsNpc)
            {
                r.ActType = 100; // duran NPC
                r.LeftX = r.RightX = x; r.TopZ = r.BottomZ = z;
                r.LimitMinX = x - 2; r.LimitMaxX = x + 2; r.LimitMinZ = z - 2; r.LimitMaxZ = z + 2;
            }
            else
            {
                r.ActType = 1; // alanda gezen mob
                r.NumNpc = 3;
                r.LeftX = x - 10; r.RightX = x + 10; r.TopZ = z - 10; r.BottomZ = z + 10;
                r.LimitMinX = x - 20; r.LimitMaxX = x + 20; r.LimitMinZ = z - 20; r.LimitMaxZ = z + 20;
            }
            _rows.Add(r);
            map.Selected = r;
            MarkDirty();
            FillList();
            ShowSelected();
            map.Invalidate();
            Info(n.Name + " eklendi (X " + x + ", Z " + z + "). Surukleyerek yerini, sagdan adedini ayarlayabilirsin.");
        }

        void CopySelected()
        {
            var r = map.Selected;
            if (r == null) return;
            var c = r.Clone();
            c.Move(15, -15);
            _rows.Add(c);
            map.Selected = c;
            MarkDirty(); FillList(); ShowSelected(); map.Invalidate();
            Info("Kopyalandi, yanina kondu. Surukleyip yerlestir.");
        }

        void DeleteSelected()
        {
            var r = map.Selected;
            if (r == null) return;
            _rows.Remove(r);
            map.Selected = null;
            MarkDirty(); FillList(); ShowSelected(); map.Invalidate();
            Info(NameOf(r) + " silindi (KAYDET'e basana kadar geri almak icin 'Yeniden oku').");
        }

        void MoveSelectedToMarker()
        {
            var r = map.Selected;
            if (r == null) { Info("Once tasinacak spawni sec."); return; }
            int cx = (r.MinX + r.MaxX) / 2, cz = (r.MinZ + r.MaxZ) / 2;
            r.Move((int)nMarkX.Value - cx, (int)nMarkZ.Value - cz);
            MarkDirty(); UpdateListRow(r); ShowSelected(); map.CenterOn(r);
        }

        void MarkDirty()
        {
            if (_zone == null) return;
            _dirty = true;
            UpdateSaveButton();
        }

        void UpdateSaveButton()
        {
            btnSave.Text = _dirty ? "BOLGEYI KAYDET *" : "BOLGEYI KAYDET";
            btnSave.BackColor = _dirty ? Color.FromArgb(170, 110, 20) : Color.FromArgb(120, 90, 30);
        }

        bool ConfirmDiscard()
        {
            if (!_dirty) return true;
            return MessageBox.Show("Bu bolgedeki kaydedilmemis degisiklikler kaybolacak. Devam?", "Harita",
                MessageBoxButtons.YesNo, MessageBoxIcon.Warning) == DialogResult.Yes;
        }

        // ================= kaydet =================
        void Save()
        {
            if (_db == null || _zone == null) return;
            var errors = new List<string>();
            foreach (var r in _rows)
            {
                var d = r.IsNpc ? _npcs : _mobs;
                if (r.NpcId < short.MinValue || r.NpcId > short.MaxValue || !d.ContainsKey((short)r.NpcId))
                    errors.Add((r.IsNpc ? "NPC " : "Mob ") + r.NpcId + " " + (r.IsNpc ? "K_NPC" : "K_MONSTER") + " tablosunda yok.");
                if (r.NumNpc < 1) errors.Add(NameOf(r) + ": adet en az 1 olmali.");
                if (r.MinX < 0 || r.MinZ < 0 || r.MaxX > map.MapSize || r.MaxZ > map.MapSize)
                    errors.Add(NameOf(r) + ": harita disinda (X " + r.MinX + "-" + r.MaxX + ", Z " + r.MinZ + "-" + r.MaxZ + ").");
            }
            if (errors.Count > 0)
            {
                MessageBox.Show("Kaydedilmedi, su hatalari duzelt:\r\n\r\n" + string.Join("\r\n", errors.Distinct().Take(20).ToArray()), "Harita",
                    MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            try
            {
                Cursor = Cursors.WaitCursor;
                bool backedUp = _db.SaveZone(_zone.ZoneNo, _rows);
                _dirty = false;
                UpdateSaveButton();
                Info("Kaydedildi" + (backedUp ? " (ilk kayit: tum spawnlarin yedegi alindi)" : "") + ". Gecerli olmasi icin sunucuyu yeniden baslat.");
            }
            catch (Exception ex) { Fail(ex, "Kaydedilemedi, hicbir sey degismedi."); }
            finally { Cursor = Cursors.Default; }
        }

        void RestoreZone()
        {
            if (_db == null || _zone == null) { Info("Once baglan ve bolge sec."); return; }
            try
            {
                if (!_db.HasBackup()) { MessageBox.Show("Henuz yedek yok, yani editorle hicbir spawn degistirilmemis.", "Harita"); return; }
                if (MessageBox.Show(_zone + " bolgesindeki tum mob ve NPC'ler editorle ilk kayittan onceki haline donecek. Emin misin?",
                        "Harita", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
                _db.RestoreZone(_zone.ZoneNo);
                LoadZone(_zone);
                Info("Bolge orijinal haline dondu. Gecerli olmasi icin sunucuyu yeniden baslat.");
            }
            catch (Exception ex) { Fail(ex, "Geri yuklenemedi, hicbir sey degismedi."); }
        }
    }
}
