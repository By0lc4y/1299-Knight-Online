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

Veritabanı bir JSON dosyası (`user://local_db.json`):
Windows'ta `%APPDATA%\Godot\app_userdata\1299 Knight Online\local_db.json`.
Hesaplar, şifrenin tuzlu SHA-256 özeti, ırk, premium süresi, online durumu burada tutulur.
Dosyayı silersen ilk açılışta `test / 1234` ile yeniden oluşur.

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
godot --headless -s res://tests/test_net.gd       # paket, şifreleme, yerel sunucu akışı
godot --headless -s res://tests/test_login_ui.gd  # giriş ekranından dünyaya kadar
```

## Klasör yapısı

```
scenes/          login.tscn (ana sahne), world.tscn (test dünyası)
scripts/world/   Oyuncu, kamera, dünya
scripts/ui/      Giriş ekranı, dokunmatik joystick (sadece dokunmatik cihazda)
scripts/net/     Bağlantı, paket okuma/yazma, JvCryption, opcode'lar, oturum akışı (autoload "Net")
server/          Yerel test sunucusu + JSON veritabanı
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
