using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Linq;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace KOEditor
{
    // Oyundaki envanter penceresinin aynisi: kusanma yuvalari + 28 canta yuvasi + cop kutusu.
    // Fareyle surukle-birak: canta <-> kusanma, yer degistirme, arama listesinden ekleme, cop kutusuna atma.
    public class InventoryView : Control
    {
        public const int Trash = -2;
        const string DragFmt = "KOEditor.Slot";

        ClientData _cd;
        Bitmap _bg;
        Size _size = new Size(366, 578);
        Point _origin = new Point(-2, 0);
        readonly Rectangle[] _rects = new Rectangle[Db.SlotTotal];
        Rectangle _trash;
        readonly Dictionary<int, Bitmap> _icons = new Dictionary<int, Bitmap>();
        readonly ToolTip _tip = new ToolTip { InitialDelay = 250, ReshowDelay = 100, AutoPopDelay = 15000 };
        ItemTipPopup _pop;
        // oyundaki "Weight" ve para yazilarinin yeri (ka/el_inventory_us.uif: text_weight, text_gold)
        Rectangle _weightRc = new Rectangle(14, 320, 170, 18), _goldRc = new Rectangle(238, 321, 110, 15);
        Rectangle _charRc = new Rectangle(12, 48, 176, 260);
        int _hover = -1, _dropTarget = -1;
        bool _dropOk;
        Point _downAt; int _downSlot = -1;
        readonly ContextMenuStrip _menu = new ContextMenuStrip();
        int _menuSlot = -1;

        public CharInfo Char;
        public Func<int, ItemRow> Lookup = id => null;
        public bool FreeHands; // editor: her silah/kalkan iki ele de konabilir, cift el kontrolu yok
        public Func<int> NewItemCount = () => 1;
        public event Action Changed;
        public event Action<string> Message;
        public event Action<int> EditRequested;

        public InventoryView()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            AllowDrop = true;
            BackColor = Color.FromArgb(28, 26, 24);
            SetLayout(null, null);
            _menu.Items.Add("Giydir / cantaya al", null, (s, e) => ToggleEquip(_menuSlot));
            _menu.Items.Add("Adet / dayaniklilik degistir...", null, (s, e) => { if (EditRequested != null) EditRequested(_menuSlot); });
            _menu.Items.Add(new ToolStripSeparator());
            _menu.Items.Add("Esyayi sil", null, (s, e) => DeleteSlot(_menuSlot, true));
        }

        // Varsayilan yerlesim (istemci dosyasi yoksa): oyundaki el_inventory_us.uif ile ayni koordinatlar.
        static readonly int[][] DefEquip = {
            new[]{196,50}, new[]{251,50}, new[]{306,50}, new[]{196,103}, new[]{251,103}, new[]{306,103}, new[]{196,156},
            new[]{251,156}, new[]{306,156}, new[]{196,209}, new[]{251,209}, new[]{305,209}, new[]{196,262}, new[]{251,263} };
        static readonly int[] DefTrash = { 306, 263 };
        static readonly int[] DefInvX = { 14, 63, 111, 160, 209, 257, 306 };
        static readonly int[] DefInvY = { 349, 399, 448, 498 };

        public void SetLayout(ClientData cd, UiNode ui)
        {
            _cd = cd;
            if (_bg != null) { _bg.Dispose(); _bg = null; }
            foreach (var b in _icons.Values) if (b != null) b.Dispose();
            _icons.Clear();

            for (int i = 0; i < Db.EquipSlots; i++) _rects[i] = new Rectangle(DefEquip[i][0] + 2, DefEquip[i][1], 45, 45);
            for (int i = 0; i < Db.BagSlots; i++) _rects[Db.EquipSlots + i] = new Rectangle(DefInvX[i % 7] + 2, DefInvY[i / 7], 45, 45);
            _trash = new Rectangle(DefTrash[0] + 2, DefTrash[1], 45, 45);
            _size = new Size(366, 578); _origin = new Point(-2, 0);
            _weightRc = new Rectangle(14, 320, 170, 18); _goldRc = new Rectangle(238, 321, 110, 15);

            if (ui != null && cd != null)
            {
                _origin = new Point(ui.L, ui.T);
                _size = new Size(ui.R - ui.L, ui.B - ui.T);
                foreach (var n in UiRender.All(ui))
                {
                    int idx;
                    if (n.Type == UiNode.TString && (n.Id == "text_weight" || n.Id == "text_gold"))
                    {
                        var trc = new Rectangle(n.L - _origin.X, n.T - _origin.Y, n.R - n.L, n.B - n.T);
                        if (n.Id == "text_weight") _weightRc = trc; else _goldRc = trc;
                        continue;
                    }
                    if (n.Type != UiNode.TArea || !int.TryParse(n.Id, out idx)) continue;
                    var rc = new Rectangle(n.L - _origin.X, n.T - _origin.Y, n.R - n.L, n.B - n.T);
                    if (n.AreaType == UiNode.AreaSlot)
                    {
                        if (idx >= 0 && idx < Db.EquipSlots) _rects[idx] = rc;
                        else if (idx == Db.EquipSlots) _trash = rc;
                    }
                    else if (n.AreaType == UiNode.AreaInv && idx >= 0 && idx < Db.BagSlots)
                        _rects[Db.EquipSlots + idx] = rc;
                }
                int w, h;
                var px = UiRender.Compose(ui, cd, out w, out h);
                _bg = ToBitmap(px, w, h);
            }
            Size = _size;
            Invalidate();
        }

        public static Bitmap ToBitmap(int[] px, int w, int h)
        {
            var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb);
            var data = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            for (int y = 0; y < h; y++) Marshal.Copy(px, y * w, data.Scan0 + y * data.Stride, w);
            bmp.UnlockBits(data);
            return bmp;
        }

        public Bitmap Icon(int itemId)
        {
            if (itemId <= 0 || _cd == null) return null;
            Bitmap b;
            if (_icons.TryGetValue(itemId, out b)) return b;
            var t = _cd.GetIcon(itemId);
            b = t == null ? null : ToBitmap(t.Argb, t.W, t.H);
            _icons[itemId] = b;
            return b;
        }

        public void RefreshView() { Invalidate(); }

        int SlotAt(Point p)
        {
            for (int i = 0; i < Db.SlotTotal; i++) if (_rects[i].Contains(p)) return i;
            if (_trash.Contains(p)) return Trash;
            return -1;
        }

        // ---------------- cizim ----------------
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            if (_bg != null) g.DrawImageUnscaled(_bg, 0, 0);
            else PaintFallbackFrame(g);

            using (var cntFont = new Font("Arial", 8f, FontStyle.Bold))
            using (var smallFont = new Font("Segoe UI", 7f))
            {
                for (int i = 0; i < Db.SlotTotal; i++)
                {
                    var rc = _rects[i];
                    var s = Char != null ? Char.Slots[i] : null;
                    if (s != null && !s.IsEmpty) DrawItem(g, rc, s, cntFont, smallFont);
                    else if (_bg == null && i < Db.EquipSlots)
                        TextRenderer.DrawText(g, ItemInfo.EquipNames[i], smallFont, rc, Color.FromArgb(120, 120, 120),
                            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak);
                    if (i == _hover && _dropTarget < 0)
                        using (var p = new Pen(Color.FromArgb(220, 255, 230, 140), 2)) g.DrawRectangle(p, rc.X, rc.Y, rc.Width - 1, rc.Height - 1);
                }
                if (_bg == null) TextRenderer.DrawText(g, "Cop", smallFont, _trash, Color.IndianRed,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
            }

            if (_dropTarget != -1)
            {
                var rc = _dropTarget == Trash ? _trash : _rects[_dropTarget];
                using (var b = new SolidBrush(_dropOk ? Color.FromArgb(70, 60, 220, 90) : Color.FromArgb(80, 230, 50, 50)))
                    g.FillRectangle(b, rc);
                using (var p = new Pen(_dropOk ? Color.LimeGreen : Color.Red, 2)) g.DrawRectangle(p, rc.X, rc.Y, rc.Width - 1, rc.Height - 1);
            }

            PaintStatus(g);

            if (Char == null)
                TextRenderer.DrawText(g, "Soldan bir karakter sec", Font, new Rectangle(10, 150, 180, 40), Color.Gainsboro,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.WordBreak);
        }

        // Oyundaki gibi: Agirlik x / y ve para. Max agirlik sunucudaki gibi (STR + esya STR bonusu) * 50.
        public void Totals(out double weight, out double maxWeight)
        {
            weight = 0; maxWeight = 0;
            if (Char == null) return;
            int strBonus = 0;
            for (int i = 0; i < Db.SlotTotal; i++)
            {
                var sl = Char.Slots[i];
                if (sl.IsEmpty) continue;
                var it = Lookup(sl.ItemId);
                if (it == null) continue;
                weight += it.Weight * (it.Countable != 0 ? Math.Max(1, (int)sl.Count) : 1);
                if (i < Db.EquipSlots && it.Bonus != null && it.Bonus.Length > 0) strBonus += it.Bonus[0];
            }
            weight /= 10.0;
            maxWeight = (Char.Str + strBonus) * 50 / 10.0;
        }

        void PaintStatus(Graphics g)
        {
            if (Char == null) return;
            double w, mw;
            Totals(out w, out mw);
            using (var f = new Font("Tahoma", 8.5f))
            using (var fb = new Font("Tahoma", 8.5f, FontStyle.Bold))
            {
                if (_bg == null)
                {
                    using (var b = new SolidBrush(Color.FromArgb(20, 18, 16)))
                    { g.FillRectangle(b, _weightRc); g.FillRectangle(b, _goldRc); }
                    TextRenderer.DrawText(g, "Noah", f, new Point(_goldRc.X - 36, _goldRc.Y), Color.FromArgb(214, 178, 96));
                }
                var wc = w > mw ? Color.FromArgb(255, 90, 70) : Color.FromArgb(235, 235, 235);
                TextRenderer.DrawText(g, "Agirlik : " + w.ToString("0.0") + " / " + mw.ToString("0.0"), f, _weightRc, wc,
                    TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix);
                TextRenderer.DrawText(g, Char.Gold.ToString("N0"), fb, _goldRc, Color.FromArgb(255, 230, 150),
                    TextFormatFlags.VerticalCenter | TextFormatFlags.Right | TextFormatFlags.NoPrefix);
                // karakter cercevesinde ad / sinif / seviye
                var top = new Rectangle(_charRc.X, _charRc.Y + 4, _charRc.Width, 18);
                TextRenderer.DrawText(g, Char.Name, fb, top, Color.FromArgb(255, 230, 150), TextFormatFlags.HorizontalCenter | TextFormatFlags.NoPrefix);
                top.Y += 16;
                TextRenderer.DrawText(g, "Lv " + Char.Level + "  " + ClassLabel(Char.Class), f, top, Color.Gainsboro, TextFormatFlags.HorizontalCenter | TextFormatFlags.NoPrefix);
            }
        }

        public Func<short, string> ClassLabel = c => c.ToString();

        void PaintFallbackFrame(Graphics g)
        {
            using (var b = new LinearGradientBrush(new Rectangle(0, 0, _size.Width, _size.Height), Color.FromArgb(60, 56, 50), Color.FromArgb(35, 33, 30), 90f))
                g.FillRectangle(b, 0, 0, _size.Width, _size.Height);
            using (var p = new Pen(Color.FromArgb(170, 130, 60), 2))
            {
                g.DrawRectangle(p, 1, 1, _size.Width - 3, _size.Height - 3);
                g.DrawRectangle(p, 12, 48, 176, 260);
                foreach (var rc in _rects.Concat(new[] { _trash }))
                {
                    using (var bb = new SolidBrush(Color.FromArgb(70, 70, 70))) g.FillRectangle(bb, rc);
                    g.DrawRectangle(p, rc);
                }
            }
            TextRenderer.DrawText(g, "Karakter", Font, new Rectangle(12, 48, 176, 260), Color.FromArgb(150, 150, 150),
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }

        void DrawItem(Graphics g, Rectangle rc, InvSlot s, Font cntFont, Font smallFont)
        {
            var it = Lookup(s.ItemId);
            var icon = Icon(s.ItemId);
            if (icon != null)
            {
                // istemci gibi: 64x64 dokunun sol ust 45x45 kismi
                float uv = 45f / 64f;
                g.DrawImage(icon, rc, new RectangleF(0, 0, icon.Width * uv, icon.Height * uv), GraphicsUnit.Pixel);
            }
            else
            {
                var col = it != null ? ItemInfo.GroupColor(ItemInfo.GroupOf(it.Kind)) : Color.DimGray;
                var r2 = Rectangle.Inflate(rc, -2, -2);
                using (var b = new LinearGradientBrush(r2, ControlPaint.Light(col), ControlPaint.Dark(col), 90f)) g.FillRectangle(b, r2);
                g.DrawRectangle(Pens.Black, r2);
                TextRenderer.DrawText(g, it != null ? it.Name : s.ItemId.ToString(), smallFont, r2, Color.White,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak | TextFormatFlags.EndEllipsis);
            }
            if (it != null && it.Countable != 0)
            {
                string c = s.Count.ToString();
                var sz = TextRenderer.MeasureText(c, cntFont);
                var p = new Point(rc.Right - sz.Width + 2, rc.Bottom - sz.Height + 1);
                TextRenderer.DrawText(g, c, cntFont, new Point(p.X + 1, p.Y + 1), Color.Black);
                TextRenderer.DrawText(g, c, cntFont, p, Color.White);
            }
        }

        // ---------------- fare ----------------
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int s = SlotAt(e.Location);
            if (s != _hover)
            {
                _hover = s;
                Invalidate();
                string tip = "";
                HidePopup();
                if (s == Trash) tip = "Cop kutusu: esyayi buraya surukleyip birakirsan silinir.";
                else if (s >= 0 && Char != null)
                {
                    var sl = Char.Slots[s];
                    if (sl.IsEmpty) tip = ItemInfo.SlotName(s) + " (bos)";
                    else ShowPopup(sl, e.Location);
                }
                _tip.SetToolTip(this, tip);
            }
            if (e.Button == MouseButtons.Left && _downSlot >= 0 && Char != null && !Char.Slots[_downSlot].IsEmpty
                && (Math.Abs(e.X - _downAt.X) > 3 || Math.Abs(e.Y - _downAt.Y) > 3))
            {
                int from = _downSlot;
                _downSlot = -1;
                HidePopup();
                var data = new DataObject();
                data.SetData(DragFmt, from);
                DoDragDrop(data, DragDropEffects.Move);
            }
        }

        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); _hover = -1; HidePopup(); Invalidate(); }

        void ShowPopup(InvSlot sl, Point at)
        {
            try
            {
                if (_pop == null || _pop.IsDisposed) _pop = new ItemTipPopup();
                _pop.View.SetItem(Lookup(sl.ItemId), sl, Char, Icon(sl.ItemId));
                _pop.ShowAt(this, PointToScreen(at));
            }
            catch { }
        }

        public void HidePopup() { if (_pop != null && !_pop.IsDisposed && _pop.Visible) _pop.Hide(); }

        protected override void Dispose(bool disposing)
        {
            if (disposing && _pop != null) _pop.Dispose();
            base.Dispose(disposing);
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            HidePopup();
            int s = SlotAt(e.Location);
            if (e.Button == MouseButtons.Left) { _downAt = e.Location; _downSlot = s; }
            if (e.Button == MouseButtons.Right && s >= 0 && Char != null && !Char.Slots[s].IsEmpty)
            {
                _menuSlot = s;
                _menu.Items[0].Text = s < Db.EquipSlots ? "Cikar (cantaya al)" : "Giydir";
                _menu.Items[0].Enabled = s < Db.EquipSlots || ItemInfo.IsEquippable(Lookup(Char.Slots[s].ItemId));
                _menu.Show(this, e.Location);
            }
        }

        protected override void OnMouseUp(MouseEventArgs e) { base.OnMouseUp(e); _downSlot = -1; }

        protected override void OnMouseDoubleClick(MouseEventArgs e)
        {
            base.OnMouseDoubleClick(e);
            int s = SlotAt(e.Location);
            if (s >= 0) ToggleEquip(s);
        }

        // ---------------- surukle-birak ----------------
        protected override void OnDragOver(DragEventArgs e)
        {
            base.OnDragOver(e);
            var p = PointToClient(new Point(e.X, e.Y));
            int target = SlotAt(p);
            string why;
            bool ok = target != -1 && Check(e.Data, target, out why);
            e.Effect = ok ? (e.Data.GetDataPresent(DragFmt) ? DragDropEffects.Move : DragDropEffects.Copy) : DragDropEffects.None;
            if (target != _dropTarget || ok != _dropOk) { _dropTarget = target; _dropOk = ok; Invalidate(); }
        }

        protected override void OnDragLeave(EventArgs e) { base.OnDragLeave(e); _dropTarget = -1; Invalidate(); }

        protected override void OnDragDrop(DragEventArgs e)
        {
            base.OnDragDrop(e);
            var p = PointToClient(new Point(e.X, e.Y));
            int target = SlotAt(p);
            _dropTarget = -1;
            Invalidate();
            if (target == -1 || Char == null) return;
            string why;
            if (!Check(e.Data, target, out why)) { Say(why); return; }

            if (e.Data.GetDataPresent(DragFmt))
            {
                int from = (int)e.Data.GetData(DragFmt);
                if (target == Trash) { DeleteSlot(from, true); return; }
                Swap(from, target);
                Say(ItemName(Char.Slots[target]) + " -> " + ItemInfo.SlotName(target));
            }
            else
            {
                var it = e.Data.GetData(typeof(ItemRow)) as ItemRow;
                if (it == null || target == Trash) return;
                Put(target, it);
            }
        }

        bool Check(IDataObject data, int target, out string why)
        {
            why = "";
            if (Char == null) { why = "Once karakter sec."; return false; }
            if (data.GetDataPresent(DragFmt))
            {
                int from = (int)data.GetData(DragFmt);
                if (target == Trash) return true;
                if (from == target) return false;
                var a = Char.Slots[from]; var b = Char.Slots[target];
                if (!CanPlace(Lookup(a.ItemId), target, from, out why)) return false;
                if (!b.IsEmpty && !CanPlace(Lookup(b.ItemId), from, target, out why)) return false;
                return true;
            }
            var it = data.GetData(typeof(ItemRow)) as ItemRow;
            if (it == null || target == Trash) return false;
            if (!Char.Slots[target].IsEmpty) { why = "Bu yuva dolu. Bos bir yuvaya birak."; return false; }
            return CanPlace(it, target, -1, out why);
        }

        // Bir esya bir yuvaya konabilir mi? (sunucu kurallari + cift el kontrolu)
        public bool CanPlace(ItemRow it, int pos, int comingFrom, out string why)
        {
            why = "";
            if (pos >= Db.EquipSlots) return true; // canta: her sey olur
            if (it == null) { why = "Bilinmeyen esya giyilemez."; return false; }
            const int RHand = 6, LHand = 8;
            if (FreeHands && (pos == RHand || pos == LHand) && it.Slot <= 4) return true;
            if (!ItemInfo.SlotAccepts(it.Slot, pos))
            {
                why = ItemInfo.IsEquippable(it)
                    ? it.Name + " buraya giyilmez. Giyildigi yer: " + ItemInfo.WhereName(it.Slot)
                    : it.Name + " giyilebilen bir esya degil.";
                return false;
            }
            const int RH = 6, LH = 8;
            Func<int, ItemRow> at = p => (p == comingFrom || Char.Slots[p].IsEmpty) ? null : Lookup(Char.Slots[p].ItemId);
            if (pos == RH)
            {
                var left = at(LH);
                if (it.Slot == 3 && left != null) { why = "Cift el silah: once sol eli bosalt."; return false; }
                if (left != null && left.Slot == 4) { why = "Sol elde cift el silah (yay) var, once onu cikar."; return false; }
            }
            if (pos == LH)
            {
                var right = at(RH);
                if (it.Slot == 4 && right != null) { why = "Cift el silah: once sag eli bosalt."; return false; }
                if (right != null && right.Slot == 3) { why = "Sag elde cift el silah var, once onu cikar."; return false; }
            }
            return true;
        }

        void Swap(int a, int b)
        {
            var t = Char.Slots[a]; Char.Slots[a] = Char.Slots[b]; Char.Slots[b] = t;
            WarnLevel(b);
            Fire();
        }

        void Put(int target, ItemRow it)
        {
            var s = Char.Slots[target];
            s.ItemId = it.Num;
            s.Durability = it.Duration;
            s.Count = it.Countable != 0 ? (short)Math.Max(1, Math.Min(Db.ItemCountMax, NewItemCount())) : (short)1;
            s.Serial = 0;
            Say(it.Name + " eklendi -> " + ItemInfo.SlotName(target));
            WarnLevel(target);
            Fire();
        }

        public bool AddToBag(ItemRow it)
        {
            if (Char == null) return false;
            for (int i = Db.EquipSlots; i < Db.SlotTotal; i++)
                if (Char.Slots[i].IsEmpty) { Put(i, it); return true; }
            Say("Canta dolu, once bir yuvayi bosalt.");
            return false;
        }

        void WarnLevel(int pos)
        {
            if (pos >= Db.EquipSlots || Char == null) return;
            var it = Lookup(Char.Slots[pos].ItemId);
            if (it != null && it.ReqLevel > Char.Level)
                Say("Uyari: " + it.Name + " icin seviye " + it.ReqLevel + " gerekiyor, karakter " + Char.Level + ". Oyunda etkisi olmayabilir.");
        }

        public void ToggleEquip(int s)
        {
            if (Char == null || s < 0 || Char.Slots[s].IsEmpty) return;
            string why;
            if (s < Db.EquipSlots)
            {
                for (int i = Db.EquipSlots; i < Db.SlotTotal; i++)
                    if (Char.Slots[i].IsEmpty) { Swap(s, i); Say(ItemName(Char.Slots[i]) + " cantaya alindi."); return; }
                Say("Canta dolu.");
                return;
            }
            var it = Lookup(Char.Slots[s].ItemId);
            int target = ItemInfo.BestEquipSlot(it, Char.Slots);
            if (target < 0) { Say((it != null ? it.Name : "Bu esya") + " giyilemez."); return; }
            if (!CanPlace(it, target, s, out why)) { Say(why); return; }
            if (!Char.Slots[target].IsEmpty && !CanPlace(Lookup(Char.Slots[target].ItemId), s, target, out why)) { Say(why); return; }
            Swap(s, target);
            Say(ItemName(Char.Slots[target]) + " giyildi (" + ItemInfo.SlotName(target) + ").");
        }

        public void DeleteSlot(int s, bool ask)
        {
            if (Char == null || s < 0 || Char.Slots[s].IsEmpty) return;
            string name = ItemName(Char.Slots[s]);
            if (ask && MessageBox.Show(name + " silinsin mi?", "Esya sil", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            var x = Char.Slots[s]; x.ItemId = 0; x.Count = 0; x.Durability = 0; x.Serial = 0;
            Say(name + " silindi.");
            Fire();
        }

        string ItemName(InvSlot s)
        {
            var it = Lookup(s.ItemId);
            return it != null ? it.Name : "Esya " + s.ItemId;
        }

        void Say(string m) { if (Message != null) Message(m); }
        void Fire() { Invalidate(); if (Changed != null) Changed(); }
    }
}
