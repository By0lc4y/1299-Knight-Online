using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

namespace KOEditor
{
    // Oyundaki esya bilgi kutusunun benzeri: renkli ad, tur, sinif, agirlik, dayaniklilik,
    // saldiri / savunma, yesil bonuslar, gereksinimler. Karakter verilirse karsilanmayan sart kirmizi yazilir.
    public static class ItemTip
    {
        public struct Line
        {
            public string Text; public Color Color; public bool Bold;
            public Line(string t, Color c, bool b = false) { Text = t; Color = c; Bold = b; }
        }

        public static readonly Color White = Color.FromArgb(235, 235, 235);
        public static readonly Color Green = Color.FromArgb(90, 230, 90);
        public static readonly Color Red = Color.FromArgb(255, 80, 60);
        public static readonly Color Orange = Color.FromArgb(255, 140, 60);
        public static readonly Color Gray = Color.FromArgb(150, 150, 150);

        // ITEM.ItemType -> oyundaki ad rengi (0 normal, 1 magic, 2 rare, 3 craft, 4 unique, 5 upgrade)
        public static Color NameColor(int itemType)
        {
            switch (itemType)
            {
                case 1: return Color.FromArgb(110, 150, 255);
                case 2: return Color.FromArgb(255, 235, 70);
                case 3: return Color.FromArgb(90, 230, 90);
                case 4: return Color.FromArgb(230, 170, 40);
                case 5: return Color.FromArgb(240, 230, 200);
                case 6: return Color.FromArgb(220, 120, 255);
                default: return White;
            }
        }

        public static string TypeName(int itemType)
        {
            switch (itemType)
            {
                case 1: return "Magic"; case 2: return "Rare"; case 3: return "Craft";
                case 4: return "Unique"; case 5: return "Upgrade"; case 6: return "Ozel";
                default: return "Normal";
            }
        }

        // ITEM.Class (JOB_GROUP) -> kimler giyebilir
        public static string JobGroupName(int g)
        {
            switch (g)
            {
                case 1: return "Savasci"; case 2: return "Rogue"; case 3: return "Buyucu"; case 4: return "Rahip";
                case 5: return "Saldiri savascisi (Berserker / Blade)";
                case 6: return "Savunma savascisi (Guardian / Protector) - master";
                case 7: return "Okcu (Hunter / Ranger)";
                case 8: return "Suikastci (Penetrator / Assassin) - master";
                case 9: return "Saldiri buyucusu (Sorcerer / Mage)";
                case 10: return "Cagiri buyucusu (Necromancer / Enchanter) - master";
                case 11: return "Sifaci rahip (Shaman / Cleric)";
                case 12: return "Lanet rahibi (Dark Priest / Druid) - master";
                default: return g > 100 ? "Sinif " + g : "";
            }
        }

        // Sunucunun CUser::JobGroupCheck kuralinin aynisi
        public static bool JobOk(int g, short cls)
        {
            if (g == 0) return true;
            if (g > 100) return g == cls;
            int c = cls % 100;
            switch (g)
            {
                case 1: return c == 1 || c == 5 || c == 6;
                case 2: return c == 2 || c == 7 || c == 8;
                case 3: return c == 3 || c == 9 || c == 10;
                case 4: return c == 4 || c == 11 || c == 12;
                default: return c == g;
            }
        }

        public static List<Line> Build(ItemRow it, InvSlot s, CharInfo ch)
        {
            var l = new List<Line>();
            if (it == null)
            {
                if (s != null && !s.IsEmpty) l.Add(new Line("Bilinmeyen esya (" + s.ItemId + ")", Red, true));
                return l;
            }
            l.Add(new Line(it.Name, NameColor(it.ItemType), true));
            l.Add(new Line(ItemInfo.KindName(it.Kind) + (it.ItemType != 0 ? "   [" + TypeName(it.ItemType) + "]" : ""), White));
            if (it.ClassReq != 0)
                l.Add(new Line(JobGroupName(it.ClassReq), ch == null || JobOk(it.ClassReq, ch.Class) ? Orange : Red));
            if (ItemInfo.IsEquippable(it)) l.Add(new Line("Giyildigi yer : " + ItemInfo.WhereName(it.Slot), Gray));
            if (it.Weight > 0) l.Add(new Line("Agirlik : " + (it.Weight / 10.0).ToString("0.00"), White));
            if (it.Countable != 0)
            {
                if (s != null && !s.IsEmpty) l.Add(new Line("Adet : " + s.Count, White));
            }
            else if (it.Duration > 0)
            {
                l.Add(new Line("Maks. dayaniklilik : " + it.Duration, White));
                if (s != null && !s.IsEmpty) l.Add(new Line("Mevcut dayaniklilik : " + s.Durability, s.Durability <= 0 ? Red : White));
            }
            if (it.Damage > 0) l.Add(new Line("Saldiri gucu : " + it.Damage, White));
            if (it.Delay > 0 && ItemInfo.GroupOf(it.Kind) == ItemInfo.Group.Weapon)
                l.Add(new Line("Saldiri araligi : " + (it.Delay / 100.0).ToString("0.00") + " sn", White));
            if (it.Range > 0 && ItemInfo.GroupOf(it.Kind) == ItemInfo.Group.Weapon) l.Add(new Line("Menzil : " + it.Range, White));
            if (it.Ac > 0) l.Add(new Line("Savunma : " + it.Ac, White));
            if (it.Bonus != null)
                for (int i = 0; i < ItemInfo.Bonuses.Length && i < it.Bonus.Length; i++)
                    if (it.Bonus[i] != 0)
                        l.Add(new Line(ItemInfo.Bonuses[i].Name + " : " + (it.Bonus[i] > 0 ? "+" : "") + it.Bonus[i], it.Bonus[i] > 0 ? Green : Red));
            Req(l, "Gereken seviye", it.ReqLevel, ch == null ? -1 : ch.Level);
            Req(l, "Gereken guc (STR)", it.ReqStr, ch == null ? -1 : ch.Str);
            Req(l, "Gereken dayaniklilik (STA)", it.ReqSta, ch == null ? -1 : ch.Sta);
            Req(l, "Gereken ceviklik (DEX)", it.ReqDex, ch == null ? -1 : ch.Dex);
            Req(l, "Gereken zeka (INT)", it.ReqIntel, ch == null ? -1 : ch.Intel);
            Req(l, "Gereken buyu gucu (CHA)", it.ReqCha, ch == null ? -1 : ch.Cha);
            if (it.SellPrice > 0) l.Add(new Line("Satis fiyati : " + it.SellPrice.ToString("N0") + " Noah", Gray));
            l.Add(new Line("Esya no : " + it.Num, Gray));
            return l;
        }

