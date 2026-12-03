// MykoGorunum.cpp: aciklama MykoGorunum.h icinde.

#include "StdAfx.h"
#include "MykoGorunum.h"
#include "GameBase.h"

#include <N3Base/N3Base.h>
#include <shared/Ini.h>

#include <algorithm>
#include <cctype>

namespace
{
struct Ayar
{
	bool bHazir         = false;
	std::string szKaynak;    // normallestirilmis ad (kucuk harf, bosluksuz)
	int iHedefResrc     = 0; // Hedef esyanin model numarasi
	int iHedefIcon      = 0; // Hedef esyanin simge numarasi
	float fParlama      = 1.35f;
	uint32_t dwRenk     = 0;
	bool bPatlama       = false;
};

Ayar s_Ayar;

std::string Normallestir(const std::string& sz)
{
	std::string out;
	out.reserve(sz.size());
	for (char c : sz)
	{
		unsigned char uc = static_cast<unsigned char>(c);
		if (std::isalnum(uc))
			out.push_back(static_cast<char>(std::tolower(uc)));
	}
	return out;
}

bool AdUyar(const std::string& szAd, const std::string& szAranan)
{
	if (szAranan.empty() || szAd.empty())
		return false;
	return Normallestir(szAd).find(szAranan) != std::string::npos;
}

void Hazirla()
{
	if (s_Ayar.bHazir)
		return;
	s_Ayar.bHazir           = true;

	std::string szIni       = CN3Base::PathGet() + "Option.ini";
	CIni ini(szIni);
	std::string szKaynak    = ini.GetString("MYKO_GORUNUM", "Kaynak", "Hell Breaker");
	std::string szHedef     = ini.GetString("MYKO_GORUNUM", "Hedef", "Iron Impact");
	int iYuzde              = ini.GetInt("MYKO_GORUNUM", "ParlamaYuzde", 135);
	iYuzde                  = std::clamp(iYuzde, 50, 300);
	s_Ayar.fParlama         = static_cast<float>(iYuzde) / 100.0f;

	// Renk: yogunluk tum kanallari, sari orani yesil (ve biraz mavi) kanali azaltir -> kirmiziya kayar
	s_Ayar.bPatlama         = ini.GetInt("MYKO_GORUNUM", "ParlamaPatlama", 0) != 0;

	int iYogunluk           = std::clamp(ini.GetInt("MYKO_GORUNUM", "ParlamaYogunluk", 60), 10, 100);
	int iSari               = std::clamp(ini.GetInt("MYKO_GORUNUM", "ParlamaSari", 35), 0, 100);
	if (iYogunluk < 100 || iSari < 100)
	{
		auto kanal = [](int iDeger) { return static_cast<uint32_t>(std::clamp(iDeger, 0, 255)); };
		uint32_t a = kanal(255 * iYogunluk / 100);
		uint32_t r = a;
		uint32_t g = kanal(255 * iYogunluk * iSari / 10000);
		uint32_t b = kanal(255 * iYogunluk * iSari / 20000);
		s_Ayar.dwRenk = (a << 24) | (r << 16) | (g << 8) | b;
		if (s_Ayar.dwRenk == 0)
			s_Ayar.dwRenk = 0x01000000;
	}

	s_Ayar.szKaynak         = Normallestir(szKaynak);
	std::string szHedefNorm = Normallestir(szHedef);
	if (szHedefNorm.empty() || szHedefNorm == s_Ayar.szKaynak)
	{
		s_Ayar.szKaynak.clear();
		return;
	}

	// Hedef: adi uyan, modeli olan ilk (en kucuk numarali) esya
	for (const auto& [dwID, item] : CGameBase::s_pTbl_Items_Basic.GetMap())
	{
		if (item.dwIDResrc == 0 || !AdUyar(item.szName, szHedefNorm))
			continue;
		s_Ayar.iHedefResrc = static_cast<int>(item.dwIDResrc);
		s_Ayar.iHedefIcon  = static_cast<int>(item.dwIDIcon);
		break;
	}

	if (s_Ayar.iHedefResrc == 0)
		s_Ayar.szKaynak.clear(); // hedef bulunamadi: hicbir sey degistirme
}
} // namespace

namespace MykoGorunum
{
bool DegisenEsya(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt)
{
	Hazirla();
	if (pItem == nullptr || s_Ayar.szKaynak.empty())
		return false;

	// sadece silahlar (elde tutulan model)
	if (pItem->byAttachPoint > ITEM_POS_TWOHANDLEFT)
		return false;

	if (AdUyar(pItem->szName, s_Ayar.szKaynak))
		return true;
	return pItemExt != nullptr && AdUyar(pItemExt->szHeader, s_Ayar.szKaynak);
}

bool Uygula(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt, int& iIDResrc, int& iIDIcon)
{
	if (!DegisenEsya(pItem, pItemExt))
		return false;

	iIDResrc = s_Ayar.iHedefResrc;
	if (s_Ayar.iHedefIcon != 0)
		iIDIcon = s_Ayar.iHedefIcon;
	return true;
}

std::string OrijinalPlugDosyasi(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt)
{
	if (pItem == nullptr)
		return {};

	int iIDResrc = (pItemExt != nullptr && pItemExt->dwIDResrc != 0) ? static_cast<int>(pItemExt->dwIDResrc)
																	   : static_cast<int>(pItem->dwIDResrc);
	if (iIDResrc == 0)
		return {};

	return fmt::format("Item\\{:01}_{:04}_{:02}_{:01}.n3cplug", (iIDResrc / 10000000), (iIDResrc / 1000) % 10000,
		(iIDResrc / 10) % 100, iIDResrc % 10);
}

float ParlamaOlcek()
{
	Hazirla();
	return s_Ayar.fParlama;
}

uint32_t ParlamaRenk()
{
	Hazirla();
	return s_Ayar.dwRenk;
}

bool ParlamaPatlama()
{
	Hazirla();
	return s_Ayar.bPatlama;
}
} // namespace MykoGorunum
