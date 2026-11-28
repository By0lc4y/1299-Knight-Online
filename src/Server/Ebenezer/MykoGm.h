#ifndef SERVER_EBENEZER_MYKOGM_H
#define SERVER_EBENEZER_MYKOGM_H

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace Ebenezer
{

class EbenezerApp;
class CUser;

// Myko: sohbetten yazilan + GM komutlari (bastan yazildi).
// Komut listesi ve aciklamalar: docs/GM_Komutlari.txt
//
// Ceza kayitlari (ban, susturma, IP ban) veritabaninda MYKO_CEZA tablosunda durur,
// giris yapilan IP'ler MYKO_GIRIS tablosuna yazilir. Iki tablo da sunucu acilirken
// yoksa kendiliginden olusturulur (elle SQL calistirmak gerekmez).
namespace MykoGm
{

// Sunucu acilirken bir kez: tablolari olusturur, aktif cezalari bellege alir.
void Init(EbenezerApp* main);

// GM sohbete + ile baslayan bir sey yazdi. Bu bizim komutumuzsa calistirir ve true dondurur.
// false -> eski OperationMessage komutlarina (+zonechange, +give_item ...) birakilir.
bool Process(EbenezerApp* main, CUser* gm, std::string_view text);

// Ilk kelime bizim komutlardan biri mi? (GM olmayana "yetki gerekir" demek icin)
bool IsKnownCommand(std::string_view text);

// Giris kontrolleri
bool IsLoginBlocked(const char* accountId, const std::string& ip);
bool IsCharBanned(const char* charId);

// Susturma: kalan saniye (0 = susturulmamis)
int64_t MuteSecondsLeft(const char* charId);

// Karakter secildi: hesap + karakter + IP kaydi (permaban/hdban icin)
void RecordLogin(const char* accountId, const char* charId, const std::string& ip);

// Gorunmez GM: oyuna girince ve biri onu gorunce durumu tekrar gonderilir.
void OnUserEnteredGame(CUser* user);
void OnUserInfoSent(CUser* viewer, CUser* other);
void OnUserInOut(CUser* user);

// +snow/+rain/+clear sonrasi otomatik hava degisimi durur (+hava_oto ile geri acilir).
bool IsWeatherLocked();

// AI sunucusundan gelen cevaplar
void OnAiSummonResult(EbenezerApp* main, char* pBuf);
void OnAiDropRoll(EbenezerApp* main, char* pBuf);

// Sinif bazli upgrade orani (editorden): MYKO_ESYA_SINIF (esya -> 1 low, 2 middle, 3 high)
// ve MYKO_UPGRADE_SINIF (sinif + arti seviyesi -> oran 0..10000). Init ve +ayar_yenile yukler.
void LoadUpgradeGrades();

// Bu esya icin editorde oran ayarlanmissa rate'e yazar ve true doner.
bool UpgradeRateOverride(int originItemId, int& rate);

} // namespace MykoGm

} // namespace Ebenezer

#endif // SERVER_EBENEZER_MYKOGM_H
