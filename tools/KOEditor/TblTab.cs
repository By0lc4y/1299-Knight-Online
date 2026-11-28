using System;
using System.Collections.Generic;
using System.Data;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace KOEditor
{
    // Oyun istemcisinin .tbl dosyasi (sifreli). Okur, degistirir, ayni bicimde geri yazar.
    // Yazi hucreleri orijinal baytlariyla saklanir: degismeyen yazilar (Korece vb.) bozulmaz.
    public class TblFile
    {
        public int[] Types;
        public List<object[]> Rows = new List<object[]>();
        public List<byte[][]> Raw = new List<byte[][]>(); // satir -> sutun -> yazi baytlari (yazi olmayan sutunda null)
        public static readonly Encoding Enc = Encoding.Default;

        const ushort C1 = 0x6081, C2 = 0x1608, K0 = 0x0816;

        public static TblFile Load(string path)
        {
            var d = File.ReadAllBytes(path);
            ushort kr = K0;
            for (int i = 0; i < d.Length; i++)
            {
                byte b = (byte)(d[i] ^ (kr >> 8));
                kr = (ushort)((d[i] + kr) * C1 + C2);
                d[i] = b;
            }
            var t = new TblFile();
            using (var r = new BinaryReader(new MemoryStream(d)))
            {
                int nc = r.ReadInt32();
                if (nc <= 0 || nc > 512) throw new InvalidDataException("Gecersiz sutun sayisi (" + nc + ")");
                t.Types = new int[nc];
                for (int i = 0; i < nc; i++) t.Types[i] = r.ReadInt32();
                int rows = r.ReadInt32();
                for (int k = 0; k < rows; k++)
                {
                    var row = new object[nc];
                    var raw = new byte[nc][];
                    for (int j = 0; j < nc; j++)
                    {
                        switch (t.Types[j])
                        {
                            case 1: row[j] = (int)r.ReadSByte(); break;
                            case 2: row[j] = (int)r.ReadByte(); break;
                            case 3: row[j] = (int)r.ReadInt16(); break;
                            case 4: row[j] = (int)r.ReadUInt16(); break;
                            case 5: row[j] = r.ReadInt32(); break;
                            case 6: row[j] = (long)r.ReadUInt32(); break;
                            case 7: { int n = r.ReadInt32(); raw[j] = n > 0 ? r.ReadBytes(n) : new byte[0]; row[j] = Enc.GetString(raw[j]); break; }
                            case 8: row[j] = r.ReadSingle(); break;
                            case 9: row[j] = r.ReadDouble(); break;
                            default: throw new InvalidDataException("Bilinmeyen sutun tipi " + t.Types[j]);
                        }
                    }
                    t.Rows.Add(row);
                    t.Raw.Add(raw);
                }
            }
            return t;
        }

        public byte[] Encode()
        {
            var ms = new MemoryStream();
            using (var w = new BinaryWriter(ms))
            {
                w.Write(Types.Length);
                foreach (var ty in Types) w.Write(ty);
                w.Write(Rows.Count);
                for (int k = 0; k < Rows.Count; k++)
                {
                    var row = Rows[k];
                    var raw = k < Raw.Count ? Raw[k] : null;
                    for (int j = 0; j < Types.Length; j++)
                    {
                        object v = row[j];
                        switch (Types[j])
                        {
                            case 1: w.Write((sbyte)Convert.ToInt32(v)); break;
                            case 2: w.Write((byte)Convert.ToInt32(v)); break;
                            case 3: w.Write((short)Convert.ToInt32(v)); break;
                            case 4: w.Write((ushort)Convert.ToInt32(v)); break;
                            case 5: w.Write(Convert.ToInt32(v)); break;
                            case 6: w.Write((uint)Convert.ToInt64(v)); break;
                            case 7:
                                {
                                    string s = Convert.ToString(v) ?? "";
                                    byte[] b = raw != null && raw[j] != null && Enc.GetString(raw[j]) == s ? raw[j] : Enc.GetBytes(s);
                                    w.Write(b.Length);
                                    w.Write(b);
                                    break;
                                }
                            case 8: w.Write(Convert.ToSingle(v, CultureInfo.InvariantCulture)); break;
                            case 9: w.Write(Convert.ToDouble(v, CultureInfo.InvariantCulture)); break;
                        }
                    }
                }
            }
            var d = ms.ToArray();
            ushort kr = K0;
            for (int i = 0; i < d.Length; i++)
            {
                byte e = (byte)(d[i] ^ (kr >> 8));
                kr = (ushort)((e + kr) * C1 + C2);
                d[i] = e;
            }
            return d;
        }

        // Tipin alabilecegi deger araligi (kontrol icin)
        public static bool InRange(int type, object v, out string why)
        {
            why = null;
            try
            {
                switch (type)
                {
                    case 1: { long x = Convert.ToInt64(v); if (x < sbyte.MinValue || x > sbyte.MaxValue) why = "-128 .. 127"; break; }
                    case 2: { long x = Convert.ToInt64(v); if (x < 0 || x > 255) why = "0 .. 255"; break; }
                    case 3: { long x = Convert.ToInt64(v); if (x < short.MinValue || x > short.MaxValue) why = "-32768 .. 32767"; break; }
                    case 4: { long x = Convert.ToInt64(v); if (x < 0 || x > ushort.MaxValue) why = "0 .. 65535"; break; }
                    case 5: { long x = Convert.ToInt64(v); if (x < int.MinValue || x > int.MaxValue) why = "tam sayi"; break; }
                    case 6: { long x = Convert.ToInt64(v); if (x < 0 || x > uint.MaxValue) why = "0 .. 4294967295"; break; }
                }
            }
            catch { why = "sayi olmali"; }
            return why == null;
        }
    }

    // "TBL Editor" sekmesi: oyun klasorundeki Data\*.tbl dosyalari. Sutun adlari GameDef.h'den (TblSchema).
    public class TblTab : TabPage
    {
        static readonly Color Gold = Color.FromArgb(214, 178, 96);
        static readonly Color DarkBg = Color.FromArgb(34, 31, 28);
        static readonly Color PanelBg = Color.FromArgb(48, 44, 40);
        static readonly Color GridBg = Color.FromArgb(24, 22, 20);
        const string BackupDir = "_yedek_myko";

        public Func<string> RootOf = () => null;
        ListBox lbFiles;
        DataGridView grid;
        TextBox tbFilter;
        Label lblInfo, lblCol;
        Button btnSave;
        string _path;
        TblFile _tbl;
        DataTable _dt;
        TblSchema.Def _def;
        bool _dirty;
        CheckBox chkTech;
        Dictionary<int, string> _skillNames;
        string _skillNamesDir;
        const string SkillNameCol = "Skill adi";

        public TblTab() : base("  TBL Editor  ")
        {
            BackColor = DarkBg;
            ForeColor = Color.Gainsboro;

            var left = new Panel { Dock = DockStyle.Left, Width = 300, Padding = new Padding(6) };
            lbFiles = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, BackColor = GridBg, ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            lbFiles.SelectedIndexChanged += (s, e) => OpenSelected();
            var bRef = Btn("Dosyalari yenile", 280); bRef.Dock = DockStyle.Bottom; bRef.Click += (s, e) => RefreshFiles();
            left.Controls.Add(lbFiles);
            left.Controls.Add(new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Gold, Font = new Font(Font, FontStyle.Bold), Text = "OYUN TABLOLARI (Data\\*.tbl)" });
            left.Controls.Add(bRef);

            var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 38, BackColor = PanelBg, Padding = new Padding(6, 6, 6, 0), WrapContents = false };
            top.Controls.Add(new Label { Text = "Satir ara (no / ad):", AutoSize = true, Margin = new Padding(0, 6, 4, 0) });
            tbFilter = new TextBox { Width = 220 };
            tbFilter.TextChanged += (s, e) => ApplyFilter();
            top.Controls.Add(tbFilter);
            var bCopy = Btn("Secili satiri kopyala", 160); bCopy.Margin = new Padding(20, 0, 0, 0); bCopy.Click += (s, e) => CopyRow(); top.Controls.Add(bCopy);
            var bDel = Btn("Secili satiri sil", 130); bDel.Click += (s, e) => DeleteRow(); top.Controls.Add(bDel);
            chkTech = new CheckBox { Text = "Teknik sutunlari goster", AutoSize = true, ForeColor = Color.Silver, Margin = new Padding(16, 6, 0, 0) };
            chkTech.CheckedChanged += (s, e) => ApplyTechVisibility();
            top.Controls.Add(chkTech);
            btnSave = Btn("KAYDET", 120); btnSave.Margin = new Padding(20, 0, 0, 0); btnSave.Click += (s, e) => Save(); top.Controls.Add(btnSave);
            var bRest = Btn("Yedekten geri al", 140); bRest.BackColor = Color.FromArgb(110, 50, 40); bRest.Click += (s, e) => Restore(); top.Controls.Add(bRest);

            lblCol = new Label { Dock = DockStyle.Top, Height = 22, ForeColor = Color.Silver, Padding = new Padding(6, 4, 0, 0), Text = "Bir sutun basligina gelince ne oldugu burada yazar." };

            grid = new DataGridView
            {
                Dock = DockStyle.Fill, AllowUserToAddRows = false, AllowUserToDeleteRows = false, AllowUserToResizeRows = false,
                RowHeadersVisible = false, SelectionMode = DataGridViewSelectionMode.CellSelect, BackgroundColor = GridBg,
                BorderStyle = BorderStyle.FixedSingle, EnableHeadersVisualStyles = false, AutoGenerateColumns = true,
                ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode.DisableResizing, ColumnHeadersHeight = 44
            };
            grid.DefaultCellStyle.BackColor = GridBg; grid.DefaultCellStyle.ForeColor = Color.White;
            grid.DefaultCellStyle.SelectionBackColor = Color.FromArgb(90, 72, 40);
            grid.ColumnHeadersDefaultCellStyle.BackColor = PanelBg; grid.ColumnHeadersDefaultCellStyle.ForeColor = Gold;
            grid.ColumnHeadersDefaultCellStyle.WrapMode = DataGridViewTriState.True;
            grid.CellMouseEnter += (s, e) => { if (e.ColumnIndex >= 0) ShowColHelp(e.ColumnIndex); };
            grid.CellValueChanged += (s, e) => { if (e.RowIndex >= 0) MarkDirty(); };
            grid.DataError += (s, e) => { lblInfo.Text = "Gecersiz deger: " + e.Exception.Message; e.ThrowException = false; };

            lblInfo = new Label { Dock = DockStyle.Bottom, Height = 44, BackColor = PanelBg, Padding = new Padding(6, 2, 6, 2),
                Text = "Ustte 'Oyun klasoru' sec (KOVeri). Tablo sec, hucreye cift tikla, degistir, KAYDET. Ilk kayitta orijinal dosya Data\\" + BackupDir +
                       " klasorune yedeklenir. Oyunu kapatip acinca gecerli olur. Bu tablolar sadece OYUNUN (istemcinin) gordugu degerlerdir; " +
                       "sunucu tarafindaki hasar / gercek hiz icin sunucu tablolari (ITEM, MAGIC) ayridir." };

            var right = new Panel { Dock = DockStyle.Fill };
            right.Controls.Add(grid);
            right.Controls.Add(lblCol);
            right.Controls.Add(top);
            Controls.Add(right);
            Controls.Add(left);
            Controls.Add(lblInfo);
        }

        static Button Btn(string t, int w)
        {
            var b = new Button { Text = t, Width = w, Height = 28, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(120, 90, 30), ForeColor = Color.White };
            b.FlatAppearance.BorderColor = Gold;
            return b;
        }

        class FileOpt
        {
            public string Path, Title;
            public override string ToString() { return System.IO.Path.GetFileName(Path) + (Title != null ? "  - " + Title : ""); }
        }

        string DataDir()
        {
            string root = RootOf();
            if (string.IsNullOrEmpty(root) || !Directory.Exists(root)) return null;
            var d = Path.Combine(root, "Data");
            return Directory.Exists(d) ? d : null;
        }

        public void RefreshFiles()
        {
            lbFiles.Items.Clear();
            var dir = DataDir();
            if (dir == null) { lblInfo.Text = "Oyun klasoru secili degil ya da icinde Data klasoru yok."; return; }
            var files = Directory.GetFiles(dir, "*.tbl").OrderBy(f => TblSchema.Find(f) == null ? 1 : 0).ThenBy(f => Path.GetFileName(f), StringComparer.OrdinalIgnoreCase);
            foreach (var f in files)
            {
                var def = TblSchema.Find(f);
                lbFiles.Items.Add(new FileOpt { Path = f, Title = def != null ? def.Title : null });
            }
        }

        void OpenSelected()
        {
            var fo = lbFiles.SelectedItem as FileOpt;
            if (fo == null || fo.Path == _path) return;
            if (_dirty && MessageBox.Show(Path.GetFileName(_path) + " kaydedilmedi. Degisiklikler kaybolsun mu?", "TBL", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
                return;
            try
            {
                Cursor = Cursors.WaitCursor;
                _tbl = TblFile.Load(fo.Path);
                _path = fo.Path;
                _def = TblSchema.Find(fo.Path);
                if (_def != null && _def.Names.Length != _tbl.Types.Length) _def = null; // farkli surum: isimsiz goster
                BuildTable();
                _dirty = false;
                UpdateSave();
                lblInfo.Text = Path.GetFileName(_path) + ": " + _tbl.Rows.Count + " satir, " + _tbl.Types.Length + " sutun." +
                               (_def == null ? " (Bu tablonun sutun adlari bilinmiyor, numara ile gosteriliyor.)" : " Sutun basligina gelince aciklamasi ustte cikar.");
            }
            catch (Exception ex) { MessageBox.Show("Acilamadi: " + ex.Message, "TBL"); }
            finally { Cursor = Cursors.Default; }
        }

        // Baslik: anlasilir Turkce ad varsa o, yoksa kisa aciklama, yoksa oyundaki alan adi
        string ColName(int j)
        {
            if (_def == null) return (j + 1) + " Sutun";
            string l = TblLabels.Label(_def, j);
            if (l != null) return (j + 1) + " " + l;
            string n = _def.Notes[j];
            return (j + 1) + " " + (!string.IsNullOrEmpty(n) && n.Length <= 42 ? n : _def.Names[j]);
        }

        // Skill_Magic_Main*.tbl icinden skill no -> ad
        Dictionary<int, string> SkillNames()
        {
            string dir = DataDir();
            if (dir == null) return null;
            if (_skillNames != null && _skillNamesDir == dir) return _skillNames;
            _skillNames = new Dictionary<int, string>();
            _skillNamesDir = dir;
            try
            {
                foreach (var f in Directory.GetFiles(dir, "*.tbl"))
                {
                    var d = TblSchema.Find(f);
                    if (d == null || !d.Prefix.Equals("Skill_Magic_Main", StringComparison.OrdinalIgnoreCase)) continue;
                    var t = TblFile.Load(f);
                    if (t.Types.Length < 3) continue;
                    foreach (var r in t.Rows)
                    {
                        int id = Convert.ToInt32(r[0]);
                        string ad = Convert.ToString(r[2]);
                        string en = Convert.ToString(r[1]);
                        string s = !string.IsNullOrWhiteSpace(ad) ? ad.Trim() : (en ?? "").Trim();
                        if (!string.IsNullOrWhiteSpace(en) && !string.IsNullOrWhiteSpace(ad) && en.Trim() != ad.Trim()) s += " (" + en.Trim() + ")";
                        _skillNames[id] = s;
                    }
                    break;
                }
            }
            catch { }
            return _skillNames;
        }

        void ApplyTechVisibility()
        {
            if (_tbl == null || grid.Columns.Count < _tbl.Types.Length + 1) return;
            for (int j = 0; j < _tbl.Types.Length; j++)
                grid.Columns[j + 1].Visible = chkTech.Checked || !TblLabels.IsTechnical(_def, j);
        }

        void BuildTable()
        {
            _dt = new DataTable();
            _dt.Columns.Add("__i", typeof(int));
            for (int j = 0; j < _tbl.Types.Length; j++)
            {
                Type ty;
                switch (_tbl.Types[j]) { case 6: ty = typeof(long); break; case 7: ty = typeof(string); break; case 8: ty = typeof(float); break; case 9: ty = typeof(double); break; default: ty = typeof(int); break; }
                _dt.Columns.Add(ColName(j), ty);
            }
            for (int k = 0; k < _tbl.Rows.Count; k++)
            {
                var vals = new object[_tbl.Types.Length + 1];
                vals[0] = k;
                Array.Copy(_tbl.Rows[k], 0, vals, 1, _tbl.Types.Length);
                _dt.Rows.Add(vals);
            }
            // Skill tablolarinda numaranin yanina skill adi (sadece gosterim, kaydedilmez)
            bool skillTbl = TblLabels.IsSkillTable(_def);
            if (skillTbl)
            {
                var names = SkillNames();
                _dt.Columns.Add(SkillNameCol, typeof(string));
                foreach (DataRow r in _dt.Rows)
                {
                    string ad;
                    int id = Convert.ToInt32(r[1]);
                    r[SkillNameCol] = names != null && names.TryGetValue(id, out ad) ? ad : "?";
                }
            }
            _dt.AcceptChanges();
            grid.DataSource = null;
            grid.DataSource = _dt.DefaultView;
            grid.Columns[0].Visible = false;
            if (skillTbl)
            {
                var nc = grid.Columns[SkillNameCol];
                nc.ReadOnly = true;
                nc.Width = 190;
                nc.DisplayIndex = 2;
                nc.DefaultCellStyle.ForeColor = Gold;
                nc.ToolTipText = "Skill_Magic_Main tablosundaki ad (degistirilemez, sadece bilgi)";
            }
            for (int j = 0; j < _tbl.Types.Length; j++)
            {
                var c = grid.Columns[j + 1];
                c.SortMode = DataGridViewColumnSortMode.Automatic;
                c.Width = _tbl.Types[j] == 7 ? 150 : 80;
                string note = _def != null ? _def.Notes[j] : null;
                if (!string.IsNullOrEmpty(note) && note == note.ToUpperInvariant() && note.Any(char.IsLetter))
                    c.HeaderCell.Style.ForeColor = Color.FromArgb(255, 140, 60); // onemli: hiz / sure sutunlari turuncu
                c.ToolTipText = note;
            }
            // Ana skill tablosunda en cok aranan sutunlar (sure, cooldown, menzil, MP) adin hemen yanina
            if (_def != null && _def.Prefix.Equals("Skill_Magic_Main", StringComparison.OrdinalIgnoreCase))
            {
                var order = new List<int> { 0, 1, 2, 3 }; // gizli __i, no, ingilizce ad, ad
                foreach (var nm in new[] { "iCastTime", "iReCastTime", "iValidDist", "iExhaustMSP", "iNeedLevel" })
                {
                    int j = Array.IndexOf(_def.Names, nm);
                    if (j >= 0 && j + 1 < grid.Columns.Count && !order.Contains(j + 1)) order.Add(j + 1);
                }
                for (int c = 0; c < grid.Columns.Count; c++) if (!order.Contains(c)) order.Add(c);
                for (int k = 0; k < order.Count; k++) grid.Columns[order[k]].DisplayIndex = k;
            }
            ApplyTechVisibility();
            ApplyFilter();
        }

        void ShowColHelp(int col)
        {
            if (_tbl == null || col <= 0) return;
            if (col > _tbl.Types.Length) { lblCol.Text = "Skill adi: Skill_Magic_Main tablosundan okunur (degistirilemez)."; return; }
            int j = col - 1;
            string note = _def != null ? _def.Notes[j] : "";
            string[] tn = { "", "sbyte", "byte", "short", "ushort", "int", "uint", "yazi", "float", "double" };
            int ty = _tbl.Types[j];
            lblCol.Text = (j + 1) + " " + (_def != null ? _def.Names[j] : "Sutun") + "  [" + (ty > 0 && ty < tn.Length ? tn[ty] : "?") + "]  " + note;
        }

        void ApplyFilter()
        {
            if (_dt == null) return;
            string f = tbFilter.Text.Trim().Replace("'", "''");
            if (f.Length == 0) { _dt.DefaultView.RowFilter = ""; return; }
            var parts = new List<string>();
            for (int j = 0; j < _tbl.Types.Length && j < 4; j++)
            {
                string cn = "[" + ColName(j).Replace("]", "\\]") + "]";
                parts.Add(_tbl.Types[j] == 7 ? cn + " LIKE '%" + f + "%'" : "CONVERT(" + cn + ", 'System.String') LIKE '%" + f + "%'");
            }
            if (_dt.Columns.Contains(SkillNameCol)) parts.Add("[" + SkillNameCol + "] LIKE '%" + f + "%'");
            try { _dt.DefaultView.RowFilter = string.Join(" OR ", parts.ToArray()); }
            catch { _dt.DefaultView.RowFilter = ""; }
        }

        void MarkDirty() { _dirty = true; UpdateSave(); }

        void UpdateSave()
        {
            btnSave.Text = _dirty ? "KAYDET *" : "KAYDET";
            btnSave.BackColor = _dirty ? Color.FromArgb(170, 110, 20) : Color.FromArgb(120, 90, 30);
        }

        DataRow CurrentRow()
        {
            if (grid.CurrentRow == null) return null;
            var v = grid.CurrentRow.DataBoundItem as DataRowView;
            return v == null ? null : v.Row;
        }

        void CopyRow()
        {
            var r = CurrentRow();
            if (r == null) { lblInfo.Text = "Once bir satir sec."; return; }
            var n = _dt.NewRow();
            n.ItemArray = (object[])r.ItemArray.Clone();
            n[0] = -1;
            _dt.Rows.Add(n);
            MarkDirty();
            lblInfo.Text = "Satir kopyalandi (listenin sonunda). Ilk sutundaki numarayi baska bir numara yap, yoksa oyun ikisinden birini kullanir.";
        }

        void DeleteRow()
        {
            var r = CurrentRow();
            if (r == null) { lblInfo.Text = "Once bir satir sec."; return; }
            if (MessageBox.Show("Satir " + r[1] + " silinsin mi?", "TBL", MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            r.Delete();
            MarkDirty();
        }

        void Save()
        {
            if (_tbl == null || _dt == null) return;
            grid.EndEdit();
            var rows = new List<object[]>();
            var raws = new List<byte[][]>();
            var ids = new HashSet<string>();
            foreach (DataRow r in _dt.Rows)
            {
                if (r.RowState == DataRowState.Deleted) continue;
                var vals = new object[_tbl.Types.Length];
                for (int j = 0; j < vals.Length; j++)
                {
                    object v = r[j + 1];
                    if (v == DBNull.Value) v = _tbl.Types[j] == 7 ? (object)"" : 0;
                    string why;
                    if (!TblFile.InRange(_tbl.Types[j], v, out why))
                    {
                        MessageBox.Show("Satir " + r[1] + ", " + ColName(j) + ": deger " + why + " arasinda olmali.\r\nKaydedilmedi.", "TBL");
                        return;
                    }
                    vals[j] = v;
                }
                ids.Add(Convert.ToString(vals[0]));
                rows.Add(vals);
                int orig = Convert.ToInt32(r[0]);
                raws.Add(orig >= 0 && orig < _tbl.Raw.Count ? _tbl.Raw[orig] : null);
            }
            if (ids.Count != rows.Count &&
                MessageBox.Show("Ayni numarali (1. sutun) birden fazla satir var. Oyun bunlardan sadece birini kullanir. Yine de kaydedilsin mi?", "TBL",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes) return;
            try
            {
                var bdir = Path.Combine(Path.GetDirectoryName(_path), BackupDir);
                Directory.CreateDirectory(bdir);
                var bfile = Path.Combine(bdir, Path.GetFileName(_path));
                bool first = !File.Exists(bfile);
                if (first) File.Copy(_path, bfile);
                var nt = new TblFile { Types = _tbl.Types, Rows = rows, Raw = raws };
                var bytes = nt.Encode();
                TblFile check;
                var tmp = _path + ".yeni";
                File.WriteAllBytes(tmp, bytes);
                check = TblFile.Load(tmp); // yazdigimiz dosya geri okunabiliyor mu
                if (check.Rows.Count != rows.Count) throw new InvalidDataException("Geri okuma kontrolu tutmadi.");
                File.Copy(tmp, _path, true);
                File.Delete(tmp);
                _tbl = nt;
                // satir indekslerini yeni sira ile esle
                _tbl.Raw = raws;
                BuildTable();
                _dirty = false;
                UpdateSave();
                lblInfo.Text = "Kaydedildi: " + Path.GetFileName(_path) + (first ? " (orijinali Data\\" + BackupDir + " klasorune yedeklendi)" : "") +
                               ". Oyunu yeniden ac.";
            }
            catch (Exception ex) { MessageBox.Show("Kaydedilemedi, dosya degismedi.\r\n\r\n" + ex.Message, "TBL"); }
        }

        void Restore()
        {
            if (_path == null) return;
            var bfile = Path.Combine(Path.GetDirectoryName(_path), BackupDir, Path.GetFileName(_path));
            if (!File.Exists(bfile)) { MessageBox.Show("Bu dosyanin yedegi yok (editorle hic kaydedilmemis).", "TBL"); return; }
            if (MessageBox.Show(Path.GetFileName(_path) + " orijinal haline donsun mu?", "TBL", MessageBoxButtons.YesNo) != DialogResult.Yes) return;
            try
            {
                File.Copy(bfile, _path, true);
                var p = _path; _path = null; _dirty = false;
                foreach (FileOpt fo in lbFiles.Items) if (fo.Path == p) { lbFiles.SelectedItem = null; lbFiles.SelectedItem = fo; break; }
                if (_path == null) { _path = p; _tbl = TblFile.Load(p); BuildTable(); }
                lblInfo.Text = "Orijinal geri yuklendi.";
            }
            catch (Exception ex) { MessageBox.Show("Geri yuklenemedi: " + ex.Message, "TBL"); }
        }
    }
}
