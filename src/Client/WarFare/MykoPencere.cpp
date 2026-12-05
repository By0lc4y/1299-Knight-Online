// MykoPencere.cpp: sunucunun tarif ettigi pencere + unvan + pelerin + donusum. Aciklama: MykoPencere.h

#include "StdAfx.h"
#include "MykoPencere.h"
#include "APISocket.h"
#include "GameProcMain.h"
#include "LocalInput.h"
#include "PlayerMySelf.h"
#include "PlayerOther.h"
#include "PlayerOtherMgr.h"
#include "PacketDef.h"

#include <N3Base/DFont.h>
#include <N3Base/N3Base.h>
#include <N3Base/N3Chr.h>
#include <N3Base/N3Texture.h>
#include <N3Base/N3UIDef.h>
#include <shared/Ini.h>
#include <shared/packets.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
constexpr int PANEL_W     = 460;
constexpr int PAD         = 14;
constexpr int BASLIK_H    = 30;
constexpr int SATIR_H     = 32;
constexpr int METIN_SATIR = 16;
constexpr int DUGME_H     = 26;
constexpr int GAP         = 6;
constexpr int GIRIS_H     = 26;
constexpr int EN_COK_SATIR = 9;
constexpr int EN_COK_METIN = 14;

constexpr int FONT_BASLIK = 13;
constexpr int FONT_YAZI   = 10;

constexpr D3DCOLOR C_ZEMIN  = 0xe8141210;
constexpr D3DCOLOR C_KENAR  = 0xffa08040;
constexpr D3DCOLOR C_SATIR  = 0xff2a2620;
constexpr D3DCOLOR C_SATIRU = 0xff4a3c24;
constexpr D3DCOLOR C_ALTIN  = 0xffffd27a;
constexpr D3DCOLOR C_YAZI   = 0xffe8e0d0;
constexpr D3DCOLOR C_SOLUK  = 0xff9a8f80;
constexpr D3DCOLOR C_BEYAZ  = 0xffffffff;

const char* const FONT_ADI = "Arial";

enum : uint8_t
{
	P_AC      = 1,
	P_KAPAT   = 2,
	P_BILGI   = 3,
	P_UNVAN   = 4,
	P_PELERIN = 5,
	P_DONUSUM = 6,
	P_SIMGE   = 7
};

constexpr int PELERIN_EN_COK = 50;
constexpr int SIMGE_KENAR    = 32;
constexpr uint16_t W_KLAN_SIMGE = 64; // sunucu: bu penceredeki 1. dugme = simge.bmp yukle

bool Icinde(const RECT& rc, const POINT& pt)
{
	return pt.x >= rc.left && pt.x < rc.right && pt.y >= rc.top && pt.y < rc.bottom;
}

struct DurumYedek
{
	DWORD z = 0, fog = 0, alpha = 0, src = 0, dst = 0, atest = 0, cull = 0, cop = 0, ca1 = 0, ca2 = 0, aop = 0, aa1 = 0,
		  aa2 = 0, fvf = 0;
	IDirect3DBaseTexture9* tex = nullptr;

	DurumYedek()
	{
		auto* d = CN3Base::s_lpD3DDev;
		d->GetRenderState(D3DRS_ZENABLE, &z);
		d->GetRenderState(D3DRS_FOGENABLE, &fog);
		d->GetRenderState(D3DRS_ALPHABLENDENABLE, &alpha);
		d->GetRenderState(D3DRS_SRCBLEND, &src);
		d->GetRenderState(D3DRS_DESTBLEND, &dst);
		d->GetRenderState(D3DRS_ALPHATESTENABLE, &atest);
		d->GetRenderState(D3DRS_CULLMODE, &cull);
		d->GetTextureStageState(0, D3DTSS_COLOROP, &cop);
		d->GetTextureStageState(0, D3DTSS_COLORARG1, &ca1);
		d->GetTextureStageState(0, D3DTSS_COLORARG2, &ca2);
		d->GetTextureStageState(0, D3DTSS_ALPHAOP, &aop);
		d->GetTextureStageState(0, D3DTSS_ALPHAARG1, &aa1);
		d->GetTextureStageState(0, D3DTSS_ALPHAARG2, &aa2);
		d->GetTexture(0, &tex);
		d->GetFVF(&fvf);

		d->SetRenderState(D3DRS_ZENABLE, FALSE);
		d->SetRenderState(D3DRS_FOGENABLE, FALSE);
		d->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		d->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		d->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		d->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	}

	~DurumYedek()
	{
		auto* d = CN3Base::s_lpD3DDev;
		d->SetRenderState(D3DRS_ZENABLE, z);
		d->SetRenderState(D3DRS_FOGENABLE, fog);
		d->SetRenderState(D3DRS_ALPHABLENDENABLE, alpha);
		d->SetRenderState(D3DRS_SRCBLEND, src);
		d->SetRenderState(D3DRS_DESTBLEND, dst);
		d->SetRenderState(D3DRS_ALPHATESTENABLE, atest);
		d->SetRenderState(D3DRS_CULLMODE, cull);
		d->SetTextureStageState(0, D3DTSS_COLOROP, cop);
		d->SetTextureStageState(0, D3DTSS_COLORARG1, ca1);
		d->SetTextureStageState(0, D3DTSS_COLORARG2, ca2);
		d->SetTextureStageState(0, D3DTSS_ALPHAOP, aop);
		d->SetTextureStageState(0, D3DTSS_ALPHAARG1, aa1);
		d->SetTextureStageState(0, D3DTSS_ALPHAARG2, aa2);
		d->SetTexture(0, tex);
		if (tex != nullptr)
			tex->Release();
		d->SetFVF(fvf);
	}

	DurumYedek(const DurumYedek&)            = delete;
	DurumYedek& operator=(const DurumYedek&) = delete;
};

void Dortgen(LPDIRECT3DTEXTURE9 tex, float l, float t, float r, float b, float u0, float v0, float u1, float v1, D3DCOLOR c)
{
	auto* d = CN3Base::s_lpD3DDev;
	if (d == nullptr)
		return;

	l -= 0.5f;
	t -= 0.5f;
	r -= 0.5f;
	b -= 0.5f;

	__VertexTransformed v[4];
	v[0].Set(l, t, UI_DEFAULT_Z, UI_DEFAULT_RHW, c, u0, v0);
	v[1].Set(r, t, UI_DEFAULT_Z, UI_DEFAULT_RHW, c, u1, v0);
	v[2].Set(l, b, UI_DEFAULT_Z, UI_DEFAULT_RHW, c, u0, v1);
	v[3].Set(r, b, UI_DEFAULT_Z, UI_DEFAULT_RHW, c, u1, v1);

	DurumYedek yedek;
	if (tex != nullptr)
	{
		d->SetTexture(0, tex);
		d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		d->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		d->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	}
	else
	{
		d->SetTexture(0, nullptr);
		d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	}

	d->SetFVF(FVF_TRANSFORMED);
	d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(__VertexTransformed));
}

