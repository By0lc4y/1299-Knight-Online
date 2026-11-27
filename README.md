# 1299 Knight Online — Mobil İstemci (Godot 4)

Knight Online 1299 PVP sunucusu için Godot 4 ile yazılan mobil (Android/iOS) ve PC istemcisi.

## Çalıştırma

1. Godot 4 (standard sürüm) ile `project.godot` dosyasını aç.
2. **F5** ile çalıştır. PC'de WASD, mobilde sol alttaki joystick ile hareket edilir.
   (PC'de fareyle joystick'i sürükleyerek dokunmatik kontrolü test edebilirsin.)

## Klasör yapısı

```
scenes/          Godot sahneleri
scripts/world/   Oyuncu, kamera, dünya
scripts/ui/      Dokunmatik kontroller ve arayüz
scripts/net/     Sunucu bağlantısı ve KO paket yapısı
formats/         KO dosya formatı okuyucuları (tbl, gtd, n3chr ...)
assets/          Projeye ait kendi asset'lerimiz (orijinal KO dosyaları DEĞİL)
```

## Yol haritası

- [x] **0. İskelet:** Proje, hareket, kamera, dokunmatik joystick, paket çerçevesi
- [ ] **1. Ağ:** Login sunucusuna bağlanma, giriş paketi, şifreleme, sunucu listesi
- [ ] **2. Formatlar:** TBL okuma, harita (gtd/opd), karakter ve nesne modelleri
- [ ] **3. Oyun:** Karakter seçimi, oyuna giriş, diğer oyuncuları görme, hareket senkronu
- [ ] **4. Savaş:** Hedef seçme, skill barı, PVP, mobil için otomatik hedefleme
- [ ] **5. Arayüz:** Envanter, takas, pazar, sohbet, klan
- [ ] **6. Mobil:** Android/iOS export, performans, pil, ekran boyutları

## Hile koruması ilkesi

İstemci **hiçbir şeye karar vermez**: hız, menzil, hasar, cooldown, item işlemleri
her zaman sunucuda doğrulanır. İstemcideki hız/menzil değerleri sadece görsel tahmin içindir.

## Yasal not

Orijinal Knight Online dosyaları bu repoya yüklenmez. Repo **private** tutulur.
