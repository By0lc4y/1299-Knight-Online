namespace KOEditor
{
    // Bu sunucu (OpenKO) ve istemcide GERCEKTEN calisan GM komutlari.
    // Kaynak: src/Server/Ebenezer/OperationMessage.cpp, User.cpp (OperatorCommand) ve
    //         src/Client/WarFare/GameProcMain.cpp (ParseChattingCommand).
    public static class GmCommands
    {
        public class Cmd
        {
            public string Group, Command, What, Example;
            public Cmd(string g, string c, string w, string e) { Group = g; Command = c; What = w; Example = e; }
        }

        public static readonly Cmd[] All = {
            // --- Oyunda sohbete + ile yazilanlar (sunucu isler) ---
            new Cmd("Oyun ici sohbet (+)", "+give_item <esya no> [adet]", "Kendi cantana esya verir (yeni sunucu paketindeki Ebenezer.exe gerekir). Esya numarasini editorun Envanter sekmesinde ararken gorebilirsin.", "\"+give_item 379021000 10\""),
            new Cmd("Oyun ici sohbet (+)", "+zonechange <bolge> [x] [z]", "Baska bir bolgeye isinlanirsin. x ve z yazmazsan ayni koordinata gidersin. Bolge no: 21 Moradon, 1 Luferson, 2 El Morad, 11 Karus Eslant, 12 El Morad Eslant, 30 Delos.", "\"+zonechange 21 300 350\""),
            new Cmd("Oyun ici sohbet (+)", "+konum", "Bulundugun bolgeyi ve X / Z koordinatini yazar. Editorun Spawnlar sekmesinde mobu buraya koymak icin bu sayilari kullan.", "\"+konum\""),
            new Cmd("Oyun ici sohbet (+)", "+ayar_yenile", "Editorde kaydettigin saldiri hizini sunucuyu kapatmadan hemen uygular (gameserver.ini [MYKO] yeniden okunur, oyundaki herkese gider). Ebenezer penceresine de yazilabilir.", "\"+ayar_yenile\""),
            new Cmd("Oyun ici sohbet (+)", "+open", "Savas bolgesini (ulus savasi) acar.", "\"+open\""),
            new Cmd("Oyun ici sohbet (+)", "+snowopen", "Kar savasi bolgesini acar.", "\"+snowopen\""),
            new Cmd("Oyun ici sohbet (+)", "+close", "Acik savasi kapatir.", "\"+close\""),
            new Cmd("Oyun ici sohbet (+)", "+captain", "Klan siralamasini yeniden yukler (komutanlari yeniler).", "\"+captain\""),
            new Cmd("Oyun ici sohbet (+)", "+discount", "Savasi kazanan ulus icin NPC fiyatlarinda indirim acar.", "\"+discount\""),
            new Cmd("Oyun ici sohbet (+)", "+alldiscount", "Herkes icin NPC indirimi acar.", "\"+alldiscount\""),
            new Cmd("Oyun ici sohbet (+)", "+undiscount", "Indirimi kapatir.", "\"+undiscount\""),
            new Cmd("Oyun ici sohbet (+)", "+santa", "Noel Baba etkinligini baslatir.", "\"+santa\""),
            new Cmd("Oyun ici sohbet (+)", "+angel", "Melek etkinligini baslatir.", "\"+angel\""),
            new Cmd("Oyun ici sohbet (+)", "+offsanta", "Noel Baba / melek etkinligini kapatir.", "\"+offsanta\""),
            new Cmd("Oyun ici sohbet (+)", "+down", "DIKKAT: Sunucuyu kapatir, herkesi oyundan atar.", "\"+down\""),

            // --- Oyunda sohbete / ile yazilanlar (oyun istemcisi isler, GM yetkisi gerekir) ---
            new Cmd("Oyun ici komut (/)", "/goto <x> <z>", "Ayni haritada verdigin koordinata isinlanirsin.", "\"/goto 300 350\""),
            new Cmd("Oyun ici komut (/)", "/notice <yazi>", "Tum oyunculara duyuru yapar.", "\"/notice Sunucuya hos geldiniz!\""),
            new Cmd("Oyun ici komut (/)", "/arrest <karakter>", "Oyuncunun yanina isinlanirsin.", "\"/arrest OyuncuAdi\""),
            new Cmd("Oyun ici komut (/)", "/forbidconnect <karakter>", "Oyuncuyu yasaklar ve oyundan atar (yetkisi 255 olur). Editorde Yetki = Normal yaparak geri acabilirsin.", "\"/forbidconnect OyuncuAdi\""),
            new Cmd("Oyun ici komut (/)", "/forbidchat <karakter>", "Oyuncunun konusmasini yasaklar.", "\"/forbidchat OyuncuAdi\""),
            new Cmd("Oyun ici komut (/)", "/permitchat <karakter>", "Konusma yasagini kaldirir.", "\"/permitchat OyuncuAdi\""),
            new Cmd("Oyun ici komut (/)", "/count", "Oyundaki oyuncu sayisini gosterir.", "\"/count\""),
            new Cmd("Oyun ici komut (/)", "/time <saat> <dakika>", "Oyun saatini degistirir.", "\"/time 12 0\""),
            new Cmd("Oyun ici komut (/)", "/clean <yuzde>", "Havayi acik yapar.", "\"/clean 100\""),
            new Cmd("Oyun ici komut (/)", "/raining <yuzde>", "Yagmur yagdirir (yuzde = yogunluk).", "\"/raining 50\""),
            new Cmd("Oyun ici komut (/)", "/snowing <yuzde>", "Kar yagdirir.", "\"/snowing 50\""),
            new Cmd("Oyun ici komut (/)", "/invisible", "Gorunmez olursun.", "\"/invisible\""),
            new Cmd("Oyun ici komut (/)", "/visible", "Tekrar gorunur olursun.", "\"/visible\""),

            // --- Ebenezer penceresine yazilanlar ---
            new Cmd("Ebenezer penceresi", "/kill <karakter>", "Oyuncuyu oyundan atar (Ebenezer sunucu penceresine yazilir).", "\"/kill OyuncuAdi\""),
            new Cmd("Ebenezer penceresi", "/permanent", "Kalici duyuru modunu acar.", "\"/permanent\""),
            new Cmd("Ebenezer penceresi", "/offpermanent", "Kalici duyuruyu kapatir.", "\"/offpermanent\""),
            new Cmd("Ebenezer penceresi", "+open, +close, +down ...", "Yukaridaki + komutlarinin cogu Ebenezer penceresine de yazilabilir (give_item ve zonechange haric).", "\"+open\""),
        };

        public const string Notes =
            "GM olmak icin: Ozellikler sekmesinde Yetki = GM yap ve KAYDET (karakter oyundan cikmis olmali).\r\n" +
            "+ ile baslayan komutlar normal sohbet kutusuna yazilir. / ile baslayanlar da sohbet kutusuna yazilir.\r\n" +
            "Komut adlari buyuk/kucuk harf fark etmez. Bir satira cift tiklarsan ornek panoya kopyalanir.\r\n" +
            "Yeni sunucuda her komuttan sonra sohbette sari bir sonuc mesaji cikar (calistirildi / bilinmeyen komut / GM yetkisi gerekir).\r\n" +
            "Not: GM karakterler hiz hilesi kontrolunden muaftir; normal oyuncular hiz hilesinde otomatik yasaklanir.";
    }
}