void Doldur(const RECT& rc, D3DCOLOR c)
{
	Dortgen(nullptr, (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, 0, 0, 0, 0, c);
}

void Cerceve(const RECT& rc, D3DCOLOR c)
{
	Doldur({ rc.left, rc.top, rc.right, rc.top + 1 }, c);
	Doldur({ rc.left, rc.bottom - 1, rc.right, rc.bottom }, c);
	Doldur({ rc.left, rc.top, rc.left + 1, rc.bottom }, c);
	Doldur({ rc.right - 1, rc.top, rc.right, rc.bottom }, c);
}

std::string Kucuk(std::string s)
{
	for (char& c : s)
		c = static_cast<char>(::tolower(static_cast<unsigned char>(c)));
	return s;
}

bool EsyaBilgi(int iItemID, std::string& szIconFN, std::string& szName)
{
	__TABLE_ITEM_BASIC* pItem = CGameBase::s_pTbl_Items_Basic.Find(iItemID / 1000 * 1000);
	__TABLE_ITEM_EXT* pExt    = nullptr;
	if (pItem != nullptr && pItem->byExtIndex < MAX_ITEM_EXTENSION)
		pExt = CGameBase::s_pTbl_Items_Exts[pItem->byExtIndex].Find(iItemID % 1000);
	if (pItem == nullptr || CGameBase::s_pPlayer == nullptr)
		return false;

	e_PartPosition ePart = PART_POS_UNKNOWN;
	e_PlugPosition ePlug = PLUG_POS_UNKNOWN;
	CGameBase::MakeResrcFileNameForUPC(pItem, pExt, nullptr, &szIconFN, ePart, ePlug, CGameBase::s_pPlayer->m_InfoBase.eRace);
	szName = (pExt != nullptr && !pExt->szHeader.empty() ? pExt->szHeader + " " : std::string()) + pItem->szName;
	return true;
}

// ---- unvan / pelerin durumu (sunucudan) ----
struct __Unvan
{
	std::string szUnvan;
	D3DCOLOR crRenk = 0xffffd27a;
	CDFont* pFont   = nullptr;
};

std::map<std::string, __Unvan> s_Unvanlar; // kucuk ad -> unvan
std::map<int, int> s_Pelerinler;           // klan -> desen

void UnvanlariTemizle()
{
	for (auto& [_, u] : s_Unvanlar)
		delete u.pFont;
	s_Unvanlar.clear();
}

// ---- pelerin desenleri ----
struct __Desen
{
	D3DCOLOR crAna;
	D3DCOLOR crIkinci;
	int iDesen;
};

const __Desen DESENLER[13] = {
	{ 0xff000000, 0xff000000, 0 },
	{ 0xffb01818, 0xffe0b040, 0 }, // Kizil Ates
	{ 0xff182858, 0xffc0c8d8, 1 }, // Gece Mavisi
	{ 0xff1e5a28, 0xffe0b040, 2 }, // Orman Yesili
	{ 0xff4a1a6a, 0xffe0b040, 3 }, // Kraliyet Moru
	{ 0xffe8e8f0, 0xff2850a0, 4 }, // Kar Beyazi
	{ 0xff181818, 0xffa01010, 1 }, // Kara Kan
	{ 0xffe07010, 0xfff8d848, 5 }, // Gunes
	{ 0xff106870, 0xfff0f0f0, 6 }, // Deniz
	{ 0xffc89820, 0xff5a3810, 0 }, // Altin Aslan
	{ 0xff8cc8f0, 0xfff8f8ff, 2 }, // Buz
	{ 0xff505860, 0xfff0d040, 7 }, // Gok Gurultusu
	{ 0xff101820, 0xff7040a0, 3 }, // Gece Kuzgunu
};

LPDIRECT3DTEXTURE9 s_PelerinDokulari[PELERIN_EN_COK + 1] = {};

D3DCOLOR Karart(D3DCOLOR c, float f)
{
	const int r = std::clamp(static_cast<int>(((c >> 16) & 0xff) * f), 0, 255);
	const int g = std::clamp(static_cast<int>(((c >> 8) & 0xff) * f), 0, 255);
	const int b = std::clamp(static_cast<int>((c & 0xff) * f), 0, 255);
	return (c & 0xff000000) | (static_cast<DWORD>(r) << 16) | (static_cast<DWORD>(g) << 8) | static_cast<DWORD>(b);
}

bool DesenNoktasi(int iDesen, float u, float v)
{
	const float du = std::fabs(u - 0.5f);
	switch (iDesen)
	{
		case 0: // ortada baklava
			return du * 2.0f + std::fabs(v - 0.45f) * 1.4f < 0.36f;
		case 1: // dikey serit
			return du < 0.11f;
		case 2: // hac
			return du < 0.07f || (std::fabs(v - 0.38f) < 0.045f && du < 0.36f);
		case 3: // iki V
			return std::fabs(v - (0.28f + du * 0.7f)) < 0.045f || std::fabs(v - (0.5f + du * 0.7f)) < 0.045f;
		case 4: // halka
		{
			const float r = std::sqrt((u - 0.5f) * (u - 0.5f) + (v - 0.42f) * (v - 0.42f) * 0.36f);
			return std::fabs(r - 0.2f) < 0.04f;
		}
		case 5: // gunes
		{
			const float dx = u - 0.5f, dy = (v - 0.42f) * 0.6f;
			const float r  = std::sqrt(dx * dx + dy * dy);
			if (r < 0.14f)
				return true;
			const float a = std::atan2(dy, dx);
			return r < 0.27f && std::fabs(std::sin(a * 6.0f)) > 0.85f;
		}
		case 6: // dalgalar
		{
			const float y = v + std::sin(u * 12.566f) * 0.025f;
			return std::fmod(y, 0.2f) < 0.045f && v > 0.15f;
		}
		case 7: // simsek
		{
			const float t   = std::fmod(v * 5.0f, 1.0f);
			const float tri = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f;
			return std::fabs(u - (0.35f + tri * 0.3f)) < 0.06f && v > 0.12f && v < 0.85f;
		}
		default:
			return false;
	}
}

LPDIRECT3DTEXTURE9 PelerinDokusuUret(int iNo)
{
	auto* d = CN3Base::s_lpD3DDev;
	if (d == nullptr || iNo < 1 || iNo > PELERIN_EN_COK)
		return nullptr;

	constexpr int W = 64, H = 128;
	LPDIRECT3DTEXTURE9 tex = nullptr;
	if (FAILED(d->CreateTexture(W, H, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)) || tex == nullptr)
		return nullptr;

	D3DLOCKED_RECT lr {};
	if (FAILED(tex->LockRect(0, &lr, nullptr, 0)))
	{
		tex->Release();
		return nullptr;
	}

	const __Desen& ds = DESENLER[(iNo - 1) % 12 + 1];
	for (int y = 0; y < H; y++)
	{
		auto* satir = reinterpret_cast<DWORD*>(static_cast<uint8_t*>(lr.pBits) + y * lr.Pitch);
		for (int x = 0; x < W; x++)
		{
			const float u = x / static_cast<float>(W - 1);
			const float v = y / static_cast<float>(H - 1);
			D3DCOLOR c    = ds.crAna;
			if (x < 3 || x > W - 4 || y < 6 || y > H - 6)
				c = ds.crIkinci; // kenar
			else if (DesenNoktasi(ds.iDesen, u, v))
				c = ds.crIkinci;

			// kumas kivrimlari
			const float kivrim = 0.86f + 0.14f * std::fabs(std::cos(u * 3.14159f * 3.0f));
			satir[x]           = Karart(c, kivrim) | 0xff000000;
		}
	}
	tex->UnlockRect(0);
	return tex;
}
} // namespace

