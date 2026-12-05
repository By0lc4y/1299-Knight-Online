#ifndef SERVER_EBENEZER_MYKOSISTEM_H
#define SERVER_EBENEZER_MYKOSISTEM_H

#pragma once

#include <cstdint>
#include <string_view>

class CIni;

namespace Ebenezer
{

class EbenezerApp;
class CUser;
class CNpc;

// Myko: 1299 istemcisinde penceresi olmayan sistemler (bastan yazildi). Pencereyi sunucu tarif
// eder, istemci (src/Client/WarFare/MykoPencere.cpp) cizer. Ayrintilar MykoSistem.cpp basinda.
//
//   +kral     Kral sistemi (secim, hazine, duyuru, exp etkinligi, hava, odul)
//   +kira     Esya kiralama
//   +kale     Delos kale kusatmasi (CSW)
//   +klan     Klan pelerini + ittifak     (+ic <mesaj> ittifak sohbeti)
//   +donusum  Donusum (mob kiligina girme)
//
// Tablolar (MYKO_KRAL, MYKO_KIRALIK, MYKO_KALE, MYKO_KLAN) sunucu acilirken yoksa olusturulur.
namespace MykoSistem
{

void Init(EbenezerApp* main);
void LoadAyarlar(::CIni& ini);

// 6 saniyede bir (GameTimeTick)
void Tick(EbenezerApp* main);

// Sohbete + ile baslayan bir sey yazildi (GM olsun olmasin). Bizim komutsa true.
bool OyuncuKomutu(EbenezerApp* main, CUser* user, std::string_view text);

// WIZ_MYKO_PENCERE (istemciden)
void PaketAl(EbenezerApp* main, CUser* user, char* pBuf);

// Klan Gorevlisi (NPC_CLAN) tiklandi: Myko klan penceresi (pelerin, simge, eski NPC konusmasi)
void KlanNpc(EbenezerApp* main, CUser* user, int16_t nid);

// Oyuncu oyuna girdi: unvanlar, pelerinler, kiralik esya hatirlatmasi
void OyunaGirdi(EbenezerApp* main, CUser* user);

// Bir oyuncu NPC'yi oldurdu (kale bekcisi)
void NpcOldu(EbenezerApp* main, CNpc* npc, CUser* katil);

// Kralin exp etkinligi (mobdan gelen exp)
int ExpBonus(CUser* user, int exp);

// NPC'den alisveris: kralin hazinesine vergi payi (oyuncudan fazladan alinmaz)
void NpcAlisVergisi(CUser* user, int64_t tutar);

// Bu seri numarali esya su an kirada mi? (satilamaz, takas / pazar / depo / yok etme / upgrade olmaz)
bool KiralikMi(int64_t serial);

// Kiralik esya islemi engellendi mesaji
void KiralikUyari(CUser* user);

} // namespace MykoSistem

} // namespace Ebenezer

#endif // SERVER_EBENEZER_MYKOSISTEM_H
