using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    // "Upgrade Oranlari" sekmesi: ITEM_UPGRADE basari oranlarini parsomene ve arti seviyesine gore gosterir / degistirir.
    public class UpgradeTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);

        UpgradeDb _up;
        List<UpgradeRow> _rows = new List<UpgradeRow>();
        readonly Dictionary<int, string> _itemNames = new Dictionary<int, string>();
        public Func<IEnumerable<int>, Dictionary<int, string>> NamesOf = ids => new Dictionary<int, string>();

        ComboBox cbScroll;
        ListView lvLevels, lvRows;
        NumericUpDown nRate, nScale;
        Label lblInfo, lblSel;
        bool _loading;

        public UpgradeTab() : base("  Upgrade Oranlari  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;

            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 36, BackColor = PanelBg, Padding = new Padding(6, 5, 6, 0), WrapContents = false };
            top.Controls.Add(new Label { Text = "Parsomen:", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            cbScroll = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 460 };
            cbScroll.SelectedIndexChanged += (s, e) => { if (!_loading) LoadRows(); };
            top.Controls.Add(cbScroll);
            var bRef = Btn("Yenile", 80); bRef.Click += (s, e) => Reload();
            top.Controls.Add(bRef);

            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 46, BackColor = PanelBg, Padding = new Padding(6, 2, 6, 2) };
            lblInfo = new Label { Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft,
                Text = "Once ustten 'Baglan'. Oran = basari sansi (%100 = hep basarir, %0 = hep yanar). " +
                       "Sunucu tabloyu acilista okur: degisiklikten sonra Sunucu sekmesinden yeniden baslat." };
            bottom.Controls.Add(lblInfo);

            // sol: seviyeler
            var left = new Panel { Dock = DockStyle.Left, Width = 360, Padding = new Padding(6) };
            lvLevels = LV();
            lvLevels.Columns.Add("Seviye", 130); lvLevels.Columns.Add("Satir", 50);
            lvLevels.Columns.Add("Oran (%)", 80); lvLevels.Columns.Add("Orijinal", 80);
            lvLevels.SelectedIndexChanged += (s, e) => ShowRows();
            left.Controls.Add(lvLevels);
            left.Controls.Add(new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Text = "ARTI SEVIYELERI (coklu secim: Ctrl / Shift)" });

            // sag: islemler
            var act = new Panel { Dock = DockStyle.Right, Width = 300, Padding = new Padding(8), BackColor = PanelBg };
            int y = 8;
            act.Controls.Add(new Label { Text = "ORANI AYARLA", Location = new Point(8, y), AutoSize = true, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold) }); y += 24;
            lblSel = new Label { Location = new Point(8, y), Size = new Size(280, 48), ForeColor = Color.DarkGray }; act.Controls.Add(lblSel); y += 52;
            act.Controls.Add(new Label { Text = "Yeni oran %:", Location = new Point(8, y + 3), AutoSize = true });
            nRate = new NumericUpDown { Location = new Point(110, y), Width = 80, Minimum = 0, Maximum = 100, DecimalPlaces = 2, Increment = 1, Value = 50 };
            act.Controls.Add(nRate); y += 30;
            var bSet = Btn("Secilenlere bu orani yaz", 270); bSet.Location = new Point(8, y); bSet.Click += (s, e) => DoSet(); act.Controls.Add(bSet); y += 44;

            act.Controls.Add(new Label { Text = "Oranlari degistir %:", Location = new Point(8, y + 3), AutoSize = true });
            nScale = new NumericUpDown { Location = new Point(150, y), Width = 70, Minimum = -100, Maximum = 1000, Value = 15 };
            act.Controls.Add(nScale); y += 30;
            act.Controls.Add(new Label { Text = "+15 = her oran 1,15 kati (en fazla %100), -20 = 0,8 kati.", Location = new Point(8, y), Size = new Size(280, 32), ForeColor = Color.DarkGray }); y += 34;
            var bScale = Btn("Secilenlere uygula", 270); bScale.Location = new Point(8, y); bScale.Click += (s, e) => DoScale(); act.Controls.Add(bScale); y += 50;

            var bRest = Btn("Tum oranlari orijinale dondur", 270); bRest.Location = new Point(8, y);
            bRest.BackColor = Color.FromArgb(110, 50, 40); bRest.Click += (s, e) => DoRestore(); act.Controls.Add(bRest); y += 44;
            act.Controls.Add(new Label { Location = new Point(8, y), Size = new Size(280, 150), ForeColor = Color.DarkGray,
                Text = "Secim kurali: sagdaki satir listesinde secili satir varsa sadece onlar, yoksa soldaki secili seviyelerin hepsi, " +
                       "hicbiri secili degilse bu parsomenin tum satirlari degisir.\r\n\r\nIlk degisiklikte ITEM_UPGRADE_YEDEK_MYKO yedegi alinir; " +
                       "'orijinale dondur' oradan geri yukler.\r\n\r\nNot: sunucu 0 ile ~9500 arasi rastgele sayi tutar; %95 ve uzeri neredeyse hep basarir." });

            // orta: satirlar
            var mid = new Panel { Dock = DockStyle.Fill, Padding = new Padding(6) };
            lvRows = LV();
            lvRows.Columns.Add("No", 70); lvRows.Columns.Add("Seviye", 110); lvRows.Columns.Add("Esya tipi", 120);
            lvRows.Columns.Add("Oran %", 60); lvRows.Columns.Add("Orijinal", 60); lvRows.Columns.Add("Noah", 70);
            lvRows.Columns.Add("Diger malzeme", 260);
            lvRows.SelectedIndexChanged += (s, e) => UpdateSel();
            lvRows.DoubleClick += (s, e) => { var r = SelRows(); if (r.Count == 1) nRate.Value = (decimal)(r[0].Rate / 100.0); };
            mid.Controls.Add(lvRows);
            mid.Controls.Add(new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Text = "SATIRLAR (silah / zirh tipine gore ayri oranlar)" });

            Controls.Add(mid);
            Controls.Add(act);
            Controls.Add(left);
            Controls.Add(top);
            Controls.Add(bottom);
        }

        static ListView LV()
        {
            return new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, MultiSelect = true, HideSelection = false,
                BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
        }

        static Button Btn(string t, int w)
        {
            return new Button { Text = t, Width = w, Height = 30, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White };
        }

        public void SetDb(Db db)
        {
            _up = db == null ? null : new UpgradeDb(db.ConnectionString);
            Reload();
        }

        void Reload()
        {
            cbScroll.Items.Clear(); lvLevels.Items.Clear(); lvRows.Items.Clear(); _rows.Clear();
            if (_up == null) return;
            try
            {
                _loading = true;
                var list = _up.ListScrolls();
                cbScroll.Items.Add(new ScrollInfo { Id = 0, Count = list.Sum(x => x.Count) });
                foreach (var s in list) cbScroll.Items.Add(s);
                // en cok kullanilan normal upgrade parsomeni (Upgrade Scroll / Blessed Upgrade Scroll) secili gelsin
                var def = list.FirstOrDefault(s => s.Name.StartsWith("Blessed Upgrade Scroll", StringComparison.OrdinalIgnoreCase)) ?? list.FirstOrDefault();
                cbScroll.SelectedItem = def != null ? (object)def : cbScroll.Items[0];
                _loading = false;
                LoadRows();
            }
            catch (Exception ex) { _loading = false; lblInfo.Text = "Upgrade tablosu okunamadi: " + ex.Message; }
        }

        void LoadRows()
        {
            var sc = cbScroll.SelectedItem as ScrollInfo;
            if (_up == null || sc == null) return;
            try
            {
                Cursor = Cursors.WaitCursor;
                var keep = lvLevels.SelectedItems.Cast<ListViewItem>().Select(i => (string)i.Tag).ToList();
                _rows = _up.Load(sc.Id);
                var missing = _rows.SelectMany(r => r.Req.Skip(1)).Where(x => x > 0 && !_itemNames.ContainsKey(x)).Distinct().ToList();
                if (missing.Count > 0) foreach (var kv in NamesOf(missing)) _itemNames[kv.Key] = kv.Value;

                lvLevels.BeginUpdate();
                lvLevels.Items.Clear();
                foreach (var g in _rows.GroupBy(r => r.LevelText).OrderBy(g => g.First().Give == 1 ? 0 : 1).ThenBy(g => g.First().Level).ThenBy(g => g.Key))
                {
                    var li = new ListViewItem(new[] { g.Key, g.Count().ToString(), Range(g.Select(r => r.Rate)), Range(g.Select(r => r.OrigRate)) }) { Tag = g.Key };
                    if (g.Any(r => r.Rate != r.OrigRate)) li.ForeColor = Color.FromArgb(255, 220, 120);
                    if (keep.Contains(g.Key)) li.Selected = true;
                    lvLevels.Items.Add(li);
                }
                lvLevels.EndUpdate();
                ShowRows();
                lblInfo.Text = _rows.Count + " satir. Sari = orijinalden farkli. Degisiklikten sonra sunucuyu yeniden baslat (Sunucu sekmesi).";
            }
            catch (Exception ex) { lblInfo.Text = "Okunamadi: " + ex.Message; }
            finally { Cursor = Cursors.Default; }
        }

        static string Pct(int rate) { return (rate / 100.0).ToString("0.##"); }

        static string Range(IEnumerable<short> rates)
        {
            var a = rates.ToList();
            if (a.Count == 0) return "";
            int mn = a.Min(), mx = a.Max();
            return mn == mx ? Pct(mn) : Pct(mn) + " - " + Pct(mx);
        }

        static string TypeName(UpgradeRow r)
        {
            if (r.OriginType == -1) return "hepsi";
            if (r.Index >= 100000 && r.Index < 200000)
            {
                switch (r.OriginType)
                {
                    case 0: return "hancer"; case 1: return "kilic"; case 2: return "cift el kilic"; case 3: return "balta";
                    case 4: return "cift el balta"; case 5: return "topuz"; case 6: return "cift el topuz"; case 7: return "mizrak";
                    case 8: return "cift el mizrak"; case 9: return "yay"; case 10: return "asa"; case 11: return "ozel silah"; case 12: return "kalkan";
                }
            }
            if (r.Index >= 200000 && r.Index < 300000) return "zirh (yuva " + (r.OriginType - 8) + ")";
            if (r.Index >= 300000 && r.Index < 400000) return "taki";
            return "tip " + r.OriginType;
        }

        void ShowRows()
        {
            var lv = new HashSet<string>(lvLevels.SelectedItems.Cast<ListViewItem>().Select(i => (string)i.Tag));
            lvRows.BeginUpdate();
            lvRows.Items.Clear();
            foreach (var r in _rows)
            {
                if (lv.Count > 0 && !lv.Contains(r.LevelText)) continue;
                if (lvRows.Items.Count >= 3000) break;
                string other = string.Join(", ", r.Req.Skip(1).Where(x => x > 0).Select(x => { string n; return _itemNames.TryGetValue(x, out n) ? n : x.ToString(); }).ToArray());
                var li = new ListViewItem(new[] { r.Index.ToString(), r.LevelText, TypeName(r), Pct(r.Rate), Pct(r.OrigRate), r.Noah.ToString("N0"), other }) { Tag = r };
                if (r.Rate != r.OrigRate) li.ForeColor = Color.FromArgb(255, 220, 120);
                lvRows.Items.Add(li);
            }
            lvRows.EndUpdate();
            UpdateSel();
        }

        List<UpgradeRow> SelRows()
        {
            return lvRows.SelectedItems.Cast<ListViewItem>().Select(i => (UpgradeRow)i.Tag).ToList();
        }

        List<UpgradeRow> Target(out string what)
        {
            var r = SelRows();
            if (r.Count > 0) { what = r.Count + " secili satir"; return r; }
            var lv = new HashSet<string>(lvLevels.SelectedItems.Cast<ListViewItem>().Select(i => (string)i.Tag));
            if (lv.Count > 0)
            {
                what = string.Join(", ", lv.ToArray()) + " seviyelerinin tum satirlari";
                return _rows.Where(x => lv.Contains(x.LevelText)).ToList();
            }
            var sc = cbScroll.SelectedItem as ScrollInfo;
            what = (sc == null || sc.Id == 0 ? "TUM upgrade satirlari" : sc.Name + " parsomeninin tum satirlari");
            return _rows.ToList();
        }

        void UpdateSel()
        {
            string what;
            var t = Target(out what);
            lblSel.Text = "Degisecek: " + what + " (" + t.Count + " satir)";
        }

        void DoSet()
        {
            if (_up == null) return;
            string what; var t = Target(out what);
            if (t.Count == 0) return;
            int rate = (int)Math.Round(nRate.Value * 100);
            if (MessageBox.Show(what + " (" + t.Count + " satir) icin oran %" + nRate.Value.ToString("0.##") + " yapilsin mi?", "Upgrade oranlari",
                MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            try
            {
                int n = _up.SetRate(t.Select(x => x.Index), rate);
                LoadRows();
                lblInfo.Text = n + " satirin orani %" + nRate.Value.ToString("0.##") + " yapildi. Sunucuyu yeniden baslat.";
            }
            catch (Exception ex) { lblInfo.Text = "Yazilamadi: " + ex.Message; }
        }

        void DoScale()
        {
            if (_up == null) return;
            string what; var t = Target(out what);
            if (t.Count == 0) return;
            int p = (int)nScale.Value;
            if (MessageBox.Show(what + " (" + t.Count + " satir) oranlari %" + (p >= 0 ? "+" : "") + p + " degistirilsin mi?", "Upgrade oranlari",
                MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            try
            {
                int n = _up.ScaleRate(t.Select(x => x.Index), p);
                LoadRows();
                lblInfo.Text = n + " satirin orani %" + (p >= 0 ? "+" : "") + p + " degisti. Sunucuyu yeniden baslat.";
            }
            catch (Exception ex) { lblInfo.Text = "Yazilamadi: " + ex.Message; }
        }

        void DoRestore()
        {
            if (_up == null) return;
            if (MessageBox.Show("Tum upgrade oranlari editorun aldigi ilk yedege (orijinal) dondurulsun mu?", "Upgrade oranlari",
                MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
            try
            {
                int n = _up.Restore();
                LoadRows();
                lblInfo.Text = n + " satir orijinal oranina dondu. Sunucuyu yeniden baslat.";
            }
            catch (Exception ex) { lblInfo.Text = "Geri yuklenemedi: " + ex.Message; }
        }
    }
}