int MykoPelerinNo(int iKnightsID)
{
	if (iKnightsID <= 0)
		return 0;
	auto it = s_Pelerinler.find(iKnightsID);
	return it != s_Pelerinler.end() ? it->second : 0;
}

LPDIRECT3DTEXTURE9 MykoPelerinDoku(int iNo)
{
	if (iNo < 1 || iNo > PELERIN_EN_COK)
		return nullptr;
	if (s_PelerinDokulari[iNo] == nullptr)
		s_PelerinDokulari[iNo] = PelerinDokusuUret(iNo);
	return s_PelerinDokulari[iNo];
}

// ---- client'in kendi pelerin dosyalari (Item\cloak*) ----
namespace
{
class CMykoPelerinPlug : public CN3CPlugBase
{
public:
	CN3Texture* DokuDegistir(CN3Texture* p)
	{
		CN3Texture* eski = m_pTexRef;
		m_pTexRef        = p;
		return eski;
	}
};
} // namespace

namespace
{
bool s_bPelerinTarandi = false;
std::vector<std::string> s_PelerinModelleri; // "Item\\cloak_001.n3cplug" ...
std::vector<std::string> s_PelerinDesenleri; // "Item\\cloak_c_01.dxt" ...
CN3CPlugBase* s_PelerinPluglari[PELERIN_EN_COK + 1] = {};
bool s_PelerinPlugHatali[PELERIN_EN_COK + 1]       = {};

std::string KucukHarf(std::string s)
{
	for (char& c : s)
		if (c >= 'A' && c <= 'Z')
			c = static_cast<char>(c - 'A' + 'a');
	return s;
}

bool BitisVar(const std::string& s, const char* szSon)
{
	const size_t n = strlen(szSon);
	return s.size() >= n && s.compare(s.size() - n, n, szSon) == 0;
}

void PelerinDosyalariniTara()
{
	if (s_bPelerinTarandi)
		return;
	s_bPelerinTarandi = true;

	std::vector<std::string> desenlerHepsi, desenlerC;
	WIN32_FIND_DATAA fd {};
	const std::string szAra = CN3Base::PathGet() + "Item\\cloak*";
	HANDLE h                = FindFirstFileA(szAra.c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
	{
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			continue;
		const std::string szAd  = fd.cFileName;
		const std::string szKck = KucukHarf(szAd);
		if (BitisVar(szKck, ".n3cplug") || BitisVar(szKck, ".n3cplug_cloak"))
			s_PelerinModelleri.push_back("Item\\" + szAd);
		else if (BitisVar(szKck, ".dxt"))
		{
			desenlerHepsi.push_back("Item\\" + szAd);
			if (szKck.find("_c_") != std::string::npos)
				desenlerC.push_back("Item\\" + szAd);
		}
	}
	while (FindNextFileA(h, &fd));
	FindClose(h);

	auto kucukSira = [](const std::string& a, const std::string& b) { return KucukHarf(a) < KucukHarf(b); };
	std::sort(s_PelerinModelleri.begin(), s_PelerinModelleri.end(), kucukSira);
	s_PelerinDesenleri = desenlerC.empty() ? desenlerHepsi : desenlerC;
	std::sort(s_PelerinDesenleri.begin(), s_PelerinDesenleri.end(), kucukSira);

	CLogWriter::Write(fmt::format("Myko pelerin: {} model, {} desen bulundu (Item\\cloak*)", s_PelerinModelleri.size(),
		s_PelerinDesenleri.size()));
}
} // namespace

CN3CPlugBase* MykoPelerinModeli(int iNo)
{
	if (iNo < 1 || iNo > PELERIN_EN_COK)
		return nullptr;
	if (s_PelerinPluglari[iNo] != nullptr)
		return s_PelerinPluglari[iNo];
	if (s_PelerinPlugHatali[iNo])
		return nullptr;

	PelerinDosyalariniTara();
	if (s_PelerinModelleri.empty())
	{
		s_PelerinPlugHatali[iNo] = true;
		return nullptr;
	}

	// Desen dosyalari varsa: model hep ilki, desen klanin numarasina gore.
	// Desen yoksa: her numara sirayla bir model (kendi dokusuyla).
	const std::string& szModel = s_PelerinDesenleri.empty()
									 ? s_PelerinModelleri[(iNo - 1) % s_PelerinModelleri.size()]
									 : s_PelerinModelleri[0];

	auto* pPlug                = new CMykoPelerinPlug();
	if (!pPlug->LoadFromFile(szModel) || pPlug->PMeshInst()->GetNumVertices() <= 0)
	{
		CLogWriter::Write(fmt::format("Myko pelerin: {} yuklenemedi, kodla cizilen pelerin kullanilacak", szModel));
		delete pPlug;
		s_PelerinPlugHatali[iNo] = true;
		return nullptr;
	}

	if (!s_PelerinDesenleri.empty())
		pPlug->TexSet(s_PelerinDesenleri[(iNo - 1) % s_PelerinDesenleri.size()]);
	pPlug->m_bVisible        = true;

	s_PelerinPluglari[iNo] = pPlug;
	return pPlug;
}

// ---- klan simgesi (pelerinin ustunde) ----
namespace
{
struct __SimgeDoku
{
	int iNo                     = 0;
	int iSurum                  = -1;
	LPDIRECT3DTEXTURE9 pKaynak  = nullptr;
	CN3Texture* pDoku           = nullptr;
};

std::map<int, std::vector<uint16_t>> s_Simgeler; // klan -> 32x32 ARGB1555
std::map<int, int> s_SimgeSurum;
std::map<int, __SimgeDoku> s_SimgeDokulari;     // klan -> simgeli pelerin dokusu

struct __SimgeYer
{
	bool bHazir = false;
	float fX = 0.5f, fY = 0.35f, fBoy = 0.3f;
} s_SimgeYer;

void SimgeYeriOku()
{
	if (s_SimgeYer.bHazir)
		return;
	s_SimgeYer.bHazir = true;
	CIni ini(CN3Base::PathGet() + "Option.ini");
	s_SimgeYer.fX   = std::clamp(ini.GetInt("MYKO_PELERIN", "SimgeX", 50), 0, 100) / 100.0f;
	s_SimgeYer.fY   = std::clamp(ini.GetInt("MYKO_PELERIN", "SimgeY", 35), 0, 100) / 100.0f;
	s_SimgeYer.fBoy = std::clamp(ini.GetInt("MYKO_PELERIN", "SimgeBoy", 30), 5, 100) / 100.0f;
}

void ChatYaz(const std::string& s, D3DCOLOR c)
{
	if (CGameProcedure::s_pProcMain != nullptr)
		CGameProcedure::s_pProcMain->MsgOutput(s, c);
}

// simge.bmp -> 32x32 ARGB1555 (24/32 bit, sikistirmasiz). Mor (255,0,255) saydam.
bool BmpOku(const std::string& szYol, std::vector<uint16_t>& cikti, std::string& szHata)
{
	FILE* fp = nullptr;
	if (fopen_s(&fp, szYol.c_str(), "rb") != 0 || fp == nullptr)
	{
		szHata = szYol + " bulunamadi.";
		return false;
	}
	std::vector<uint8_t> b;
	fseek(fp, 0, SEEK_END);
	const long n = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (n > 54 && n < 8 * 1024 * 1024)
	{
		b.resize(static_cast<size_t>(n));
		if (fread(b.data(), 1, b.size(), fp) != b.size())
			b.clear();
	}
	fclose(fp);
	auto u16 = [&b](size_t o) { return static_cast<uint32_t>(b[o] | (b[o + 1] << 8)); };
	auto u32 = [&b](size_t o) { return static_cast<uint32_t>(b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)); };
	if (b.size() < 54 || b[0] != 'B' || b[1] != 'M')
	{
		szHata = "simge.bmp gecerli bir BMP degil.";
		return false;
	}
	const uint32_t ofs  = u32(10);
	const int w         = static_cast<int>(u32(18));
	int h               = static_cast<int32_t>(u32(22));
	const int bpp       = static_cast<int>(u16(28));
	const uint32_t comp = u32(30);
	const bool bAsagidan = h > 0;
	h                    = std::abs(h);
	if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || (bpp != 24 && bpp != 32) || (comp != 0 && comp != 3))
	{
		szHata = "simge.bmp 24 ya da 32 bit, sikistirmasiz olmali (en cok 1024x1024).";
		return false;
	}
	const size_t satir = ((static_cast<size_t>(w) * bpp / 8) + 3) & ~static_cast<size_t>(3);
	if (ofs + satir * h > b.size())
	{
		szHata = "simge.bmp eksik.";
		return false;
	}
	cikti.assign(SIMGE_KENAR * SIMGE_KENAR, 0);
	for (int y = 0; y < SIMGE_KENAR; y++)
	{
		for (int x = 0; x < SIMGE_KENAR; x++)
		{
			const int sx        = x * w / SIMGE_KENAR;
			int sy              = y * h / SIMGE_KENAR;
			if (bAsagidan)
				sy = h - 1 - sy;
			const uint8_t* px   = &b[ofs + satir * sy + static_cast<size_t>(sx) * (bpp / 8)];
			const int bl = px[0], g = px[1], r = px[2];
			const bool bSaydam  = (r > 240 && g < 16 && bl > 240) || (bpp == 32 && comp == 0 && px[3] < 128 && px[3] != 0);
			if (bSaydam)
				continue;
			cikti[y * SIMGE_KENAR + x] = static_cast<uint16_t>(0x8000 | ((r >> 3) << 10) | ((g >> 3) << 5) | (bl >> 3));
		}
	}
	return true;
}
} // namespace

