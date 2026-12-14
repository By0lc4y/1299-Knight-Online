# 1299 NTT test paketi

Bu dalda ana tablolar önce yüklenir. Data/NTT altındaki kayıtlar yalnızca eksik temel ID'ler için kullanılır. KOEditor'de NTT Eşyaları sekmesi hangi kaydın öncelikli olduğunu gösterir. İkon ve model araması önce NTT/UI ve NTT/Item, sonra klasik dizinleri kullanır. Klasik tablolara yazılmaz.

## Test kurulumu

1. 1299 istemcisinin test kopyasını hazırlayın. Yeni derlemedeki KnightOnLine.exe ve bağımlılıklarını bu kopyada kullanın. Paketin Data/NTT ve NTT dizinlerini istemci köküne aynı yapıyla ekleyin. İki ayrı NTT dizini gerekir.
2. Yeni KOEditor'de oyun klasörünü bu kopyaya ayarlayın ve editörü yeniden açın. NTT Eşyaları sekmesinde isim veya temel ID arayın. NTT İkonları için NTT/UI dizinini seçin. Liste istemci kataloğudur. Sunucunun kabul ettiği numaralar ITEM tablosundan gelir.
3. SQL Server'da KN_online test kopyasını seçin. Test_ITEM.sql betiğini önce @Apply=0 ile çalıştırın. Önizleme değişiklik bırakmaz. Mevcut bir ITEM numarası varsa tüm binlik grup atlanır. Yalnızca istemcide de NTT olarak görünen grupları deneyin. @Apply=1 tüm uygun adayları ekler. Önce test veritabanının yedeğini alın. Betiği ayrı oturumda çalıştırın. Sunucu süreçlerini yeniden başlatın.
4. SQL sonucundaki tam ID ile GM hesabında +item ID 1 kullanın. Envanter, giyme, çıkarma, yeniden giriş ve başka oyuncudan görünümü kontrol edin. Test sonrası veritabanı yedeğini geri yükleyin. Test istemcisini kaldırın.

## Dönüşüm

Python 3.10+ ile depo kökünden çalıştırın. Cikti, çözümlenmiş US BIN dosyalarının klasörüdür. Girdi, KO_PNG.rar ve KO_ITEM_FULL.zip içerir. Çıktı için boş dizin kullanın. Görseller için Linux, libarchive ve Pillow gerekir.

    python tools/NTT1299/convert.py Cikti Pack
    python tools/NTT1299/assets.py Girdi Pack
    python tools/NTT1299/server.py Pack
    python tools/NTT1299/check.py Pack

İngilizce Org 1–37 ve Ext 1–21, 23–54 alanları kullanılır. Sütun eşleşmesi tür ve konuma dayalıdır. NTT'ye özel alanlar ve gömülü FX taşınmaz. Ext anahtarının binler basamağı ve temel ID'nin milyarlar basamağı aynı sayfa olarak yorumlanır. Hedef indeks 24 + 45 × sayfa + kaynak indeksidir. Aynı ID'deki 1299 kayıtları önceliklidir. Review.csv uyumsuz temel ID'leri, SkippedModels.txt eksik model bağlantılarını gösterir.

SQL test eşlemesi yalnızca açık BaseID veya genel sıfır varyantını kullanır. Sunucuya ait orijinal ekonomi, efekt, drop ve upgrade verileri istemci tablolarından çıkarılamaz. Satış fiyatı, satıcı grubu ve drop oranı sıfırdır. Etkili veya aralık dışı satırlar SkippedSQL.csv dosyasındadır. Model ve ikon kapsamı kaynak arşivlerle sınırlıdır. Bu dosyalar canlı sunucuya otomatik uygulanmaz.