        static void Req(List<Line> l, string name, int need, int have)
        {
            if (need <= 0) return;
            l.Add(new Line(name + " : " + need, have >= 0 && have < need ? Red : White));
        }
    }

    // Bilgi kutusunu cizen kontrol (detay panelinde ve fare ile uzerine gelince acilan kutuda kullanilir)
    public class ItemTipView : Control
    {
        List<ItemTip.Line> _lines = new List<ItemTip.Line>();
        Bitmap _icon;
        public bool AutoFit = true;
        public string EmptyText = "";
        static readonly Font F = new Font("Tahoma", 8.5f);
        static readonly Font FB = new Font("Tahoma", 9f, FontStyle.Bold);
        const int Pad = 8, LineH = 16, IconBox = 52;

        public ItemTipView()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            BackColor = Color.FromArgb(12, 12, 16);
        }

        public bool HasItem { get { return _lines.Count > 0; } }

        public void SetItem(ItemRow it, InvSlot s, CharInfo ch, Bitmap icon)
        {
            _lines = ItemTip.Build(it, s, ch);
            _icon = icon;
            if (AutoFit) Size = Measure();
            Invalidate();
        }

        public void SetText(string text)
        {
            _lines = new List<ItemTip.Line>();
            foreach (var t in (text ?? "").Replace("\r", "").Split('\n')) _lines.Add(new ItemTip.Line(t, ItemTip.White));
            _icon = null;
            if (AutoFit) Size = Measure();
            Invalidate();
        }

        int TextLeft { get { return _icon != null ? Pad + IconBox + 6 : Pad; } }

        public Size Measure()
        {
            int w = 120;
            for (int i = 0; i < _lines.Count; i++)
                w = Math.Max(w, TextRenderer.MeasureText(_lines[i].Text, _lines[i].Bold ? FB : F).Width);
            int h = Math.Max(_lines.Count * LineH, _icon != null ? IconBox : 0);
            return new Size(TextLeft + w + Pad, h + Pad * 2);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(BackColor);
            using (var p = new Pen(Color.FromArgb(150, 120, 60))) g.DrawRectangle(p, 0, 0, Width - 1, Height - 1);
            using (var p = new Pen(Color.FromArgb(60, 50, 30))) g.DrawRectangle(p, 2, 2, Width - 5, Height - 5);
            if (_lines.Count == 0)
            {
                TextRenderer.DrawText(g, EmptyText, F, new Rectangle(Pad, Pad, Width - Pad * 2, Height - Pad * 2), ItemTip.Gray,
                    TextFormatFlags.WordBreak);
                return;
            }
            if (_icon != null)
            {
                var rc = new Rectangle(Pad, Pad, IconBox - 4, IconBox - 4);
                float uv = 45f / 64f;
                g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
                g.DrawImage(_icon, rc, new RectangleF(0, 0, _icon.Width * uv, _icon.Height * uv), GraphicsUnit.Pixel);
                using (var p = new Pen(Color.FromArgb(150, 120, 60))) g.DrawRectangle(p, rc);
            }
            int y = Pad;
            int tw = Width - TextLeft - Pad;
            for (int i = 0; i < _lines.Count; i++)
            {
                var ln = _lines[i];
                var flags = TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis | (i == 0 && _icon == null ? TextFormatFlags.HorizontalCenter : 0);
                TextRenderer.DrawText(g, ln.Text, ln.Bold ? FB : F, new Rectangle(TextLeft, y, tw, LineH), ln.Color, flags);
                y += LineH;
            }
        }
    }

    // Fare ile uzerine gelince acilan, odak almayan kutu
    public class ItemTipPopup : Form
    {
        public readonly ItemTipView View = new ItemTipView();

        public ItemTipPopup()
        {
            FormBorderStyle = FormBorderStyle.None;
            ShowInTaskbar = false;
            StartPosition = FormStartPosition.Manual;
            TopMost = true;
            BackColor = View.BackColor;
            View.Location = Point.Empty;
            Controls.Add(View);
        }

        protected override bool ShowWithoutActivation { get { return true; } }

        protected override CreateParams CreateParams
        {
            get { var cp = base.CreateParams; cp.ExStyle |= 0x08000000 | 0x00000080; return cp; } // NOACTIVATE | TOOLWINDOW
        }

        public void ShowAt(Control owner, Point screenPt)
        {
            ClientSize = View.Size;
            var wa = Screen.FromPoint(screenPt).WorkingArea;
            int x = screenPt.X + 18, y = screenPt.Y + 18;
            if (x + Width > wa.Right) x = screenPt.X - Width - 8;
            if (y + Height > wa.Bottom) y = Math.Max(wa.Top, wa.Bottom - Height);
            Location = new Point(x, y);
            if (!Visible) Show(owner.FindForm());
            View.Invalidate();
        }
    }
}
