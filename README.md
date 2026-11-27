# 1299 Knight Online — İstemci (Godot 4)

Knight Online 1299 PVP sunucusu için Godot 4 ile yazılan istemci.
**Öncelik PC sürümü.** PC tarafı oturunca mobile (Android/iOS) geçilecek.

## PC'de çalıştırma

1. Godot 4.3 (standard sürüm) ile `project.godot` dosyasını aç.
2. **F5** ile çalıştır. Giriş ekranı açılır.
3. "Yerel test sunucusu" işaretliyken **test / 1234** ile giriş yap
   (ya da yeni bir hesap adı + şifre yaz; yerelde ilk girişte otomatik oluşturulur).
4. Sunucu listesinden **Yerel|1**'i seç (çift tık / Enter / Bağlan) → test dünyası açılır.

| Tuş | İşlev |
|---|---|
| WASD / ok tuşları | Hareket (kameranın baktığı yöne göre) |
| Sağ tık + sürükle, Q / E | Kamerayı döndür |
| Fare tekerleği | Yakınlaş / uzaklaş |
| R | Koş / yürü |
| F11 | Tam ekran |
| Esc | Giriş ekranına dön |

## Yerel test sunucusu ve veritabanı

Gerçek sunucu olmadan denemek için `server/` altında küçük bir sunucu var.
Giriş ekranındaki kutu işaretliyse oyunun içinde otomatik başlar (portlar 15100 / 15001).
İstersen ayrı da çalıştırabilirsin:

```
godot --headless -s res://server/run_local_server.gd
```

Veritabanı, her tablosu ayrı bir JSON dosyası olan bir klasör (`user://db`):
Windows'ta `%APPDATA%\Godot\app_userdata\1299 Knight Online\db\`.
Klasörü silersen ilk açılışta `test / 1234` hesabı ve örnek içerikle yeniden oluşur.

## Veritabanı ve editör

| Tablo | İçerik |
|---|---|
| `accounts` | Hesaplar (şifre tuzlu SHA-256), ulus, yetki, premium, ban |
| `characters` | Karakterler: hesap, ad (benzersiz), sınıf, seviye, statlar, konum |
| `items` | Itemler: tür, slot, seviye/sınıf şartı, hasar, savunma, fiyat, ikon/model yolu |
| `skills` | Skiller: sınıf, mana, cooldown, menzil, hedef, hasar, efekt |
| `npcs` | NPC / canavarlar: tür, seviye, can, ödüller, bölge ve konum |
| `zones` | Bölgeler: harita sahnesi, doğma noktası, PVP, seviye şartı |
| `servers` | Sunucu listesinde görünen sunucular |

- **Şema:** `server/db/db_schema.gd`. Yeni bir alan eklemek için ilgili tabloya bir satır eklemen
  yeterli; editör formu ve doğrulama kendiliğinden güncellenir.
- **Editör:** Giriş ekranında **Veritabanı Editörü**. Tablolar sekmelerde; arama, yeni, kopyala,
  sil, kaydet (Ctrl+S). Bir kayda bağlı başka kayıt varsa silmeye izin vermez.
