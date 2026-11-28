using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

namespace KOEditor
{
    // Editordeki tum esya listeleri: fare ile uzerine gelince oyundaki gibi bilgi kutusu + esyanin resmi.
    public static class ItemHover
    {
        public static Func<int, ItemRow> Lookup = id => null;   // MainForm baglaninca ayarlar
        public static Func<int, Bitmap> Icon = id => null;

        static ItemTipPopup _pop;
        static int _shown;
        static readonly Dictionary<int, ItemRow> _cache = new Dictionary<int, ItemRow>();

        public static void ClearCache() { _cache.Clear(); }

        static ItemRow Get(int id)
        {
            if (id <= 0) return null;
            ItemRow it;
            if (_cache.TryGetValue(id, out it)) return it;
            try { it = Lookup(id); } catch { it = null; }
            _cache[id] = it;
            return it;
        }

        public static void Show(Control owner, int id)
        {
            if (id <= 0) { Hide(); return; }
            var it = Get(id);
            if (it == null) { Hide(); return; }
            if (_pop == null || _pop.IsDisposed) _pop = new ItemTipPopup();
            if (_shown != id)
            {
                Bitmap ic = null;
                try { ic = Icon(id); } catch { }
                _pop.View.SetItem(it, null, null, ic);
                _shown = id;
            }
            _pop.ShowAt(owner, Control.MousePosition);
        }

        public static void Hide()
        {
            _shown = 0;
            if (_pop != null && !_pop.IsDisposed && _pop.Visible) _pop.Hide();
        }

        public static void Attach(ListView lv, Func<ListViewItem, int> idOf)
        {
            lv.ShowItemToolTips = false;
            lv.MouseMove += (s, e) =>
            {
                var li = lv.GetItemAt(e.X, e.Y);
                Show(lv, li == null ? 0 : idOf(li));
            };
            lv.MouseLeave += (s, e) => Hide();
        }

        public static void Attach(DataGridView g, Func<int, int> idOfRow)
        {
            g.ShowCellToolTips = false;
            g.CellMouseEnter += (s, e) => Show(g, e.RowIndex >= 0 ? idOfRow(e.RowIndex) : 0);
            g.CellMouseLeave += (s, e) => Hide();
            g.MouseLeave += (s, e) => Hide();
        }

        public static void Attach(ListBox lb, Func<object, int> idOf)
        {
            lb.MouseMove += (s, e) =>
            {
                int i = lb.IndexFromPoint(e.Location);
                Show(lb, i >= 0 && i < lb.Items.Count ? idOf(lb.Items[i]) : 0);
            };
            lb.MouseLeave += (s, e) => Hide();
        }

        // Liste kutusuna simge cizer (32 px)
        public static void DrawIcons(ListBox lb, Func<object, int> idOf)
        {
            lb.DrawMode = DrawMode.OwnerDrawFixed;
            lb.ItemHeight = 34;
            lb.DrawItem += (s, e) =>
            {
                e.DrawBackground();
                if (e.Index < 0 || e.Index >= lb.Items.Count) return;
                var o = lb.Items[e.Index];
                Bitmap ic = null;
                try { ic = Icon(idOf(o)); } catch { }
                var r = new Rectangle(e.Bounds.X + 2, e.Bounds.Y + 1, 32, 32);
                if (ic != null)
                {
                    float uv = 45f / 64f;
                    e.Graphics.DrawImage(ic, r, new RectangleF(0, 0, ic.Width * uv, ic.Height * uv), GraphicsUnit.Pixel);
                }
                TextRenderer.DrawText(e.Graphics, Convert.ToString(o), lb.Font, new Rectangle(e.Bounds.X + 38, e.Bounds.Y, e.Bounds.Width - 38, e.Bounds.Height),
                    (e.State & DrawItemState.Selected) != 0 ? Color.White : lb.ForeColor, TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
            };
        }
    }
}