void MykoSimgeAyarla(int iKlan, const std::vector<uint16_t>& v)
{
	if (iKlan <= 0)
		return;
	if (v.empty())
		s_Simgeler.erase(iKlan);
	else
		s_Simgeler[iKlan] = v;
	s_SimgeSurum[iKlan]++;
}

void MykoSimgeYolla()
{
	std::vector<uint16_t> v;
	std::string szHata;
	if (!BmpOku(CN3Base::PathGet() + "simge.bmp", v, szHata))
	{
		ChatYaz("Klan simgesi: " + szHata, 0xffff8080);
		return;
	}
	if (CGameProcedure::s_pSocket == nullptr)
		return;
	std::vector<uint8_t> buf(16 + v.size() * 2, 0);
	int i = 0;
	CAPISocket::MP_AddByte(buf.data(), i, WIZ_MYKO_PENCERE);
	CAPISocket::MP_AddByte(buf.data(), i, 2); // SIMGE
	CAPISocket::MP_AddShort(buf.data(), i, static_cast<int16_t>(SIMGE_KENAR));
	for (uint16_t px : v)
		CAPISocket::MP_AddShort(buf.data(), i, static_cast<int16_t>(px));
	CGameProcedure::s_pSocket->Send(buf.data(), i);
	ChatYaz("Klan simgesi gonderildi.", 0xffa0a0a0);
}

void MykoSimgeDokulariniSil()
{
	for (auto& [_, d] : s_SimgeDokulari)
		delete d.pDoku;
	s_SimgeDokulari.clear();
}

CN3Texture* MykoSimgeliDoku(int iKlan, int iNo, LPDIRECT3DTEXTURE9 pKaynak)
{
	auto itS = s_Simgeler.find(iKlan);
	if (itS == s_Simgeler.end() || pKaynak == nullptr || CN3Base::s_lpD3DDev == nullptr)
		return nullptr;

	__SimgeDoku& d = s_SimgeDokulari[iKlan];
	const int iSurum = s_SimgeSurum[iKlan];
	if (d.pDoku != nullptr && d.iNo == iNo && d.iSurum == iSurum && d.pKaynak == pKaynak)
		return d.pDoku;

	delete d.pDoku;
	d.pDoku   = nullptr;
	d.iNo     = iNo;
	d.iSurum  = iSurum;
	d.pKaynak = pKaynak;

	D3DSURFACE_DESC sd {};
	if (FAILED(pKaynak->GetLevelDesc(0, &sd)))
		return nullptr;
	auto* pDoku = new CN3Texture();
	if (!pDoku->Create(static_cast<int>(sd.Width), static_cast<int>(sd.Height), D3DFMT_A8R8G8B8, FALSE)
		|| pDoku->Get() == nullptr)
	{
		delete pDoku;
		return nullptr;
	}

	LPDIRECT3DSURFACE9 pSrc = nullptr, pDst = nullptr;
	pKaynak->GetSurfaceLevel(0, &pSrc);
	pDoku->Get()->GetSurfaceLevel(0, &pDst);
	bool bTamam = pSrc != nullptr && pDst != nullptr
				  && SUCCEEDED(D3DXLoadSurfaceFromSurface(pDst, nullptr, nullptr, pSrc, nullptr, nullptr, D3DX_FILTER_TRIANGLE, 0));
	if (pSrc != nullptr)
		pSrc->Release();
	if (pDst != nullptr)
		pDst->Release();

	D3DSURFACE_DESC dd {};
	D3DLOCKED_RECT lr {};
	if (bTamam && SUCCEEDED(pDoku->Get()->GetLevelDesc(0, &dd)) && SUCCEEDED(pDoku->Get()->LockRect(0, &lr, nullptr, 0)))
	{
		SimgeYeriOku();
		const int W     = static_cast<int>(dd.Width), H = static_cast<int>(dd.Height);
		const int boy   = std::max(4, static_cast<int>(W * s_SimgeYer.fBoy));
		const int x0    = static_cast<int>(W * s_SimgeYer.fX) - boy / 2;
		const int y0    = static_cast<int>(H * s_SimgeYer.fY) - boy / 2;
		const auto& sim = itS->second;
		for (int y = 0; y < boy; y++)
		{
			const int ty = y0 + y;
			if (ty < 0 || ty >= H)
				continue;
			auto* satir = reinterpret_cast<DWORD*>(static_cast<uint8_t*>(lr.pBits) + ty * lr.Pitch);
			for (int x = 0; x < boy; x++)
			{
				const int tx = x0 + x;
				if (tx < 0 || tx >= W)
					continue;
				const uint16_t px = sim[(y * SIMGE_KENAR / boy) * SIMGE_KENAR + (x * SIMGE_KENAR / boy)];
				if ((px & 0x8000) == 0)
					continue;
				const DWORD r = ((px >> 10) & 31) * 255 / 31, g = ((px >> 5) & 31) * 255 / 31, bl = (px & 31) * 255 / 31;
				satir[tx]     = (satir[tx] & 0xff000000) | (r << 16) | (g << 8) | bl;
			}
		}
		pDoku->Get()->UnlockRect(0);
	}
	else
	{
		bTamam = false;
	}

	if (!bTamam)
	{
		delete pDoku;
		return nullptr;
	}
	d.pDoku = pDoku;
	return pDoku;
}

