using System.Collections.Generic;
using System.Drawing;

namespace KOEditor
{
    public static class ItemInfo
    {
        // ITEM.Kind degerleri (veritabanindan cikarildi)
        static readonly Dictionary<int, string> Kinds = new Dictionary<int, string> {
            {0, "Para"}, {11, "Hancer"}, {21, "Kilic (tek el)"}, {22, "Kilic (cift el)"},
            {31, "Balta (tek el)"}, {32, "Balta (cift el)"}, {41, "Topuz (tek el)"}, {42, "Topuz (cift el)"},
            {51, "Mizrak (tek el)"}, {52, "Mizrak (cift el)"}, {60, "Kalkan"}, {70, "Yay"}, {71, "Arbalet"},
            {91, "Kupe"}, {92, "Kolye"}, {93, "Yuzuk"}, {94, "Kemer"}, {95, "Ozel / gorev esyasi"},
            {97, "Etkinlik / diger"}, {98, "Parsomen (upgrade)"}, {110, "Asa"}, {120, "Ok"},
            {130, "Firlatma mizragi"}, {210, "Zirh (savasci)"}, {220, "Zirh (rogue)"}, {230, "Zirh (buyucu)"},
            {240, "Zirh (rahip)"}, {255, "Tuketim / parsomen"} };

        // ITEM tablosundaki ozellik (bonus) sutunlari. Her bonuslu esya ayri bir esya numarasidir
        // (ornegin ayni kilicin +STR ve +ates hasarli halleri farkli Num).
        public class BonusDef
        {
            public string Column, Name, Short;
            public BonusDef(string c, string n, string s) { Column = c; Name = n; Short = s; }
        }

        public static readonly BonusDef[] Bonuses = {
            new BonusDef("StrB", "Guc (STR)", "STR"),
            new BonusDef("StaB", "Dayaniklilik (HP stat)", "STA"),
            new BonusDef("DexB", "Ceviklik (DEX)", "DEX"),
            new BonusDef("IntelB", "Zeka (INT)", "INT"),
            new BonusDef("ChaB", "Buyu gucu (MP stat)", "CHA"),
            new BonusDef("MaxHpB", "Maks. HP", "HP"),
            new BonusDef("MaxMpB", "Maks. MP", "MP"),
            new BonusDef("FireDamage", "Ates hasari", "Ates"),
            new BonusDef("IceDamage", "Buz hasari", "Buz"),
            new BonusDef("LightningDamage", "Yildirim hasari", "Yildirim"),
            new BonusDef("PoisonDamage", "Zehir hasari", "Zehir"),
            new BonusDef("HPDrain", "HP emme", "HP emme"),
            new BonusDef("MPDamage", "MP hasari", "MP hasar"),
            new BonusDef("MPDrain", "MP emme", "MP emme"),
            new BonusDef("MirrorDamage", "Hasar yansitma", "Yansitma"),
            new BonusDef("FireR", "Ates direnci", "Ates dir."),
            new BonusDef("ColdR", "Buz direnci", "Buz dir."),
            new BonusDef("LightningR", "Yildirim direnci", "Yild. dir."),
            new BonusDef("MagicR", "Buyu direnci", "Buyu dir."),
            new BonusDef("PoisonR", "Zehir direnci", "Zehir dir."),
            new BonusDef("CurseR", "Lanet direnci", "Lanet dir."),
        };

        public static string BonusSummary(ItemRow it)
        {
            if (it == null || it.Bonus == null) return "";
            var parts = new List<string>();
            for (int i = 0; i < Bonuses.Length && i < it.Bonus.Length; i++)
                if (it.Bonus[i] != 0) parts.Add(Bonuses[i].Short + (it.Bonus[i] > 0 ? "+" : "") + it.Bonus[i]);
            return string.Join("  ", parts.ToArray());
        }

        public static string KindName(int kind)
        {
            string s; return Kinds.TryGetValue(kind, out s) ? s : "Tur " + kind;
        }

        public enum Group { Weapon, Armor, Accessory, Scroll, Other }

        public static Group GroupOf(int kind)
        {
            if (kind >= 11 && kind <= 71 || kind == 110 || kind == 120 || kind == 130) return Group.Weapon;
            if (kind >= 210 && kind <= 240) return Group.Armor;
            if (kind >= 91 && kind <= 94) return Group.Accessory;
            if (kind == 98 || kind == 255) return Group.Scroll;
            return Group.Other;
        }

        public static string GroupName(Group g)
        {
            switch (g)
            {
                case Group.Weapon: return "Silah";
                case Group.Armor: return "Zirh";
                case Group.Accessory: return "Taki";
                case Group.Scroll: return "Parsomen / tuketim";
                default: return "Diger";
            }
        }

        public static Color GroupColor(Group g)
        {
            switch (g)
            {
                case Group.Weapon: return Color.FromArgb(170, 60, 50);
                case Group.Armor: return Color.FromArgb(60, 100, 160);
                case Group.Accessory: return Color.FromArgb(160, 120, 30);
                case Group.Scroll: return Color.FromArgb(70, 130, 70);
                default: return Color.FromArgb(110, 110, 110);
            }
        }

