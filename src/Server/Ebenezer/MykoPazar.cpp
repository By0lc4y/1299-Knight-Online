// MykoPazar.cpp: oyuncu pazari (merchant / tezgah).
//
// 1299 istemcisinde tezgah penceresi yoktu; istemci kendi cizdigi pencereyi kullanir
// (src/Client/WarFare/MykoPazar.cpp). Bu dosya sunucu tarafidir.
//
// Paketler (WIZ_MERCHANT = 0x68):
//   istemci -> sunucu
//     MERCHANT_OPEN       u8 adet, adet x (u8 kare 0..11, u8 canta yeri 0..27, u32 esya, u16 adet, u32 birim fiyat), u8 ilan uzunlugu, ilan
//     MERCHANT_CLOSE      -
//     MERCHANT_ITEM_LIST  u16 saticinin id'si                        (pazara bak)
//     MERCHANT_ITEM_BUY   u16 satici, u8 kare, u32 esya, u16 adet     (satin al)
//   sunucu -> istemci
//     MERCHANT_OPEN       u8 sonuc (1 acildi / 0 acilmadi)
//     MERCHANT_CLOSE      -                                          (pazarin kapandi)
//     MERCHANT_ITEM_LIST  u16 satici, string2 ad, 12 x (u32 esya, u16 adet, u16 dayaniklilik, u32 birim fiyat)
//     MERCHANT_ITEM_BUY   u8 sonuc (1 / 0)
//     MERCHANT_MYKO_ILAN  string2 satici, string2 ilan              (herkese, 3 dakikada bir)
//     MERCHANT_ITEM_PURCHASED (saticiya) u8 kare, u16 satilan, u16 kalan, u32 kazanilan gold, string2 alici
//   WIZ_MERCHANT_INOUT (0x69, bolgeye): u8 1 acik / 0 kapali, u16 oyuncu, [acik ise] 4 x u32 vitrin esyasi + 4 x u32 birim fiyat

#include "pch.h"
#include "Define.h"
#include "EbenezerApp.h"
#include "User.h"
#include "MykoSistem.h"

#include <shared/packets.h>
#include <shared-server/utilities.h>
#include <shared-server/MykoDenge.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cmath>