void MykoPelerinPlugCiz(CN3CPlugBase* pPlug, int iKlan, int iNo, const __Matrix44& mtxParent, const __Matrix44& mtxJoint)
{
	if (pPlug == nullptr)
		return;
	CN3Texture* pAsil  = pPlug->Tex();
	CN3Texture* pSimge = (pAsil != nullptr) ? MykoSimgeliDoku(iKlan, iNo, pAsil->Get()) : nullptr;
	if (pSimge == nullptr)
	{
		pPlug->Render(mtxParent, mtxJoint);
		return;
	}
	auto* p = static_cast<CMykoPelerinPlug*>(pPlug);
	p->DokuDegistir(pSimge);
	pPlug->Render(mtxParent, mtxJoint);
	p->DokuDegistir(pAsil);
}

int MykoUnvanCiz(const std::string& szID, float fX, float fY)
{
	if (s_Unvanlar.empty() || szID.empty())
		return 0;
	auto it = s_Unvanlar.find(Kucuk(szID));
	if (it == s_Unvanlar.end())
		return 0;

	__Unvan& u = it->second;
	if (u.pFont == nullptr)
	{
		u.pFont = new CDFont(FONT_ADI, 11, D3DFONT_BOLD);
		u.pFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
		u.pFont->RestoreDeviceObjects();
		u.pFont->SetText(u.szUnvan);
	}

	const SIZE s  = u.pFont->GetSize();
	const float x = fX - s.cx / 2.0f;
	const float y = fY - s.cy - 3.0f;
	u.pFont->DrawText(x + 1.0f, y + 1.0f, 0xff000000, 0);
	u.pFont->DrawText(x, y, u.crRenk, 0);
	return s.cy + 3;
}

// ---------------------------------------------------------------------------------------------

CMykoPencere::CMykoPencere() = default;

CMykoPencere::~CMykoPencere()
{
	Release();
	UnvanlariTemizle();
	for (auto& t : s_PelerinDokulari)
	{
		if (t != nullptr)
			t->Release();
		t = nullptr;
	}
	for (auto& p : s_PelerinPluglari)
	{
		delete p;
		p = nullptr;
	}
	MykoSimgeDokulariniSil();
}

void CMykoPencere::Release()
{
	for (auto& [_, p] : m_Yazilar)
		delete p;
	m_Yazilar.clear();
	for (auto& [_, p] : m_Olcu)
		delete p;
	m_Olcu.clear();
	m_Ikonlar.clear();
}

CDFont* CMykoPencere::Yazi(int iSize, const std::string& szText)
{
	if (CN3Base::s_lpD3DDev == nullptr || szText.empty())
		return nullptr;

	auto key = std::make_pair(iSize, szText);
	auto it  = m_Yazilar.find(key);
	if (it != m_Yazilar.end())
		return it->second;

	if (m_Yazilar.size() > 500)
	{
		for (auto& [_, p] : m_Yazilar)
			delete p;
		m_Yazilar.clear();
	}

	CDFont* pFont = new CDFont(FONT_ADI, iSize, D3DFONT_BOLD);
	pFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
	pFont->RestoreDeviceObjects();
	pFont->SetText(szText);
	m_Yazilar[key] = pFont;
	return pFont;
}

SIZE CMykoPencere::YaziBoyu(int iSize, const std::string& szText)
{
	CDFont* p = Yazi(iSize, szText);
	return p != nullptr ? p->GetSize() : SIZE { 0, 0 };
}

void CMykoPencere::YaziCiz(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bOrta)
{
	CDFont* p = Yazi(iSize, szText);
	if (p == nullptr)
		return;
	if (bOrta)
		x -= p->GetSize().cx / 2;
	p->DrawText(static_cast<float>(x + 1), static_cast<float>(y + 1), 0xc0000000, 0);
	p->DrawText(static_cast<float>(x), static_cast<float>(y), color, 0);
}

CN3Texture* CMykoPencere::Ikon(const std::string& szFN)
{
	if (szFN.empty())
		return nullptr;
	auto it = m_Ikonlar.find(szFN);
	if (it != m_Ikonlar.end())
		return it->second;
	CN3Texture* p   = CN3Base::s_MngTex.Get(szFN);
	m_Ikonlar[szFN] = p;
	return p;
}

std::vector<std::string> CMykoPencere::Sar(int iSize, const std::string& szText, int iGenislik)
{
	std::vector<std::string> out;
	CDFont*& pOlcu = m_Olcu[iSize];
	if (pOlcu == nullptr && CN3Base::s_lpD3DDev != nullptr)
	{
		pOlcu = new CDFont(FONT_ADI, iSize, D3DFONT_BOLD);
		pOlcu->InitDeviceObjects(CN3Base::s_lpD3DDev);
		pOlcu->RestoreDeviceObjects();
	}

	auto genislik = [&](const std::string& s) -> int
	{
		if (pOlcu == nullptr || s.empty())
			return static_cast<int>(s.size()) * 7;
		SIZE sz {};
		if (!pOlcu->GetTextExtent(s, static_cast<int>(s.size()), &sz))
			return static_cast<int>(s.size()) * 7;
		return sz.cx;
	};

	size_t bas = 0;
	while (bas <= szText.size())
	{
		size_t son = szText.find('\n', bas);
		std::string paragraf = szText.substr(bas, son == std::string::npos ? std::string::npos : son - bas);
		std::string satir;
		size_t i = 0;
		while (i < paragraf.size())
		{
			size_t j = paragraf.find(' ', i);
			std::string kelime = paragraf.substr(i, j == std::string::npos ? std::string::npos : j - i);
			std::string aday   = satir.empty() ? kelime : satir + " " + kelime;
			if (!satir.empty() && genislik(aday) > iGenislik)
			{
				out.push_back(satir);
				satir = kelime;
			}
			else
			{
				satir = aday;
			}
			if (j == std::string::npos)
				break;
			i = j + 1;
		}
		out.push_back(satir);
		if (son == std::string::npos)
			break;
		bas = son + 1;
	}
	return out;
}