        // Arama filtresi: ad -> Kind listesi
        public static readonly KeyValuePair<string, int[]>[] Filters = {
            new KeyValuePair<string, int[]>("Tum esyalar", null),
            new KeyValuePair<string, int[]>("Silahlar", new[] {11, 21, 22, 31, 32, 41, 42, 51, 52, 70, 71, 110}),
            new KeyValuePair<string, int[]>("Kalkanlar", new[] {60}),
            new KeyValuePair<string, int[]>("Zirhlar (hepsi)", new[] {210, 220, 230, 240}),
            new KeyValuePair<string, int[]>("Zirh - savasci", new[] {210}),
            new KeyValuePair<string, int[]>("Zirh - rogue", new[] {220}),
            new KeyValuePair<string, int[]>("Zirh - buyucu", new[] {230}),
            new KeyValuePair<string, int[]>("Zirh - rahip", new[] {240}),
            new KeyValuePair<string, int[]>("Takilar (kupe, kolye, yuzuk, kemer)", new[] {91, 92, 93, 94}),
            new KeyValuePair<string, int[]>("Parsomenler / tuketim", new[] {98, 255}),
            new KeyValuePair<string, int[]>("Ok ve mizrak", new[] {120, 130}),
            new KeyValuePair<string, int[]>("Diger", new[] {0, 95, 97}),
        };

        public static readonly string[] EquipNames = {
            "Sag kupe", "Kask", "Sol kupe", "Kolye", "Gogus zirhi", "Pelerin", "Sag el",
            "Kemer", "Sol el", "Sag yuzuk", "Pantolon", "Sol yuzuk", "Eldiven", "Ayakkabi" };

        public static string SlotName(int i)
        {
            return i < Db.EquipSlots ? EquipNames[i] : "Canta " + (i - Db.EquipSlots + 1);
        }

        const int RIGHTEAR = 0, HEAD = 1, LEFTEAR = 2, NECK = 3, BREAST = 4, SHOULDER = 5, RIGHTHAND = 6,
            WAIST = 7, LEFTHAND = 8, RIGHTRING = 9, LEG = 10, LEFTRING = 11, GLOVE = 12, FOOT = 13;

        // Sunucunun CUser::IsValidSlotPos kurali (ITEM.Slot -> kusanma yuvasi)
        public static bool SlotAccepts(int itemSlot, int pos)
        {
            switch (itemSlot)
            {
                case 0: return pos == RIGHTHAND || pos == LEFTHAND;
                case 1: case 3: return pos == RIGHTHAND;
                case 2: case 4: return pos == LEFTHAND;
                case 5: return pos == BREAST;
                case 6: return pos == LEG;
                case 7: return pos == HEAD;
                case 8: return pos == GLOVE;
                case 9: return pos == FOOT;
                case 10: return pos == RIGHTEAR || pos == LEFTEAR;
                case 11: return pos == NECK;
                case 12: return pos == RIGHTRING || pos == LEFTRING;
                case 13: return pos == SHOULDER;
                case 14: return pos == WAIST;
                default: return false; // canta esyasi, giyilemez
            }
        }

        public static bool IsEquippable(ItemRow it) { return it != null && it.Slot <= 14; }

        public static bool IsTwoHand(ItemRow it) { return it != null && (it.Slot == 3 || it.Slot == 4); }

        // Ilk uygun bos kusanma yuvasi (cift tiklamada giydirmek icin). Yoksa ilk uygun dolu yuva. Yoksa -1.
        public static int BestEquipSlot(ItemRow it, InvSlot[] slots)
        {
            if (!IsEquippable(it)) return -1;
            int firstAny = -1;
            for (int p = 0; p < Db.EquipSlots; p++)
            {
                if (!SlotAccepts(it.Slot, p)) continue;
                if (slots[p].IsEmpty) return p;
                if (firstAny < 0) firstAny = p;
            }
            return firstAny;
        }

        public static string Describe(ItemRow it, InvSlot s)
        {
            if (it == null) return s == null || s.IsEmpty ? "" : "Bilinmeyen esya (" + s.ItemId + ")";
            var g = GroupOf(it.Kind);
            string t = it.Name + "\r\nNo: " + it.Num + "\r\nTur: " + KindName(it.Kind) + "  (" + GroupName(g) + ")";
            if (IsEquippable(it)) t += "\r\nGiyildigi yer: " + WhereName(it.Slot);
            else t += "\r\nGiyilmez (canta esyasi)";
            if (it.Damage > 0) t += "\r\nSaldiri: " + it.Damage;
            if (it.Ac > 0) t += "\r\nSavunma: " + it.Ac;
            if (it.Delay > 0 && GroupOf(it.Kind) == Group.Weapon) t += "\r\nSaldiri araligi: " + (it.Delay / 100.0).ToString("0.00") + " sn";
            if (it.ReqLevel > 0) t += "\r\nGereken seviye: " + it.ReqLevel;
            if (it.Bonus != null)
                for (int i = 0; i < Bonuses.Length && i < it.Bonus.Length; i++)
                    if (it.Bonus[i] != 0) t += "\r\n" + Bonuses[i].Name + ": " + (it.Bonus[i] > 0 ? "+" : "") + it.Bonus[i];
            if (s != null && !s.IsEmpty)
            {
                if (it.Countable != 0) t += "\r\nAdet: " + s.Count;
                else t += "\r\nDayaniklilik: " + s.Durability + " / " + it.Duration;
            }
            return t;
        }

        public static string WhereName(int itemSlot)
        {
            switch (itemSlot)
            {
                case 0: return "Sag veya sol el";
                case 1: return "Sag el";
                case 2: return "Sol el";
                case 3: return "Sag el (cift el, sol el bos olmali)";
                case 4: return "Sol el (cift el, sag el bos olmali)";
                case 5: return "Gogus";
                case 6: return "Pantolon";
                case 7: return "Kask";
                case 8: return "Eldiven";
                case 9: return "Ayakkabi";
                case 10: return "Kupe";
                case 11: return "Kolye";
                case 12: return "Yuzuk";
                case 13: return "Pelerin";
                case 14: return "Kemer";
                default: return "-";
            }
        }
    }
}