- **İçe / dışa aktarma:** CSV (Excel'de açılır, `;` ayraçlı, UTF-8) ve JSON. Aynı numaralı kayıtlar
  güncellenir, yeniler eklenir. Toplu veri girişi için tabloyu CSV'ye aktarıp Excel'de doldurup geri
  alabilirsin.
- **Takımla paylaşma:** Projeyi Godot editöründen çalıştırırken **Projeye kaydet (data/seed)**
  içerik tablolarını repodaki `data/seed/` klasörüne yazar. Commit edince herkes aynı içeriği alır;
  yeni kurulumlar bu içerikle başlar.
- **Asset'ler:** `icon`, `model`, `map` alanları `res://` altındaki dosyalara yol tutar.
  Kendi asset'lerinizi `assets/` altına koyup editördeki `...` düğmesiyle seçebilirsiniz.
- `data/seed/` içindeki örnek itemler, skiller ve NPC'ler bu proje için uydurulmuş yer tutuculardır.

Şu an desteklenen: login, sunucu listesi, oyun sunucusuna şifreli giriş.
Karakter seçimi / oluşturma sonraki adım.

## Launcher ve otomatik güncelleme (patch)

KO'daki gibi çalışır: oyuncu bir kere **Launcher.exe** indirir, gerisini launcher halleder.

```
Launcher.exe + Launcher.pck + launcher.cfg   <- bir kere indirilir
Knight1299.exe + Knight1299.pck + version.json <- launcher indirir / günceller
```

1. Launcher, `launcher.cfg` içindeki adresten `manifest.json` dosyasını alır.
2. Oyun klasöründeki her dosyanın SHA-256 özetini manifest'le karşılaştırır.
3. Sadece değişen ya da bozuk dosyaları indirir, doğrular ve yerine koyar.
4. **BAŞLAT** ile oyunu açar. Patch sunucusuna ulaşılamazsa mevcut sürümle başlatmaya izin verir.

**Derleme otomatik:** Her push'ta GitHub Actions (`.github/workflows/build.yml`)
testleri çalıştırır, oyunu ve launcher'ı Windows için derler, `manifest.json`'u üretir.
Çıktılar repodaki **Actions** sekmesinde, ilgili çalışmanın altında
`patch-N` ve `launcher-N` olarak indirilebilir (N = sürüm numarası).

Patch adresi repo ayarlarında **Settings → Secrets and variables → Actions → Variables**
altına `PATCH_URL` olarak girilir; launcher derlenirken `launcher.cfg`'ye yazılır.

Elle manifest üretmek için:

```
python3 tools/make_manifest.py KLASÖR --version 12
```

## Testler

```
godot --headless -s res://tests/test_db.gd        # veritabanı, CSV, editör
godot --headless -s res://tests/test_net.gd       # paket, şifreleme, yerel sunucu akışı
godot --headless -s res://tests/test_login_ui.gd  # giriş ekranından dünyaya kadar
```

## Klasör yapısı

```
scenes/          login.tscn (ana sahne), world.tscn (test dünyası)
scripts/world/   Oyuncu, kamera, dünya
scripts/ui/      Giriş ekranı, dokunmatik joystick (sadece dokunmatik cihazda)
scripts/net/     Bağlantı, paket okuma/yazma, JvCryption, opcode'lar, oturum akışı (autoload "Net")
server/          Yerel test sunucusu; server/db/ veritabanı ve şema
scripts/tools/   Veritabanı editörü
data/seed/       Başlangıç içeriği (item, skill, npc, bölge, sunucu)
tests/           Headless testler
launcher/        Launcher (ayrı Godot projesi)
tools/           Derleme araçları (manifest üretici)
.github/         Otomatik derleme (GitHub Actions)
formats/         KO dosya formatı okuyucuları (tbl, gtd, n3chr ...)
```

## Gerçek sunucuyla doğrulanması gerekenler

Protokol açık kaynak 1298/1299 sunucu kaynağına göre yazıldı ama gerçek sunucunun
kaynağıyla karşılaştırılmadı. Bağlantıda sorun olursa (debug build'de paketler hex
olarak konsola yazılır) şunlara bak:

- `jv_cryption.gd`: `PRIVATE_KEY` sabiti ve CRC32 varyantı
- `ko_session.gd`: `SERVERLIST_HAS_ECHO`, `SERVERLIST_HAS_LAN_IP`, LS_LOGIN_REQ cevap formatı
- `WIZ_VERSION_CHECK` cevabının alan sırası

## Yol haritası

- [x] **0. İskelet:** Proje, hareket, kamera, paket çerçevesi
- [x] **1. Ağ:** Login bağlantısı, giriş paketi, şifreleme, sunucu listesi, oyun sunucusuna giriş
- [x] **PC:** Klavye/fare kontrolleri, Forward+ renderer, yeniden boyutlanan pencere, tam ekran
- [x] **Yerel test:** Yerel login/game sunucusu + JSON veritabanı
- [x] **Veritabanı:** Tablolar, şema, doğrulama, CSV/JSON, editör
- [x] **Launcher:** Manifest tabanlı patch indirme, otomatik Windows derlemesi
- [ ] **Patch barındırma:** Patch dosyalarının herkese açık bir adrese yüklenmesi
- [ ] **2. Formatlar:** TBL okuma, harita (gtd/opd), karakter ve nesne modelleri
- [ ] **3. Oyun:** Karakter seçimi, oyuna giriş, diğer oyuncuları görme, hareket senkronu
- [ ] **4. Savaş:** Hedef seçme, skill barı, PVP
- [ ] **5. Arayüz:** Envanter, takas, pazar, sohbet, klan
- [ ] **6. Mobil:** Android/iOS export, dokunmatik arayüz, performans, pil, ekran boyutları

## Hile koruması ilkesi

İstemci **hiçbir şeye karar vermez**: hız, menzil, hasar, cooldown, item işlemleri
her zaman sunucuda doğrulanır. İstemcideki hız/menzil değerleri sadece görsel tahmin içindir.

## Yasal not

Orijinal Knight Online dosyaları bu repoya yüklenmez. Repo **private** tutulur.