void CMykoPencere::Kapat()
{
	m_bAcik = false;
	m_szGirdi.clear();
}

void CMykoPencere::Yerlesim()
{
	const int W = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int H = static_cast<int>(CN3Base::s_CameraData.vp.Height);

	m_Satirlar = Sar(FONT_YAZI, m_szMetin, PANEL_W - PAD * 2);
	if (static_cast<int>(m_Satirlar.size()) > EN_COK_METIN)
		m_Satirlar.resize(EN_COK_METIN);
	while (!m_Satirlar.empty() && m_Satirlar.back().empty())
		m_Satirlar.pop_back();

	m_iGorunen        = std::min(static_cast<int>(m_Liste.size()), EN_COK_SATIR);
	const int dugmeSa = m_Dugmeler.empty() ? 0 : (static_cast<int>(m_Dugmeler.size()) + 3) / 4;

	int h = BASLIK_H + PAD;
	h += static_cast<int>(m_Satirlar.size()) * METIN_SATIR + (m_Satirlar.empty() ? 0 : GAP);
	h += m_iGorunen * SATIR_H + (m_iGorunen > 0 ? GAP : 0);
	h += m_iGiris != 0 ? (METIN_SATIR + GIRIS_H + GAP) : 0;
	h += dugmeSa * (DUGME_H + GAP);
	h += PAD;

	const int x = std::max(0, (W - PANEL_W) / 2);
	const int y = std::max(0, std::min(90, H - h - 10));
	m_rcPanel   = { x, y, x + PANEL_W, y + h };
	m_rcKapat   = { x + PANEL_W - 26, y + 4, x + PANEL_W - 4, y + 26 };

	int yy      = y + BASLIK_H + PAD;
	m_iMetinY   = yy;
	yy         += static_cast<int>(m_Satirlar.size()) * METIN_SATIR + (m_Satirlar.empty() ? 0 : GAP);

	const bool bKaydirma = static_cast<int>(m_Liste.size()) > EN_COK_SATIR;
	m_rcListe            = { x + PAD, yy, x + PANEL_W - PAD - (bKaydirma ? 26 : 0), yy + m_iGorunen * SATIR_H };
	m_rcYukari           = bKaydirma ? RECT { x + PANEL_W - PAD - 22, yy, x + PANEL_W - PAD, yy + 30 } : RECT {};
	m_rcAsagi            = bKaydirma ? RECT { x + PANEL_W - PAD - 22, m_rcListe.bottom - 30, x + PANEL_W - PAD,
										 m_rcListe.bottom }
									 : RECT {};
	yy                  += m_iGorunen * SATIR_H + (m_iGorunen > 0 ? GAP : 0);

	if (m_iGiris != 0)
	{
		yy        += METIN_SATIR;
		m_rcGiris  = { x + PAD, yy, x + PANEL_W - PAD, yy + GIRIS_H };
		yy        += GIRIS_H + GAP;
	}
	else
	{
		m_rcGiris = {};
	}

	const int dw = (PANEL_W - PAD * 2 - GAP * 3) / 4;
	for (size_t i = 0; i < m_Dugmeler.size(); i++)
	{
		const int r      = static_cast<int>(i) / 4;
		const int c      = static_cast<int>(i) % 4;
		const int l      = x + PAD + c * (dw + GAP);
		const int t      = yy + r * (DUGME_H + GAP);
		m_Dugmeler[i].rc = { l, t, l + dw, t + DUGME_H };
	}
}

void CMykoPencere::TikGonder(uint32_t dwId)
{
	if (CGameProcedure::s_pSocket == nullptr)
		return;

	if (m_wNo == W_KLAN_SIMGE && dwId == 1)
	{
		MykoSimgeYolla();
		return;
	}

	uint8_t buf[512] {};
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_MYKO_PENCERE);
	CAPISocket::MP_AddByte(buf, i, 1); // TIK
	CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(m_wNo));
	CAPISocket::MP_AddDword(buf, i, dwId);
	std::string sz = m_szGirdi.substr(0, 180);
	CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(sz.size()));
	CAPISocket::MP_AddString(buf, i, sz);
	CGameProcedure::s_pSocket->Send(buf, i);
}

void CMykoPencere::MsgRecv(Packet& pkt)
{
	const uint8_t eSub = pkt.read<uint8_t>();

	auto oku2 = [&pkt]() -> std::string
	{
		std::string s;
		const int iLen = pkt.read<int16_t>();
		if (iLen > 0 && iLen < 4000)
			pkt.readString(s, iLen);
		return s;
	};

	switch (eSub)
	{
		case P_AC:
		{
			m_wNo      = pkt.read<uint16_t>();
			m_szBaslik = oku2();
			m_szMetin  = oku2();

			m_Liste.clear();
			const int n = pkt.read<uint8_t>();
			for (int i = 0; i < n; i++)
			{
				__Satir s;
				s.dwId   = pkt.read<uint32_t>();
				s.dwEsya = pkt.read<uint32_t>();
				s.szYazi = oku2();
				s.crRenk = pkt.read<uint32_t>();
				if (s.dwEsya != 0)
					EsyaBilgi(static_cast<int>(s.dwEsya), s.szIkon, s.szAd);
				m_Liste.push_back(s);
			}

			m_Dugmeler.clear();
			const int m = pkt.read<uint8_t>();
			for (int i = 0; i < m; i++)
			{
				__Dugme d;
				d.dwId     = pkt.read<uint32_t>();
				d.szEtiket = oku2();
				m_Dugmeler.push_back(d);
			}

			const int iGiris = pkt.read<uint8_t>();
			m_szIpucu        = oku2();
			if (iGiris != m_iGiris || !m_bAcik)
				m_szGirdi.clear();
			m_iGiris  = iGiris;
			m_iKaydir = 0;
			m_bAcik   = true;
			Yerlesim();
			break;
		}

		case P_KAPAT:
			Kapat();
			break;

		case P_BILGI:
			m_szBilgi = oku2();
			m_crBilgi = pkt.read<uint32_t>();
			break;

		case P_UNVAN:
		{
			UnvanlariTemizle();
			const int n = pkt.read<uint16_t>();
			for (int i = 0; i < n && i < 50; i++)
			{
				std::string szAd = oku2();
				__Unvan u;
				u.szUnvan = oku2();
				u.crRenk  = pkt.read<uint32_t>();
				if (!szAd.empty())
					s_Unvanlar[Kucuk(szAd)] = u;
			}
			break;
		}

		case P_PELERIN:
		{
			s_Pelerinler.clear();
			const int n = pkt.read<uint16_t>();
			for (int i = 0; i < n; i++)
			{
				const int iKlan    = pkt.read<int16_t>();
				const int iPelerin = pkt.read<int16_t>();
				if (iKlan > 0 && iPelerin > 0 && iPelerin <= PELERIN_EN_COK)
					s_Pelerinler[iKlan] = iPelerin;
			}
			break;
		}

		case P_SIMGE:
		{
			const int iKlan = pkt.read<int16_t>();
			const int n     = pkt.read<uint16_t>();
			std::vector<uint16_t> v;
			if (n == SIMGE_KENAR * SIMGE_KENAR * 2)
			{
				v.resize(SIMGE_KENAR * SIMGE_KENAR);
				for (auto& px : v)
					px = pkt.read<uint16_t>();
			}
			MykoSimgeAyarla(iKlan, v);
			break;
		}

		case P_DONUSUM:
		{
			const int iID    = pkt.read<int16_t>();
			const int iResim = pkt.read<uint16_t>();
			const int iBoy   = pkt.read<uint16_t>();
			m_BekleyenDonusum[iID] = { { iResim, iBoy }, CN3Base::TimeGet() };
			Tick();
			break;
		}

		default:
			break;
	}
}

