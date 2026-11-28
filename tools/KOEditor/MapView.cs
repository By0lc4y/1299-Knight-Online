using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    // Bolge haritasi: minimap resmi (varsa) uzerinde spawn alanlarini kutucuk olarak cizer.
    //  - Sol tik: sec. Secili kutuyu surukle = tasi, koselerinden surukle = boyutunu degistir.
    //  - Bos yerde sol/sag surukle = haritayi kaydir, tekerlek = yakinlastir.
    //  - Cift tik: o noktaya yeni spawn ekleme istegi (PlaceRequested).
    // Oyun koordinati: X saga, Z yukari (istemci minimapi gibi).
    public class MapView : Control
    {
        public Bitmap Background;
        public float MapSize = 1024;
        public List<SpawnRow> Rows = new List<SpawnRow>();
        public SpawnRow Selected;
        public bool ShowMobs = true, ShowNpcs = true;
        public Func<SpawnRow, string> LabelOf;
        public PointF? Marker; // "+konum" ile girilen nokta

        public event Action SelectionChanged;
        public event Action<SpawnRow> RowEdited;      // surukleme bitti
        public event Action<int, int> PlaceRequested;  // cift tik (dunya x, z)
        public event Action<int, int> MouseWorld;      // fare altindaki koordinat

        float _scale = 1, _ox, _oy;
        bool _fitted;

        enum Drag { None, Pan, Move, Resize }
        Drag _drag;
        Point _dragStart;
        float _panOx, _panOy;
        SpawnRow _orig;
        int _corner; // 0 sol-alt(min x,min z), 1 sag-alt, 2 sag-ust, 3 sol-ust

        static readonly Color MobColor = Color.FromArgb(230, 80, 60);
        static readonly Color NpcColor = Color.FromArgb(80, 170, 255);
        static readonly Color SelColor = Color.FromArgb(255, 220, 80);

        public MapView()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            BackColor = Color.FromArgb(18, 18, 18);
        }

        public void Fit()
        {
            if (Width <= 0 || Height <= 0 || MapSize <= 0) return;
            _scale = Math.Min(Width, Height) / MapSize;
            _ox = (Width - MapSize * _scale) / 2;
            _oy = (Height - MapSize * _scale) / 2;
            _fitted = true;
            Invalidate();
        }

        public void CenterOn(SpawnRow r)
        {
            if (r == null) return;
            if (_scale < Math.Min(Width, Height) / MapSize * 3) _scale = Math.Min(Width, Height) / MapSize * 3;
            var c = new PointF((r.MinX + r.MaxX) / 2f, (r.MinZ + r.MaxZ) / 2f);
            _ox = Width / 2f - c.X * _scale;
            _oy = Height / 2f - (MapSize - c.Y) * _scale;
            Invalidate();
        }

        public bool Visible_(SpawnRow r) { return r.IsNpc ? ShowNpcs : ShowMobs; }

        PointF ToScreen(float x, float z) { return new PointF(_ox + x * _scale, _oy + (MapSize - z) * _scale); }
        PointF ToWorld(Point p) { return new PointF((p.X - _ox) / _scale, MapSize - (p.Y - _oy) / _scale); }

        RectangleF ScreenRect(SpawnRow r)
        {
            var a = ToScreen(r.MinX, r.MaxZ);
            var b = ToScreen(r.MaxX, r.MinZ);
            var rc = RectangleF.FromLTRB(a.X, a.Y, b.X, b.Y);
            if (rc.Width < 8) rc.Inflate((8 - rc.Width) / 2, 0);
            if (rc.Height < 8) rc.Inflate(0, (8 - rc.Height) / 2);
            return rc;
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            if (!_fitted && Width > 0) Fit();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(BackColor);
            g.InterpolationMode = _scale * MapSize > 2048 ? InterpolationMode.NearestNeighbor : InterpolationMode.Bilinear;
            var tl = ToScreen(0, MapSize);
            var full = new RectangleF(tl.X, tl.Y, MapSize * _scale, MapSize * _scale);
            if (Background != null) g.DrawImage(Background, full);
            else
            {
                using (var b = new SolidBrush(Color.FromArgb(36, 40, 34))) g.FillRectangle(b, full);
                using (var pen = new Pen(Color.FromArgb(60, 70, 60)))
                    for (int m = 0; m <= MapSize; m += 128)
                    {
                        var p1 = ToScreen(m, 0); var p2 = ToScreen(m, MapSize);
                        g.DrawLine(pen, p1, p2);
                        p1 = ToScreen(0, m); p2 = ToScreen(MapSize, m);
                        g.DrawLine(pen, p1, p2);
                    }
            }
            using (var pen = new Pen(Color.FromArgb(120, 120, 120))) g.DrawRectangle(pen, full.X, full.Y, full.Width, full.Height);

            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var font = new Font("Segoe UI", 8f))
            {
                foreach (var r in Rows)
                {
                    if (r == Selected || !Visible_(r)) continue;
                    DrawRow(g, r, r.IsNpc ? NpcColor : MobColor, font, false);
                }
                if (Selected != null && Rows.Contains(Selected)) DrawRow(g, Selected, SelColor, font, true);
            }

            if (Marker.HasValue)
            {
                var m = ToScreen(Marker.Value.X, Marker.Value.Y);
                using (var pen = new Pen(Color.Lime, 2))
                {
                    g.DrawLine(pen, m.X - 9, m.Y, m.X + 9, m.Y);
                    g.DrawLine(pen, m.X, m.Y - 9, m.X, m.Y + 9);
                    g.DrawEllipse(pen, m.X - 6, m.Y - 6, 12, 12);
                }
            }
        }

        void DrawRow(Graphics g, SpawnRow r, Color c, Font font, bool sel)
        {
            var rc = ScreenRect(r);
            using (var fill = new SolidBrush(Color.FromArgb(sel ? 90 : 55, c)))
            using (var pen = new Pen(c, sel ? 2f : 1f))
            {
                if (r.IsNpc && r.MaxX - r.MinX <= 2) { g.FillEllipse(fill, rc); g.DrawEllipse(pen, rc); }
                else { g.FillRectangle(fill, rc); g.DrawRectangle(pen, rc.X, rc.Y, rc.Width, rc.Height); }
            }
            if (sel)
            {
                foreach (var h in Handles(r))
                    using (var b = new SolidBrush(SelColor)) g.FillRectangle(b, h);
            }
            if (LabelOf != null && (sel || _scale * MapSize > 1800))
            {
                string t = LabelOf(r);
                using (var b = new SolidBrush(sel ? SelColor : Color.FromArgb(230, 255, 255, 255)))
                using (var sh = new SolidBrush(Color.FromArgb(180, 0, 0, 0)))
                {
                    g.DrawString(t, font, sh, rc.X + 1, rc.Bottom + 2);
                    g.DrawString(t, font, b, rc.X, rc.Bottom + 1);
                }
            }
        }

        RectangleF[] Handles(SpawnRow r)
        {
            var rc = ScreenRect(r);
            const float h = 7;
            return new[] {
                new RectangleF(rc.Left - h / 2, rc.Bottom - h / 2, h, h),
                new RectangleF(rc.Right - h / 2, rc.Bottom - h / 2, h, h),
                new RectangleF(rc.Right - h / 2, rc.Top - h / 2, h, h),
                new RectangleF(rc.Left - h / 2, rc.Top - h / 2, h, h) };
        }

        SpawnRow HitTest(Point p)
        {
            // En kucuk alan once (buyuk alanlarin icindeki kucukleri secebilmek icin)
            return Rows.Where(r => Visible_(r) && ScreenRect(r).Contains(p))
                       .OrderBy(r => (long)(r.MaxX - r.MinX + 1) * (r.MaxZ - r.MinZ + 1)).FirstOrDefault();
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            Focus();
            _dragStart = e.Location;
            if (e.Button == MouseButtons.Left)
            {
                if (Selected != null)
                {
                    var hs = Handles(Selected);
                    for (int i = 0; i < 4; i++)
                        if (RectangleF.Inflate(hs[i], 3, 3).Contains(e.Location)) { _drag = Drag.Resize; _corner = i; _orig = Selected.Clone(); return; }
                }
                var hit = HitTest(e.Location);
                if (hit != null)
                {
                    if (hit != Selected) { Selected = hit; Invalidate(); if (SelectionChanged != null) SelectionChanged(); }
                    _drag = Drag.Move; _orig = hit.Clone();
                    return;
                }
            }
            _drag = Drag.Pan; _panOx = _ox; _panOy = _oy;
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            var w = ToWorld(e.Location);
            if (MouseWorld != null) MouseWorld((int)Math.Round(w.X), (int)Math.Round(w.Y));
            switch (_drag)
            {
                case Drag.Pan:
                    _ox = _panOx + e.X - _dragStart.X; _oy = _panOy + e.Y - _dragStart.Y; Invalidate(); break;
                case Drag.Move:
                {
                    int dx = (int)Math.Round((e.X - _dragStart.X) / _scale), dz = (int)Math.Round(-(e.Y - _dragStart.Y) / _scale);
                    var cur = _orig.Clone();
                    cur.Move(dx, dz);
                    CopyInto(cur, Selected);
                    Invalidate();
                    break;
                }
                case Drag.Resize:
                {
                    int x = (int)Math.Round(w.X), z = (int)Math.Round(w.Y);
                    int minX = _orig.MinX, maxX = _orig.MaxX, minZ = _orig.MinZ, maxZ = _orig.MaxZ;
                    if (_corner == 0 || _corner == 3) minX = Math.Min(x, maxX); else maxX = Math.Max(x, minX);
                    if (_corner == 0 || _corner == 1) minZ = Math.Min(z, maxZ); else maxZ = Math.Max(z, minZ);
                    var cur = _orig.Clone();
                    cur.SetArea(minX, minZ, maxX, maxZ);
                    CopyInto(cur, Selected);
                    Invalidate();
                    break;
                }
                default:
                    Cursor = Selected != null && Handles(Selected).Any(h => RectangleF.Inflate(h, 3, 3).Contains(e.Location)) ? Cursors.SizeAll
                           : HitTest(e.Location) != null ? Cursors.Hand : Cursors.Default;
                    break;
            }
        }

        static void CopyInto(SpawnRow src, SpawnRow dst)
        {
            dst.LeftX = src.LeftX; dst.RightX = src.RightX; dst.TopZ = src.TopZ; dst.BottomZ = src.BottomZ;
            dst.LimitMinX = src.LimitMinX; dst.LimitMaxX = src.LimitMaxX; dst.LimitMinZ = src.LimitMinZ; dst.LimitMaxZ = src.LimitMaxZ;
            dst.Path = src.Path;
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            var d = _drag;
            _drag = Drag.None;
            if ((d == Drag.Move || d == Drag.Resize) && Selected != null && _orig != null &&
                (_orig.LeftX != Selected.LeftX || _orig.RightX != Selected.RightX || _orig.TopZ != Selected.TopZ || _orig.BottomZ != Selected.BottomZ))
                if (RowEdited != null) RowEdited(Selected);
            if (d == Drag.Pan && e.Button == MouseButtons.Left && Math.Abs(e.X - _dragStart.X) + Math.Abs(e.Y - _dragStart.Y) < 3 && Selected != null)
            {
                Selected = null; Invalidate(); if (SelectionChanged != null) SelectionChanged();
            }
        }

        protected override void OnMouseDoubleClick(MouseEventArgs e)
        {
            base.OnMouseDoubleClick(e);
            if (e.Button != MouseButtons.Left || HitTest(e.Location) != null) return;
            var w = ToWorld(e.Location);
            if (PlaceRequested != null) PlaceRequested((int)Math.Round(w.X), (int)Math.Round(w.Y));
        }

        protected override void OnMouseWheel(MouseEventArgs e)
        {
            base.OnMouseWheel(e);
            var w = ToWorld(e.Location);
            float f = e.Delta > 0 ? 1.25f : 0.8f;
            float min = Math.Min(Width, Height) / MapSize * 0.5f, max = 40f;
            _scale = Math.Max(min, Math.Min(max, _scale * f));
            _ox = e.X - w.X * _scale;
            _oy = e.Y - (MapSize - w.Y) * _scale;
            Invalidate();
        }
    }
}