namespace Ebenezer
{

namespace
{
constexpr float PAZAR_BAKMA_MESAFESI = 15.0f;
constexpr int64_t GOLD_SINIR         = 2100000000;
} // namespace

void CUser::MykoPazarPaket(char* pBuf)
{
	int index          = 0;
	uint8_t subcommand = GetByte(pBuf, index);

	switch (subcommand)
	{
		case MERCHANT_OPEN:
			MykoPazarAc(pBuf + index);
			break;

		case MERCHANT_CLOSE:
			MykoPazarKapat(true);
			break;

		case MERCHANT_ITEM_LIST:
			MykoPazarListeGonder(GetShort(pBuf, index));
			break;

		case MERCHANT_ITEM_BUY:
			MykoPazarSatinAl(pBuf + index);
			break;

		default:
			break;
	}
}

void CUser::MykoPazarAc(char* pBuf)
{
	int index = 0;
	char sendBuffer[64] {};
	int sendIndex = 0;

	auto cevap    = [&](uint8_t sonuc)
	{
		sendIndex = 0;
		SetByte(sendBuffer, WIZ_MERCHANT, sendIndex);
		SetByte(sendBuffer, MERCHANT_OPEN, sendIndex);
		SetByte(sendBuffer, sonuc, sendIndex);
		Send(sendBuffer, sendIndex);
	};

	if (m_bMykoPazar)
		MykoPazarKapat(false);

	if (MykoDenge::Al(MykoDenge::PAZAR_ACIK) < 0.5)
	{
		SendGmFeedback("Pazar bu sunucuda kapali.");
		cevap(0);
		return;
	}

	if (m_bResHpType == USER_DEAD || m_pUserData->m_sHp <= 0)
	{
		SendGmFeedback("Olu iken pazar kurulamaz.");
		cevap(0);
		return;
	}

	if (m_sExchangeUser != -1)
	{
		SendGmFeedback("Ticaret yaparken pazar kurulamaz.");
		cevap(0);
		return;
	}

	const int adet = GetByte(pBuf, index);
	if (adet <= 0 || adet > MYKO_PAZAR_KARE)
	{
		cevap(0);
		return;
	}

	std::array<MykoPazarKare, MYKO_PAZAR_KARE> yeni {};
	bool cantaKullanildi[HAVE_MAX] {};

	for (int i = 0; i < adet; i++)
	{
		const int kare     = GetByte(pBuf, index);
		const int yer      = GetByte(pBuf, index);
		const int esya     = GetDWORD(pBuf, index);
		const int sayi     = static_cast<uint16_t>(GetShort(pBuf, index));
		const int64_t fiyat = static_cast<uint32_t>(GetDWORD(pBuf, index));

		if (kare < 0 || kare >= MYKO_PAZAR_KARE || yer < 0 || yer >= HAVE_MAX || yeni[kare].ItemId != 0
			|| cantaKullanildi[yer])
		{
			cevap(0);
			return;
		}

		const _ITEM_DATA& d = m_pUserData->m_sItemArray[SLOT_MAX + yer];
		model::Item* pTable = m_pMain->m_ItemTableMap.GetData(esya);
		if (pTable == nullptr || d.nNum != esya || esya == ITEM_GOLD || sayi <= 0 || fiyat <= 0
			|| fiyat > GOLD_SINIR)
		{
			SendGmFeedback("Pazar: esya cantada bulunamadi ya da fiyat gecersiz.");
			cevap(0);
			return;
		}

		if (MykoSistem::KiralikMi(d.nSerialNum))
		{
			MykoSistem::KiralikUyari(this);
			cevap(0);
			return;
		}

		const int elde = pTable->Countable != 0 ? d.sCount : 1;
		if (sayi > elde)
		{
			SendGmFeedback("Pazar: cantadakinden fazla adet girildi.");
			cevap(0);
			return;
		}

		cantaKullanildi[yer] = true;
		yeni[kare].InvPos    = static_cast<uint8_t>(yer);
		yeni[kare].ItemId    = esya;
		yeni[kare].Count     = static_cast<int16_t>(pTable->Countable != 0 ? sayi : 1);
		yeni[kare].Price     = static_cast<uint32_t>(fiyat);
	}

	// Myko: pazar ilani (sadece yazdirilabilir ingilizce karakterler, en cok 100)
	m_szMykoPazarIlan.clear();
	const int ilanUzunluk = GetByte(pBuf, index);
	if (ilanUzunluk > 0 && ilanUzunluk <= 100)
	{
		char ilan[128] {};
		GetString(ilan, pBuf, ilanUzunluk, index);
		for (int c = 0; c < ilanUzunluk; c++)
		{
			const unsigned char h = static_cast<unsigned char>(ilan[c]);
			if (h >= 0x20 && h < 0x7f)
				m_szMykoPazarIlan.push_back(static_cast<char>(h));
		}
		while (!m_szMykoPazarIlan.empty() && m_szMykoPazarIlan.back() == ' ')
			m_szMykoPazarIlan.pop_back();
	}

	m_MykoPazar  = yeni;
	m_bMykoPazar = true;
	cevap(1);

	m_fMykoPazarIlanZaman = TimeGet();
	MykoPazarIlanGonder();

	char buf[64] {};
	int idx = 0;
	MykoPazarGorunumPaketi(buf, idx);
	m_pMain->Send_Region(buf, idx, m_pUserData->m_bZone, m_RegionX, m_RegionZ);

	spdlog::info("MykoPazar: {} pazar kurdu ({} esya)", m_pUserData->m_id, adet);
}

void CUser::MykoPazarGorunumPaketi(char* buf, int& idx) const
{
	SetByte(buf, WIZ_MERCHANT_INOUT, idx);
	SetByte(buf, m_bMykoPazar ? 1 : 0, idx);
	SetShort(buf, _socketId, idx);
	if (!m_bMykoPazar)
		return;

	// Myko: 4 vitrin esyasi, ardindan ayni sirayla 4 birim fiyat (vitrin ipucundaki "coins" kutusu icin)
	uint32_t fiyat[4] {};
	int yazilan = 0;
	for (const MykoPazarKare& k : m_MykoPazar)
	{
		if (k.ItemId == 0 || yazilan >= 4)
			continue;
		SetDWORD(buf, k.ItemId, idx);
		fiyat[yazilan] = k.Price;
		yazilan++;
	}
	for (; yazilan < 4; yazilan++)
		SetDWORD(buf, 0, idx);
	for (uint32_t f : fiyat)
		SetDWORD(buf, f, idx);
}

void CUser::MykoPazarIlanGonder()
{
	if (!m_bMykoPazar || m_szMykoPazarIlan.empty())
		return;

	char buf[256] {};
	int idx = 0;
	SetByte(buf, WIZ_MERCHANT, idx);
	SetByte(buf, MERCHANT_MYKO_ILAN, idx);
	SetString2(buf, m_pUserData->m_id, idx);
	SetString2(buf, m_szMykoPazarIlan, idx);
	m_pMain->Send_All(buf, idx);
}

void CUser::MykoPazarKapat(bool bBildir)
{
	if (!m_bMykoPazar)
		return;

	m_szMykoPazarIlan.clear();

	m_bMykoPazar = false;
	m_MykoPazar  = {};

	char buf[16] {};
	int idx = 0;
	MykoPazarGorunumPaketi(buf, idx);
	m_pMain->Send_Region(buf, idx, m_pUserData->m_bZone, m_RegionX, m_RegionZ);

	idx = 0;
	SetByte(buf, WIZ_MERCHANT, idx);
	SetByte(buf, MERCHANT_CLOSE, idx);
	Send(buf, idx);

	if (bBildir)
		spdlog::info("MykoPazar: {} pazari kapatti", m_pUserData->m_id);
}

void CUser::MykoPazarBolgeyeGoster(CUser* pViewer)
{
	if (pViewer == nullptr || !m_bMykoPazar)
		return;

	char buf[64] {};
	int idx = 0;
	MykoPazarGorunumPaketi(buf, idx);
	pViewer->Send(buf, idx);
}

void CUser::MykoPazarListeGonder(int saticiId)
{
	auto pSatici = m_pMain->GetUserPtr(saticiId);
	if (pSatici == nullptr || !pSatici->m_bMykoPazar || pSatici.get() == this)
	{
		SendGmFeedback("Bu oyuncunun acik pazari yok.");
		return;
	}

	if (pSatici->m_pUserData->m_bZone != m_pUserData->m_bZone
		|| std::hypot(pSatici->m_pUserData->m_curx - m_pUserData->m_curx,
			   pSatici->m_pUserData->m_curz - m_pUserData->m_curz)
			   > PAZAR_BAKMA_MESAFESI)
	{
		SendGmFeedback("Pazara bakmak icin yaklasin.");
		return;
	}

	char buf[512] {};
	int idx = 0;
	SetByte(buf, WIZ_MERCHANT, idx);
	SetByte(buf, MERCHANT_ITEM_LIST, idx);
	SetShort(buf, saticiId, idx);
	SetString2(buf, pSatici->m_pUserData->m_id, idx);
	for (const MykoPazarKare& k : pSatici->m_MykoPazar)
	{
		const _ITEM_DATA* d = k.ItemId != 0 ? &pSatici->m_pUserData->m_sItemArray[SLOT_MAX + k.InvPos] : nullptr;
		SetDWORD(buf, k.ItemId, idx);
		SetShort(buf, k.Count, idx);
		SetShort(buf, d != nullptr ? d->sDuration : 0, idx);
		SetDWORD(buf, k.Price, idx);
	}
	Send(buf, idx);
}

void CUser::MykoPazarSatinAl(char* pBuf)
{
	int index           = 0;
	const int saticiId  = GetShort(pBuf, index);
	const int kare      = GetByte(pBuf, index);
	const int esya      = GetDWORD(pBuf, index);
	const int istenen   = static_cast<uint16_t>(GetShort(pBuf, index));

	char buf[128] {};
	int idx      = 0;
	auto sonuc   = [&](uint8_t s, std::string_view msg)
	{
		if (!msg.empty())
			SendGmFeedback(msg);
		idx = 0;
		SetByte(buf, WIZ_MERCHANT, idx);
		SetByte(buf, MERCHANT_ITEM_BUY, idx);
		SetByte(buf, s, idx);
		Send(buf, idx);
	};

	auto pSatici = m_pMain->GetUserPtr(saticiId);
	if (pSatici == nullptr || !pSatici->m_bMykoPazar || pSatici.get() == this || kare < 0 || kare >= MYKO_PAZAR_KARE)
	{
		sonuc(0, "Pazar kapanmis.");
		return;
	}

	if (m_sExchangeUser != -1 || m_bMykoPazar)
	{
		sonuc(0, "Ticaret yaparken ya da kendi pazarin acikken alis veris yapilamaz.");
		return;
	}

	if (pSatici->m_pUserData->m_bZone != m_pUserData->m_bZone
		|| std::hypot(pSatici->m_pUserData->m_curx - m_pUserData->m_curx,
			   pSatici->m_pUserData->m_curz - m_pUserData->m_curz)
			   > PAZAR_BAKMA_MESAFESI)
	{
		sonuc(0, "Pazara cok uzaksin.");
		return;
	}

	MykoPazarKare& k = pSatici->m_MykoPazar[kare];
	if (k.ItemId == 0 || k.ItemId != esya || istenen <= 0 || istenen > k.Count)
	{
		sonuc(0, "Bu esya satildi ya da adet yetersiz.");
		pSatici->MykoPazarListeGonderKime(this);
		return;
	}

	model::Item* pTable = m_pMain->m_ItemTableMap.GetData(esya);
	_ITEM_DATA& kaynak  = pSatici->m_pUserData->m_sItemArray[SLOT_MAX + k.InvPos];
	const bool sayili   = pTable != nullptr && pTable->Countable != 0;
	if (pTable == nullptr || kaynak.nNum != esya || (sayili ? kaynak.sCount < istenen : istenen != 1))
	{
		sonuc(0, "Satici esyayi cantasindan kaldirmis.");
		pSatici->MykoPazarKapat(false);
		return;
	}

	const int64_t toplam = static_cast<int64_t>(k.Price) * istenen;
	if (toplam > m_pUserData->m_iGold)
	{
		sonuc(0, "Yeterli paran yok.");
		return;
	}

	if (static_cast<int64_t>(pSatici->m_pUserData->m_iGold) + toplam > GOLD_SINIR)
	{
		sonuc(0, "Saticinin parasi en fazla sinirda, satis yapilamaz.");
		return;
	}

	const int hedef = GetEmptySlot(esya, sayili ? 1 : 0);
	if (hedef < 0 || hedef >= HAVE_MAX)
	{
		sonuc(0, "Cantanda yer yok.");
		return;
	}

	_ITEM_DATA& alinan = m_pUserData->m_sItemArray[SLOT_MAX + hedef];
	if (alinan.nNum != 0 && (!sayili || alinan.nNum != esya || alinan.sCount + istenen > MAX_ITEM_COUNT))
	{
		sonuc(0, "Cantanda yer yok.");
		return;
	}

	// --- esya: saticidan aliciya ---
	const bool yeniKare = alinan.nNum == 0;
	if (yeniKare)
	{
		alinan.nNum       = esya;
		alinan.sCount     = 0;
		alinan.sDuration  = kaynak.sDuration;
		alinan.nSerialNum = sayili ? 0 : kaynak.nSerialNum;
	}
	alinan.sCount = static_cast<int16_t>(alinan.sCount + istenen);

	const int16_t dayaniklilik = kaynak.sDuration;
	const int saticiYer        = k.InvPos;
	if (sayili)
		kaynak.sCount = static_cast<int16_t>(kaynak.sCount - istenen);
	if (!sayili || kaynak.sCount <= 0)
	{
		kaynak.nNum       = 0;
		kaynak.sCount     = 0;
		kaynak.sDuration  = 0;
		kaynak.nSerialNum = 0;
	}

	k.Count = static_cast<int16_t>(k.Count - istenen);
	const int kalan = k.Count;
	if (k.Count <= 0)
		k = {};

	// --- para ---
	CurrencyChange(m_pUserData->m_iGold, static_cast<int32_t>(-toplam));
	CurrencyChange(pSatici->m_pUserData->m_iGold, static_cast<int32_t>(toplam));

	ItemLogToAgent(pSatici->m_pUserData->m_id, m_pUserData->m_id, ITEM_LOG_MERCHANT_BUY, alinan.nSerialNum, esya,
		istenen, dayaniklilik);

	// --- istemcilere ---
	auto esyaPaketi = [](CUser* u, int yer, int id, int sayi, int dur, bool yeni)
	{
		char b[64] {};
		int i = 0;
		SetByte(b, WIZ_ITEM_COUNT_CHANGE, i);
		SetShort(b, 1, i);
		SetByte(b, 1, i);
		SetByte(b, static_cast<uint8_t>(yer), i);
		SetDWORD(b, id, i);
		SetDWORD(b, sayi, i);
		SetByte(b, yeni ? ITEM_COUNT_CHANGE_NEW : ITEM_COUNT_CHANGE_EXISTING, i);
		SetShort(b, dur, i);
		u->Send(b, i);
	};

	auto goldPaketi = [](CUser* u, uint8_t tur, int miktar)
	{
		char b[32] {};
		int i = 0;
		SetByte(b, WIZ_GOLD_CHANGE, i);
		SetByte(b, tur, i);
		SetDWORD(b, miktar, i);
		SetDWORD(b, u->m_pUserData->m_iGold, i);
		u->Send(b, i);
	};

	SendItemWeight();
	esyaPaketi(this, hedef, esya, alinan.sCount, alinan.sDuration, yeniKare);
	goldPaketi(this, GOLD_CHANGE_LOSE, static_cast<int>(toplam));

	// saticinin cantasi: kalan adet (0 ise istemci kareyi bosaltir)
	pSatici->SendItemWeight();
	esyaPaketi(pSatici.get(), saticiYer, esya, kaynak.nNum == esya ? kaynak.sCount : 0,
		kaynak.nNum == esya ? kaynak.sDuration : 0, false);

	sonuc(1, "");

	// saticiya: kalan esya ve kazanc
	{
		char b[128] {};
		int i = 0;
		SetByte(b, WIZ_MERCHANT, i);
		SetByte(b, MERCHANT_ITEM_PURCHASED, i);
		SetByte(b, static_cast<uint8_t>(kare), i);
		SetShort(b, istenen, i);
		SetShort(b, kalan, i);
		SetDWORD(b, static_cast<uint32_t>(toplam), i);
		SetString2(b, m_pUserData->m_id, i);
		pSatici->Send(b, i);
	}

	spdlog::info("MykoPazar: {} -> {} esya={} adet={} toplam={}", pSatici->m_pUserData->m_id, m_pUserData->m_id,
		esya, istenen, toplam);

	// Pazarda hic esya kalmadiysa kapanir; kalmissa aliciya guncel liste.
	bool bos = true;
	for (const MykoPazarKare& kk : pSatici->m_MykoPazar)
		if (kk.ItemId != 0)
			bos = false;

	if (bos)
	{
		pSatici->SendGmFeedback("Pazardaki tum esyalar satildi, pazar kapandi.");
		pSatici->MykoPazarKapat(false);
	}
	else
	{
		pSatici->MykoPazarListeGonderKime(this);

		// Myko: tezgahin ustundeki vitrin (ilk 4 esya) cevredeki herkeste guncellensin
		char vb[64] {};
		int vi = 0;
		pSatici->MykoPazarGorunumPaketi(vb, vi);
		m_pMain->Send_Region(vb, vi, pSatici->m_pUserData->m_bZone, pSatici->m_RegionX, pSatici->m_RegionZ);
	}
}

void CUser::MykoPazarListeGonderKime(CUser* pAlici)
{
	if (pAlici != nullptr)
		pAlici->MykoPazarListeGonder(_socketId);
}

} // namespace Ebenezer
