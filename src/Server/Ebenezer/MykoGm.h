#ifndef SERVER_EBENEZER_MYKOGM_H
#define SERVER_EBENEZER_MYKOGM_H

#pragma once

#include "GameDefine.h" // model::ItemUpgrade, ANVIL_REQ_MAX

class CIni;

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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
bool NttStep(int id, int& target, int& grade, bool& unlock);
bool UpgradeRateOverride(int originItemId, int& rate);

// Upgrade editorunde kagida ozel oran girildiyse (MYKO_KAGIT_ORAN: kagit + arti seviyesi) onu verir.
bool ScrollRateOverride(const int32_t (&reqItemId)[ANVIL_REQ_MAX], const uint8_t (&reqItemPos)[ANVIL_REQ_MAX],
	int level, int& rate);

// Esyanin sinifi: 1 low, 2 middle, 3 high, 0 bilinmiyor (editorde "oyundan al" yapilmamis).
int ItemGrade(int originItemId);

/// Low / Middle class bir kagit, ITEM_UPGRADE tarifindeki ayni turden High class kagidin yerine gecer mi.
bool ScrollStandsFor(int givenScroll, int expectedScroll, int originItemId);

// Anvil'de tarif bulunamadiginda oyuncuya gosterilen teshis satiri
std::string UpgradeFailInfo(int originItemId, const int32_t (&reqItemId)[ANVIL_REQ_MAX],
	const uint8_t (&reqItemPos)[ANVIL_REQ_MAX], int recipeCount);

// Anvil'de hicbir tarif uymadiysa: tek gereken esya Upgrade Scroll (379016000) ya da
// Blessed Upgrade Scroll (379021000) ve esya Low / Middle sinifsa (ya da sinifi bilinmiyorsa)
// bir ust arti seviyesine basma tarifi uretir. Uretebildiyse true.
bool ScrollUpgradeRecipe(EbenezerApp* main, int originItemId, const int32_t (&reqItemId)[ANVIL_REQ_MAX],
	const uint8_t (&reqItemPos)[ANVIL_REQ_MAX], model::ItemUpgrade& recipe);

// Skill arasi gizli bekleme (ms). MYKO_SKILL_GECIKME tablosu: nSkill 0 = genel, digerleri skille ozel.
inline constexpr int MYKO_SKILL_GECIKME_VARSAYILAN = 800; // yakin dovus kombo suresi varsayilani
void LoadSkillDelays();
void SkillDelays(int& genel, std::vector<std::pair<int, int>>& liste);

// Skill animasyon modu (MYKO_SKILL_ANIM): skill no -> 1 = hazirlama suresi 0 olsa da hazirlama animasyonu oynar.
void SkillAnimModes(std::vector<std::pair<int, int>>& liste);

// Skill sonrasi gorunmez bekleme (MYKO_SKILL_BEKLEME, ms) ve animasyon hizi (MYKO_SKILL_ANIMHIZ, %).
// nSkill 1..4 = warrior / rogue / mage / priest meslek varsayilani, digerleri skill no.
// MYKO_SKILL_ANIMSURE (ms): hazirlamanin basindan animasyonun sonuna toplam sure (ok skilleri icin)
void SkillBeklemeVeAnimHiz(std::vector<std::pair<int, int>>& bekleme, std::vector<std::pair<int, int>>& animHiz,
	std::vector<std::pair<int, int>>& animSure);

// ---- Etkinlikler (bkz. MykoGm.cpp "Etkinlikler") ----
// gameserver.ini [MYKO] SAVAS_* ve FT_* ayarlari (LoadMykoSettings / +ayar_yenile cagirir).
void LoadEtkinlikAyarlari(::CIni& ini);
// 6 saniyede bir (GameTimeTick): otomatik Lunar savasi ve Forgotten Temple zamanlayicisi.
void EtkinlikTick(EbenezerApp* main);
// Savas kazanani ilan edilince kazanan irktan savasa katilanlara odul.
void SavasOdulu(EbenezerApp* main, int kazananIrk);

// Diger Myko sistemlerinin kullandigi basit veritabani yardimcilari (parametreli SQL).
bool SqlCalistir(const std::string& sql, const std::vector<std::string>& params);
std::vector<std::string> SqlListe(const std::string& sql, const std::vector<std::string>& params);

// Charon'un kagitlari
inline constexpr int MYKO_UPGRADE_SCROLL         = 379016000;
inline constexpr int MYKO_BLESSED_UPGRADE_SCROLL = 379021000;

} // namespace MykoGm

} // namespace Ebenezer

#endif // SERVER_EBENEZER_MYKOGM_H