void CMykoPencere::Tick()
{
	if (m_BekleyenDonusum.empty())
		return;

	const float fSimdi = CN3Base::TimeGet();
	for (auto it = m_BekleyenDonusum.begin(); it != m_BekleyenDonusum.end();)
	{
		const int iID    = it->first;
		CPlayerBase* pPl = nullptr;
		if (CGameBase::s_pPlayer != nullptr && CGameBase::s_pPlayer->IDNumber() == iID)
			pPl = CGameBase::s_pPlayer;
		else if (CGameBase::s_pOPMgr != nullptr)
			pPl = CGameBase::s_pOPMgr->UPCGetByID(iID, false);

		if (pPl != nullptr)
		{
			pPl->MykoDonusumAyarla(it->second.first.first, it->second.first.second);
			it = m_BekleyenDonusum.erase(it);
		}
		else if (fSimdi - it->second.second > 5.0f)
		{
			it = m_BekleyenDonusum.erase(it); // oyuncu gorus alaninda degil
		}
		else
		{
			++it;
		}
	}
}

uint32_t CMykoPencere::FareYakala(uint32_t dwMouseFlags, const POINT& ptCur)
{
	if (!m_bAcik)
		return 0;

	const uint32_t dwTumFare = MOUSE_LBCLICK | MOUSE_LBCLICKED | MOUSE_LBDOWN | MOUSE_LBDBLCLK | MOUSE_RBCLICK
							   | MOUSE_RBCLICKED | MOUSE_RBDOWN | MOUSE_RBDBLCLK;
	if (!Icinde(m_rcPanel, ptCur))
		return 0;

	if (dwMouseFlags & MOUSE_LBCLICK)
	{
		if (Icinde(m_rcKapat, ptCur))
		{
			Kapat();
			return dwMouseFlags & dwTumFare;
		}

		if (Icinde(m_rcYukari, ptCur))
			m_iKaydir = std::max(0, m_iKaydir - EN_COK_SATIR);
		else if (Icinde(m_rcAsagi, ptCur))
			m_iKaydir = std::min(std::max(0, static_cast<int>(m_Liste.size()) - EN_COK_SATIR), m_iKaydir + EN_COK_SATIR);

		if (Icinde(m_rcListe, ptCur))
		{
			const int i = m_iKaydir + (ptCur.y - m_rcListe.top) / SATIR_H;
			if (i >= 0 && i < static_cast<int>(m_Liste.size()) && m_Liste[i].dwId != 0)
				TikGonder(m_Liste[i].dwId);
		}

		for (const __Dugme& d : m_Dugmeler)
		{
			if (Icinde(d.rc, ptCur))
			{
				TikGonder(d.dwId);
				break;
			}
		}
	}

	return dwMouseFlags & dwTumFare;
}

void CMykoPencere::YaziKlavye()
{
	CLocalInput* in = CGameProcedure::s_pLocalInput;
	if (in == nullptr)
		return;

	if (in->IsKeyPress(DIK_BACK) && !m_szGirdi.empty())
		m_szGirdi.pop_back();

	const bool bShift = in->IsKeyDown(DIK_LSHIFT) || in->IsKeyDown(DIK_RSHIFT);
	struct Tus
	{
		int dik;
		char c, cShift;
	};
	static const Tus rakamlar[] = { { DIK_1, '1', '!' }, { DIK_2, '2', '\'' }, { DIK_3, '3', '^' },
		{ DIK_4, '4', '+' }, { DIK_5, '5', '%' }, { DIK_6, '6', '&' }, { DIK_7, '7', '/' }, { DIK_8, '8', '(' },
		{ DIK_9, '9', ')' }, { DIK_0, '0', '=' }, { DIK_NUMPAD0, '0', '0' }, { DIK_NUMPAD1, '1', '1' },
		{ DIK_NUMPAD2, '2', '2' }, { DIK_NUMPAD3, '3', '3' }, { DIK_NUMPAD4, '4', '4' }, { DIK_NUMPAD5, '5', '5' },
		{ DIK_NUMPAD6, '6', '6' }, { DIK_NUMPAD7, '7', '7' }, { DIK_NUMPAD8, '8', '8' }, { DIK_NUMPAD9, '9', '9' } };
	static const Tus harfler[] = { { DIK_A, 'a', 'A' }, { DIK_B, 'b', 'B' }, { DIK_C, 'c', 'C' }, { DIK_D, 'd', 'D' },
		{ DIK_E, 'e', 'E' }, { DIK_F, 'f', 'F' }, { DIK_G, 'g', 'G' }, { DIK_H, 'h', 'H' }, { DIK_I, 'i', 'I' },
		{ DIK_J, 'j', 'J' }, { DIK_K, 'k', 'K' }, { DIK_L, 'l', 'L' }, { DIK_M, 'm', 'M' }, { DIK_N, 'n', 'N' },
		{ DIK_O, 'o', 'O' }, { DIK_P, 'p', 'P' }, { DIK_Q, 'q', 'Q' }, { DIK_R, 'r', 'R' }, { DIK_S, 's', 'S' },
		{ DIK_T, 't', 'T' }, { DIK_U, 'u', 'U' }, { DIK_V, 'v', 'V' }, { DIK_W, 'w', 'W' }, { DIK_X, 'x', 'X' },
		{ DIK_Y, 'y', 'Y' }, { DIK_Z, 'z', 'Z' }, { DIK_SPACE, ' ', ' ' }, { DIK_BACKSLASH, ',', ';' },
		{ DIK_MINUS, '*', '?' }, { DIK_EQUALS, '-', '_' }, { DIK_SLASH, '.', ':' } };

	const size_t enCok = m_iGiris == 1 ? 10 : 120;
	for (const Tus& t : rakamlar)
	{
		const bool bRakam = !bShift || t.dik >= DIK_NUMPAD7;
		if (in->IsKeyPress(t.dik) && m_szGirdi.size() < enCok && (m_iGiris == 2 || bRakam))
			m_szGirdi.push_back(m_iGiris == 1 ? t.c : (bShift ? t.cShift : t.c));
	}
	if (m_iGiris == 2)
	{
		for (const Tus& t : harfler)
			if (in->IsKeyPress(t.dik) && m_szGirdi.size() < enCok)
				m_szGirdi.push_back(bShift ? t.cShift : t.c);
	}
}

