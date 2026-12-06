#ifndef SERVER_EBENEZER_MYKOSISTEM_H
#define SERVER_EBENEZER_MYKOSISTEM_H

#pragma once

#include <cstddef>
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

// Knight Clerk (NPC_CLAN) tiklandi: eski konusmanin ilk menusune "Exchanging the cape key" eklenecek
void KnightClerk(CUser* user, int16_t nid);

// CUser::SelectMsg: Knight Clerk'in ilk menusuyse secenegi bos yere ekler (mesaj / olay dizileri)
bool KnightClerkMenuEk(CUser* user, int32_t* mesajlar, int32_t* olaylar, int n);

// Sarvice [Cape Merchant] (NPC_MARK) tiklandi
void PelerinNpc(EbenezerApp* main, CUser* user, int16_t nid);

// WIZ_SELECT_MSG: bizim menu olayimizsa isler ve true doner
bool SecimAl(EbenezerApp* main, CUser* user, int olay);

// AI sunucusundan gelen NPC adi: Sabice / Habice [Mantle] -> Sarvice [Cape Merchant]
void NpcAdiDuzelt(char* ad, size_t boyut);

// Klan grade'leri guncellendi: grade 4-5 klanlarin pelerini gizlenir
void KlanGradeDegisti(EbenezerApp* main);

// Klan bozuldu ya da yeni kuruldu: pelerin, pelerin anahtari, simge ve ittifak sifirlanir
void KlanSifirla(EbenezerApp* main, int16_t id);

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
