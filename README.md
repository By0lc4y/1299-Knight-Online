# 1299 Knight Online myko sunucusu (hobi, ticari değil)

Amaç: OpenKO tabanlı, 1299 client ile çalışan, 1. seviyeden kasılan klasik bir myko sunucusu.

## İçerik
- Kaynak kod: OpenKO (MIT lisanslı), 31 Mayıs 2026 tarihli kopya (commit 651eb9c). Orijinal README: `README.OpenKO.md`.
- `db/`: OpenKO-db'den hazırlanmış KN_online veritabanı scriptleri. `kur.cmd` dört dosyayı sırayla çalıştırır (SQL Server 2017 Express ve üstü).
- `.github/workflows/myko_server_paket.yml`: GitHub Actions'ta sunucuyu Windows için derleyip `myko-sunucu-win32` paketi olarak yükler (Actions sekmesi → son çalışma → Artifacts).

Eski Godot mobil client denemesi `eski-godot` dalında duruyor.
Oyun client dosyaları telifli olduğu için bu repoda yer almaz.