bool CMykoPencere::KlavyeIsle()
{
	if (!m_bAcik)
		return false;

	CLocalInput* in = CGameProcedure::s_pLocalInput;
	if (in == nullptr)
		return false;

	if (in->IsKeyPress(DIK_ESCAPE))
	{
		Kapat();
		return true;
	}

	if (m_iGiris == 0)
		return false;

	if (in->IsKeyPress(DIK_RETURN) || in->IsKeyPress(DIK_NUMPADENTER))
	{
		if (!m_Dugmeler.empty())
			TikGonder(m_Dugmeler.front().dwId);
		return true;
	}

	YaziKlavye();
	return true;
}

void CMykoPencere::Render(const POINT& ptCur)
{
	if (!m_bAcik || CN3Base::s_lpD3DDev == nullptr)
		return;

	Doldur(m_rcPanel, C_ZEMIN);
	Cerceve(m_rcPanel, C_KENAR);
	Doldur({ m_rcPanel.left + 1, m_rcPanel.top + 1, m_rcPanel.right - 1, m_rcPanel.top + BASLIK_H }, 0xff2a2014);
	YaziCiz(FONT_BASLIK, m_szBaslik, (m_rcPanel.left + m_rcPanel.right) / 2, m_rcPanel.top + 7, C_ALTIN, true);

	const bool bKapatUstu = Icinde(m_rcKapat, ptCur);
	Doldur(m_rcKapat, bKapatUstu ? 0xff6a3020 : 0xff3a2418);
	Cerceve(m_rcKapat, C_KENAR);
	YaziCiz(FONT_YAZI, "X", (m_rcKapat.left + m_rcKapat.right) / 2, m_rcKapat.top + 4, C_BEYAZ, true);

	int y = m_iMetinY;
	for (const std::string& s : m_Satirlar)
	{
		if (!s.empty())
			YaziCiz(FONT_YAZI, s, m_rcPanel.left + PAD, y, C_YAZI);
		y += METIN_SATIR;
	}

	// liste
	for (int k = 0; k < m_iGorunen; k++)
	{
		const int i = m_iKaydir + k;
		if (i >= static_cast<int>(m_Liste.size()))
			break;
		const __Satir& s = m_Liste[i];
		const RECT rc    = { m_rcListe.left, m_rcListe.top + k * SATIR_H, m_rcListe.right,
			   m_rcListe.top + (k + 1) * SATIR_H - 2 };
		const bool bUstu = s.dwId != 0 && Icinde(rc, ptCur);
		Doldur(rc, bUstu ? C_SATIRU : C_SATIR);

		int tx = rc.left + 8;
		if (!s.szIkon.empty())
		{
			CN3Texture* p = Ikon(s.szIkon);
			if (p != nullptr && p->Get() != nullptr)
			{
				constexpr float UV = 45.0f / 64.0f;
				Dortgen(p->Get(), static_cast<float>(rc.left + 2), static_cast<float>(rc.top + 1),
					static_cast<float>(rc.left + 30), static_cast<float>(rc.top + 29), 0, 0, UV, UV, 0xffffffff);
			}
			tx = rc.left + 36;
		}

		std::string szYazi = s.szAd;
		if (!s.szYazi.empty())
			szYazi += szYazi.empty() ? s.szYazi : "   " + s.szYazi;
		YaziCiz(FONT_YAZI, szYazi, tx, rc.top + 9, bUstu ? C_BEYAZ : s.crRenk);
	}

	if (m_rcYukari.right > m_rcYukari.left)
	{
		const bool bY = m_iKaydir > 0;
		const bool bA = m_iKaydir + EN_COK_SATIR < static_cast<int>(m_Liste.size());
		Doldur(m_rcYukari, bY ? 0xff4a3c24 : 0xff302c28);
		Cerceve(m_rcYukari, C_KENAR);
		YaziCiz(FONT_YAZI, "^", (m_rcYukari.left + m_rcYukari.right) / 2, m_rcYukari.top + 8, bY ? C_ALTIN : C_SOLUK, true);
		Doldur(m_rcAsagi, bA ? 0xff4a3c24 : 0xff302c28);
		Cerceve(m_rcAsagi, C_KENAR);
		YaziCiz(FONT_YAZI, "v", (m_rcAsagi.left + m_rcAsagi.right) / 2, m_rcAsagi.top + 8, bA ? C_ALTIN : C_SOLUK, true);
	}

	// yazi kutusu
	if (m_iGiris != 0)
	{
		YaziCiz(FONT_YAZI, m_szIpucu, m_rcGiris.left, m_rcGiris.top - METIN_SATIR, C_SOLUK);
		Doldur(m_rcGiris, 0xff0c0a08);
		Cerceve(m_rcGiris, C_KENAR);
		const bool bImlec = static_cast<int>(CN3Base::TimeGet() * 2.0f) % 2 == 0;
		std::string sz    = m_szGirdi + (bImlec ? "_" : " ");
		YaziCiz(FONT_YAZI, sz, m_rcGiris.left + 6, m_rcGiris.top + 6, C_BEYAZ);
	}

	// dugmeler
	for (const __Dugme& d : m_Dugmeler)
	{
		const bool bUstu = Icinde(d.rc, ptCur);
		Doldur(d.rc, bUstu ? 0xff6a5430 : 0xff4a3c24);
		Cerceve(d.rc, C_KENAR);
		const SIZE t = YaziBoyu(FONT_YAZI, d.szEtiket);
		YaziCiz(FONT_YAZI, d.szEtiket, (d.rc.left + d.rc.right) / 2, (d.rc.top + d.rc.bottom - t.cy) / 2,
			bUstu ? C_BEYAZ : C_ALTIN, true);
	}
}

void CMykoPencere::RenderBilgi()
{
	if (m_szBilgi.empty() || CN3Base::s_lpD3DDev == nullptr)
		return;

	const int W   = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const SIZE sz = YaziBoyu(FONT_BASLIK, m_szBilgi);
	const RECT rc = { W / 2 - sz.cx / 2 - 12, 56, W / 2 + sz.cx / 2 + 12, 56 + sz.cy + 10 };
	Doldur(rc, 0xa0000000);
	Cerceve(rc, m_crBilgi);
	YaziCiz(FONT_BASLIK, m_szBilgi, W / 2, rc.top + 5, m_crBilgi, true);
}
