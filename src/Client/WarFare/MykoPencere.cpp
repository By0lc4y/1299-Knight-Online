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
#include "UIQuestMenu.h"
#include "UIManager.h"
#include "ClientResourceFormatter.h"
#include "text_resources.h"

#include <N3Base/DFont.h>
#include <N3Base/N3Base.h>
#include <N3Base/N3Chr.h>
#include <N3Base/N3Texture.h>
#include <N3Base/N3UIDef.h>
#include <N3Base/N3UIArea.h>
#include <N3Base/N3UIButton.h>
#include <N3Base/N3UIImage.h>
#include <N3Base/N3UIString.h>
#include <shared/Ini.h>
#include <shared/packets.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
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
	P_SIMGE   = 7,
	P_SECIM   = 8, // u16 npc, str2 baslik, u8 n, n x str2 : NPC konusma menusu (Priest Minerva'daki gibi)
	P_DUKKAN  = 9  // u8 tur: 1 pelerin magazasi, 2 simge kaydi (orijinal arayuz dosyalari)
};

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

} // namespace

int MykoPelerinNo(int iKnightsID)
{
	if (iKnightsID <= 0)
		return 0;
	auto it = s_Pelerinler.find(iKnightsID);
	return it != s_Pelerinler.end() ? it->second : 0;
}

// ---- orijinal pelerin dosyalari (Item\cloak*) ----
// Orijinal 1299 client'indaki gibi (Data\Cloak.tbl):
//   model: Item\cloak_<irk>.n3cplug (001..004 Karus, 011..013 El Morad) -> Item\cloak_<...>.n3mesh, kemik 13
//   renk:  Item\cloak_c_<renk>.dxt (01 siyah, 02 acik mavi, 03 kirmizi, 04 mor, 05 yesil, 06 sari, 07 mavi,
//          08 turuncu, 09 acik yesil), baslangic pelerini Item\cloak_basic.dxt
//   desen: Item\cloak_M_<desen>.dxt (01..05), rengin ustune saydamligiyla basilir
// Pelerin kodu (sunucu ile ayni): desen * 100 + renk, 999 = baslangic pelerini.
namespace
{
constexpr int PELERIN_BASLANGIC = 999;

struct __PelerinModel
{
	bool bHazir = false;
	int iJoint  = -1;
	__Matrix44 mtx;
	__Material mtl {};
	std::vector<__VertexT1> vtx;
	std::vector<uint16_t> idx;
};

std::map<int, __PelerinModel> s_PelerinModelleri; // irk -> model
std::map<int, CN3Texture*> s_PelerinDokulari;     // kod -> desenli doku (kendimiz birlestirdik)
std::set<std::string> s_PelerinEksikler;

void PelerinEksik(const std::string& szDosya)
{
	if (!s_PelerinEksikler.insert(szDosya).second)
		return;
	CLogWriter::Write("Myko pelerin: dosya bulunamadi: " + szDosya);
	if (CGameProcedure::s_pProcMain != nullptr)
		CGameProcedure::s_pProcMain->MsgOutput("Pelerin dosyasi bulunamadi: " + szDosya, 0xffff8080);
}

bool DosyaOku(const std::string& szGoreli, std::vector<uint8_t>& b)
{
	b.clear();
	FILE* fp = nullptr;
	if (fopen_s(&fp, (CN3Base::PathGet() + szGoreli).c_str(), "rb") != 0 || fp == nullptr)
		return false;
	fseek(fp, 0, SEEK_END);
	const long n = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (n > 0 && n < 4 * 1024 * 1024)
	{
		b.resize(static_cast<size_t>(n));
		if (fread(b.data(), 1, b.size(), fp) != b.size())
			b.clear();
	}
	fclose(fp);
	return !b.empty();
}

template <typename T>
bool Oku(const std::vector<uint8_t>& b, size_t& o, T& v)
{
	if (o + sizeof(T) > b.size())
		return false;
	memcpy(&v, b.data() + o, sizeof(T));
	o += sizeof(T);
	return true;
}

bool YaziOku(const std::vector<uint8_t>& b, size_t& o, std::string& s)
{
	int32_t n = 0;
	if (!Oku(b, o, n) || n < 0 || n > 512 || o + static_cast<size_t>(n) > b.size())
		return false;
	s.assign(reinterpret_cast<const char*>(b.data() + o), static_cast<size_t>(n));
	o += static_cast<size_t>(n);
	return true;
}

const __PelerinModel* PelerinModeli(int iIrk)
{
	__PelerinModel& m = s_PelerinModelleri[iIrk];
	if (m.bHazir)
		return m.vtx.empty() ? nullptr : &m;
	m.bHazir = true;

	// n3cplug: ad, tip, kemik, konum, donus, olcek, malzeme, mesh adi, doku adi
	const std::string szPlug = fmt::format("Item\\cloak_{:03}.n3cplug", iIrk);
	std::vector<uint8_t> b;
	if (!DosyaOku(szPlug, b))
	{
		PelerinEksik(szPlug);
		return nullptr;
	}
	size_t o = 0;
	std::string szAd, szMesh, szDoku;
	int32_t iTip = 0, iJoint = 0;
	__Vector3 vPos, vScale;
	__Matrix44 mtxRot;
	if (!YaziOku(b, o, szAd) || !Oku(b, o, iTip) || !Oku(b, o, iJoint) || !Oku(b, o, vPos) || !Oku(b, o, mtxRot)
		|| !Oku(b, o, vScale) || !Oku(b, o, m.mtl) || !YaziOku(b, o, szMesh))
	{
		CLogWriter::Write("Myko pelerin: okunamadi: " + szPlug);
		return nullptr;
	}
	m.iJoint = iJoint;
	m.mtx.Scale(vScale);
	m.mtx *= mtxRot;
	m.mtx.PosSet(vPos * vScale);

	// n3mesh: u32 nokta, nokta x __VertexT1, u32 indeks, indeks x u16
	std::vector<uint8_t> bm;
	if (!DosyaOku(szMesh, bm))
	{
		PelerinEksik(szMesh);
		return nullptr;
	}
	size_t om   = 0;
	int32_t nVC = 0, nIC = 0;
	if (!Oku(bm, om, nVC) || nVC <= 0 || nVC > 65535 || om + nVC * sizeof(__VertexT1) > bm.size())
		return nullptr;
	m.vtx.resize(static_cast<size_t>(nVC));
	memcpy(m.vtx.data(), bm.data() + om, nVC * sizeof(__VertexT1));
	om += nVC * sizeof(__VertexT1);
	if (!Oku(bm, om, nIC) || nIC <= 0 || nIC % 3 != 0 || om + nIC * 2 > bm.size())
	{
		m.vtx.clear();
		return nullptr;
	}
	m.idx.resize(static_cast<size_t>(nIC));
	memcpy(m.idx.data(), bm.data() + om, nIC * 2);
	for (uint16_t i : m.idx)
	{
		if (i >= nVC)
		{
			m.vtx.clear();
			return nullptr;
		}
	}
	CLogWriter::Write(fmt::format("Myko pelerin: {} -> {} ({} nokta, kemik {})", szPlug, szMesh, nVC, iJoint));
	return &m;
}

bool DosyaVar(const std::string& szGoreli)
{
	const DWORD a = GetFileAttributesA((CN3Base::PathGet() + szGoreli).c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

CN3Texture* TexAl(const std::string& sz)
{
	if (!DosyaVar(sz))
	{
		PelerinEksik(sz);
		return nullptr;
	}
	return CN3Base::s_MngTex.Get(sz, true, CN3Base::s_Options.iTexLOD_Chr);
}

// renk dokusu + desen (saydamligiyla) -> tek doku
LPDIRECT3DTEXTURE9 PelerinDokusu(int iKod)
{
	if (iKod == PELERIN_BASLANGIC)
	{
		CN3Texture* t = TexAl("Item\\cloak_basic.dxt");
		return t != nullptr ? t->Get() : nullptr;
	}
	const int iRenk  = iKod % 100;
	const int iDesen = iKod / 100;
	CN3Texture* pRenk = TexAl(fmt::format("Item\\cloak_c_{:02}.dxt", iRenk));
	if (pRenk == nullptr || pRenk->Get() == nullptr)
		return nullptr;
	if (iDesen <= 0)
		return pRenk->Get();

	if (auto it = s_PelerinDokulari.find(iKod); it != s_PelerinDokulari.end())
		return it->second != nullptr ? it->second->Get() : pRenk->Get();
	s_PelerinDokulari[iKod] = nullptr;

	CN3Texture* pDesen = TexAl(fmt::format("Item\\cloak_M_{:02}.dxt", iDesen));
	if (pDesen == nullptr || pDesen->Get() == nullptr)
		return pRenk->Get();

	D3DSURFACE_DESC sd {};
	pRenk->Get()->GetLevelDesc(0, &sd);
	auto* pYeni = new CN3Texture();
	if (!pYeni->Create(static_cast<int>(sd.Width), static_cast<int>(sd.Height), D3DFMT_A8R8G8B8, FALSE) || pYeni->Get() == nullptr)
	{
		delete pYeni;
		return pRenk->Get();
	}

	// deseni de ayni boyda A8R8G8B8 yuzeye cevir
	LPDIRECT3DSURFACE9 pDst = nullptr, pSrc = nullptr, pDesenYuzey = nullptr, pDesenSrc = nullptr;
	pYeni->Get()->GetSurfaceLevel(0, &pDst);
	pRenk->Get()->GetSurfaceLevel(0, &pSrc);
	pDesen->Get()->GetSurfaceLevel(0, &pDesenSrc);
	D3DSURFACE_DESC dd {};
	pYeni->Get()->GetLevelDesc(0, &dd);
	CN3Base::s_lpD3DDev->CreateOffscreenPlainSurface(dd.Width, dd.Height, D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH, &pDesenYuzey, nullptr);
	bool bTamam = pDst != nullptr && pSrc != nullptr && pDesenSrc != nullptr && pDesenYuzey != nullptr
				  && SUCCEEDED(D3DXLoadSurfaceFromSurface(pDst, nullptr, nullptr, pSrc, nullptr, nullptr, D3DX_FILTER_TRIANGLE, 0))
				  && SUCCEEDED(D3DXLoadSurfaceFromSurface(pDesenYuzey, nullptr, nullptr, pDesenSrc, nullptr, nullptr, D3DX_FILTER_TRIANGLE, 0));
	if (bTamam)
	{
		D3DLOCKED_RECT l1 {}, l2 {};
		if (SUCCEEDED(pDst->LockRect(&l1, nullptr, 0)))
		{
			if (SUCCEEDED(pDesenYuzey->LockRect(&l2, nullptr, D3DLOCK_READONLY)))
			{
				for (UINT y = 0; y < dd.Height; y++)
				{
					auto* a = reinterpret_cast<DWORD*>(static_cast<uint8_t*>(l1.pBits) + y * l1.Pitch);
					auto* d = reinterpret_cast<const DWORD*>(static_cast<const uint8_t*>(l2.pBits) + y * l2.Pitch);
					for (UINT x = 0; x < dd.Width; x++)
					{
						const DWORD al = d[x] >> 24;
						if (al == 0)
							continue;
						DWORD c = 0;
						for (int k = 0; k < 24; k += 8)
						{
							const DWORD ca = (a[x] >> k) & 0xff, cd = (d[x] >> k) & 0xff;
							c |= ((ca * (255 - al) + cd * al) / 255) << k;
						}
						a[x] = (a[x] & 0xff000000) | c;
					}
				}
				pDesenYuzey->UnlockRect();
			}
			else
				bTamam = false;
			pDst->UnlockRect();
		}
		else
			bTamam = false;
	}
	for (auto* sfc : { pDst, pSrc, pDesenYuzey, pDesenSrc })
		if (sfc != nullptr)
			sfc->Release();
	if (!bTamam)
	{
		delete pYeni;
		return pRenk->Get();
	}
	s_PelerinDokulari[iKod] = pYeni;
	return pYeni->Get();
}
} // namespace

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

namespace
{
// orijinal ekran: oyun klasorunde Symbol\Symbol.bmp (eski: simge.bmp)
bool SimgeDosyaOku(std::vector<uint16_t>& v, std::string& szHata)
{
	if (BmpOku(CN3Base::PathGet() + "Symbol\\Symbol.bmp", v, szHata))
		return true;
	std::string szHata2;
	if (BmpOku(CN3Base::PathGet() + "simge.bmp", v, szHata2))
		return true;
	return false;
}

void SimgeGonder(const std::vector<uint16_t>& v)
{
	if (CGameProcedure::s_pSocket == nullptr || v.size() != SIMGE_KENAR * SIMGE_KENAR)
		return;
	std::vector<uint8_t> buf(16 + v.size() * 2, 0);
	int i = 0;
	CAPISocket::MP_AddByte(buf.data(), i, WIZ_MYKO_PENCERE);
	CAPISocket::MP_AddByte(buf.data(), i, 2); // SIMGE
	CAPISocket::MP_AddShort(buf.data(), i, static_cast<int16_t>(SIMGE_KENAR));
	for (uint16_t px : v)
		CAPISocket::MP_AddShort(buf.data(), i, static_cast<int16_t>(px));
	CGameProcedure::s_pSocket->Send(buf.data(), i);
}
} // namespace

void MykoSimgeYolla()
{
	std::vector<uint16_t> v;
	std::string szHata;
	if (!SimgeDosyaOku(v, szHata))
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

void MykoPelerinCiz(int iIrk, int iKlan, int iKod, CN3Chr& chr, float fZaman, float fHiz, float fDonus)
{
	auto* d = CN3Base::s_lpD3DDev;
	if (d == nullptr || iKod <= 0)
		return;
	const __PelerinModel* m = PelerinModeli(iIrk);
	if (m == nullptr)
		return;
	const __Matrix44* pJoint = chr.MatrixGet(m->iJoint);
	if (pJoint == nullptr)
		return;
	LPDIRECT3DTEXTURE9 pTex = PelerinDokusu(iKod);
	if (pTex == nullptr)
		return;
	if (CN3Texture* pSimgeli = MykoSimgeliDoku(iKlan, iKod, pTex); pSimgeli != nullptr)
		pTex = pSimgeli->Get();

	__Matrix44 mtx = m->mtx;
	mtx *= *pJoint;
	mtx *= chr.m_Matrix;

	DWORD dwCull = 0, dwAlpha = 0, dwLight = 0;
	d->GetRenderState(D3DRS_CULLMODE, &dwCull);
	d->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlpha);
	d->GetRenderState(D3DRS_LIGHTING, &dwLight);
	d->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	d->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	d->SetRenderState(D3DRS_LIGHTING, TRUE);
	d->SetTransform(D3DTS_WORLD, mtx.toD3D());
	d->SetMaterial(&m->mtl);
	d->SetTexture(0, pTex);
	d->SetTexture(1, nullptr);
	d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	d->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	// Kumas dalgalanmasi (pelerinin kendi ekseninde: y asagi, -z sirttan disari). Ust iki sira omuzda sabit,
	// asagi indikce: kosarken geriye ve yukari kalkar, durunca hafifce salinir, donerken yana savrulur.
	static std::vector<__VertexT1> s_vtx;
	s_vtx = m->vtx;
	float fBoy = 0.0f;
	for (const auto& v : m->vtx)
		fBoy = std::max(fBoy, -v.y);
	if (fBoy < 0.1f)
		fBoy = 1.0f;
	// myko: hafif ve yavas hareket (titremesin): kosuda biraz geriye acilir, durunca cok hafif salinir
	const float fGeri   = 0.03f + 0.12f * fHiz;          // kosuda geriye acilma
	const float fKalk   = 0.05f * fHiz;                  // kosuda yukari kalkma
	const float fDalga  = 0.006f + 0.010f * fHiz;        // dalga genligi
	const float fFrekans = 1.0f + 0.8f * fHiz;
	const float fYan    = std::clamp(-fDonus * 0.02f, -0.06f, 0.06f);
	for (auto& v : s_vtx)
	{
		const float t  = std::clamp((-v.y - 0.06f * fBoy) / (0.94f * fBoy), 0.0f, 1.0f); // 0 omuz, 1 etek
		if (t <= 0.0f)
			continue;
		const float t2 = t * t;
		const float faz = fZaman * fFrekans - t * 3.2f + v.x * 4.0f;
		const float dalga = sinf(faz) * fDalga * fBoy * t;
		v.z -= (fGeri * t2 + fKalk * 0.3f * t2) * fBoy + dalga;
		v.y += fKalk * t2 * fBoy * 0.35f;
		v.x += fYan * t2 * fBoy;
	}

	d->SetFVF(FVF_VNT1);
	d->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, static_cast<UINT>(s_vtx.size()),
		static_cast<UINT>(m->idx.size() / 3), m->idx.data(), D3DFMT_INDEX16, s_vtx.data(), sizeof(__VertexT1));
	d->SetRenderState(D3DRS_CULLMODE, dwCull);
	d->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlpha);
	d->SetRenderState(D3DRS_LIGHTING, dwLight);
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
	for (auto& [_, p] : s_PelerinDokulari)
		delete p;
	s_PelerinDokulari.clear();
	MykoSimgeDokulariniSil();
}

void CMykoPencere::Release()
{
	delete m_pUIPelerin;
	m_pUIPelerin = nullptr;
	delete m_pUISimge;
	m_pUISimge = nullptr;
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
				if (iKlan > 0 && iPelerin > 0 && iPelerin < 1000)
					s_Pelerinler[iKlan] = iPelerin;
			}
			break;
		}

		case P_SECIM:
		{
			const int iNpc          = pkt.read<int16_t>();
			const std::string szBas = oku2();
			const int n             = pkt.read<uint8_t>();
			std::vector<std::string> menus;
			for (int i = 0; i < n && i < 10; i++)
				menus.push_back(oku2());
			if (CGameProcedure::s_pProcMain != nullptr && CGameProcedure::s_pProcMain->m_pUIQuestMenu != nullptr)
				CGameProcedure::s_pProcMain->m_pUIQuestMenu->OpenText(iNpc, szBas, menus);
			break;
		}

		case P_DUKKAN:
		{
			const int iTur = pkt.read<uint8_t>();
			if (iTur == 1)
			{
				if (m_pUIPelerin == nullptr)
					m_pUIPelerin = new CUIMykoPelerinDukkan();
				if (m_pUIPelerin->Yukle())
					m_pUIPelerin->Ac(pkt);
			}
			else if (iTur == 2)
			{
				if (m_pUISimge == nullptr)
					m_pUISimge = new CUIMykoSimge();
				if (m_pUISimge->Yukle())
					m_pUISimge->Ac(pkt);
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

// =============================================================================================
// Orijinal 1299 arayuz dosyalariyla Sarvice [Cape Merchant] pencereleri
// =============================================================================================
namespace
{
const char* const UIF_PELERIN   = "UI_us\\co_KnightsMantleShop_us.uif";
const char* const UIF_SIMGE     = "UI_us\\co_knights_crest_us.uif";
const char* const UIF_SIMGE_CHR = "UI_us\\co_knights_crest_chr_us.uif";

enum : uint8_t
{
	C_PELERIN_AL = 3,
	C_ANAHTAR_AL = 4
};

std::string ParaYaz(uint32_t v)
{
	std::string s = std::to_string(v);
	for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3)
		s.insert(static_cast<size_t>(i), ",");
	return s;
}

// arayuz yazilari mob isimlerindeki yazi tipiyle (oyunun geri kalani gibi)
struct UifYaziTipi
{
	UifYaziTipi()
	{
		CN3UIString::s_szMykoFont = fmt::format_text_resource(IDS_FONT_ID);
	}
	~UifYaziTipi()
	{
		CN3UIString::s_szMykoFont.clear();
	}
	UifYaziTipi(const UifYaziTipi&)            = delete;
	UifYaziTipi& operator=(const UifYaziTipi&) = delete;
};

bool UifVar(const std::string& sz)
{
	if (DosyaVar(sz))
		return true;
	ChatYaz("Arayuz dosyasi bulunamadi: " + sz, 0xffff8080);
	return false;
}

CN3UIString* YaziBul(CN3UIBase* pUI, const std::string& szYazi)
{
	for (CN3UIBase* p : pUI->GetChildren())
	{
		if (p != nullptr && p->UIType() == UI_TYPE_STRING && static_cast<CN3UIString*>(p)->GetString() == szYazi)
			return static_cast<CN3UIString*>(p);
	}
	return nullptr;
}

void Yerlestir(CN3UIBase* p, int l, int t, int r, int b)
{
	if (p == nullptr)
		return;
	RECT rc = { l, t, r, b };
	p->SetRegion(rc);
}

RECT Bolge(CN3UIBase* p)
{
	return p != nullptr ? p->GetRegion() : RECT {};
}

// 32x32 simge -> doku (alan icinde gostermek icin)
CN3Texture* s_pSimgeAlan = nullptr;

void SimgeAlanDokusu(const std::vector<uint16_t>& v)
{
	delete s_pSimgeAlan;
	s_pSimgeAlan = nullptr;
	if (v.size() != SIMGE_KENAR * SIMGE_KENAR || CN3Base::s_lpD3DDev == nullptr)
		return;
	auto* p = new CN3Texture();
	D3DLOCKED_RECT lr {};
	if (!p->Create(SIMGE_KENAR, SIMGE_KENAR, D3DFMT_A8R8G8B8, FALSE) || p->Get() == nullptr
		|| FAILED(p->Get()->LockRect(0, &lr, nullptr, 0)))
	{
		delete p;
		return;
	}
	for (int y = 0; y < SIMGE_KENAR; y++)
	{
		auto* satir = reinterpret_cast<DWORD*>(static_cast<uint8_t*>(lr.pBits) + y * lr.Pitch);
		for (int x = 0; x < SIMGE_KENAR; x++)
		{
			const uint16_t px = v[y * SIMGE_KENAR + x];
			if ((px & 0x8000) == 0)
			{
				satir[x] = 0;
				continue;
			}
			const DWORD r = ((px >> 10) & 31) * 255 / 31, g = ((px >> 5) & 31) * 255 / 31, bl = (px & 31) * 255 / 31;
			satir[x]      = 0xff000000 | (r << 16) | (g << 8) | bl;
		}
	}
	p->Get()->UnlockRect(0);
	s_pSimgeAlan = p;
}

void SimgeAlanCiz(CN3UIBase* pAlan)
{
	if (pAlan == nullptr || s_pSimgeAlan == nullptr || s_pSimgeAlan->Get() == nullptr)
		return;
	const RECT rc = pAlan->GetRegion();
	Dortgen(s_pSimgeAlan->Get(), static_cast<float>(rc.left), static_cast<float>(rc.top), static_cast<float>(rc.right),
		static_cast<float>(rc.bottom), 0, 0, 1, 1, 0xffffffff);
}

void OnizleCiz(CN3UIBase* pAlan, float fAci, int iKod, int iKlan)
{
	CPlayerMySelf* pMe = CGameBase::s_pPlayer;
	if (pAlan == nullptr || pMe == nullptr)
		return;
	pMe->m_fMykoOnizleAci     = fAci;
	pMe->m_iMykoOnizlePelerin = iKod;
	pMe->m_iMykoOnizleKlan    = iKlan;
	pMe->InventoryChrRender(pAlan->GetRegion());
	pMe->m_fMykoOnizleAci     = 18.0f;
	pMe->m_iMykoOnizlePelerin = 0;
	pMe->m_iMykoOnizleKlan    = 0;
}

void Gonder(uint8_t sub, int16_t deger, bool bDeger)
{
	if (CGameProcedure::s_pSocket == nullptr)
		return;
	uint8_t buf[8] {};
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_MYKO_PENCERE);
	CAPISocket::MP_AddByte(buf, i, sub);
	if (bDeger)
		CAPISocket::MP_AddShort(buf, i, deger);
	CGameProcedure::s_pSocket->Send(buf, i);
}

bool BasiliMi(CN3UIBase* p)
{
	return p != nullptr && p->IsVisible() && p->GetState() == UI_STATE_BUTTON_DOWN;
}
} // namespace

// ---- pelerin magazasi ----

bool CUIMykoPelerinDukkan::Yukle()
{
	if (m_bYuklendi)
		return true;
	if (!UifVar(UIF_PELERIN))
		return false;

	{
		UifYaziTipi yazi;
		Init(CGameProcedure::s_pUIMgr);
		if (!LoadFromFile(UIF_PELERIN))
			return false;
	}

	for (int i = 0; i < 6; i++)
	{
		m_pImgRenk[i]  = GetChildByID<CN3UIImage>(fmt::format("img_color{}", i));
		m_pAlanRenk[i] = GetChildByID(fmt::format("area_color_{}", i));
	}
	for (int i = 0; i < 4; i++)
	{
		m_pImgZemin[i]  = GetChildByID<CN3UIImage>(fmt::format("img_backcolor{}", i));
		m_pImgDesen[i]  = GetChildByID<CN3UIImage>(fmt::format("img_pattern{}", i));
		m_pAlanDesen[i] = GetChildByID(fmt::format("area_pattern_{}", i));
	}
	m_pAlanKarakter  = GetChildByID("area_char");
	m_pTxtPara       = GetChildByID<CN3UIString>("text_money");
	m_pTxtEsya       = GetChildByID<CN3UIString>("text_item");
	m_pTxtGrade      = GetChildByID<CN3UIString>("text_grade");
	m_pTxtRenkSayfa  = GetChildByID<CN3UIString>("text_colorpage");
	m_pTxtDesenSayfa = GetChildByID<CN3UIString>("text_patternpage");
	m_pBtnAl         = GetChildByID("btn_purchase");
	m_pBtnIptal      = GetChildByID("btn_cancel");
	m_pBtnSol        = GetChildByID("btn_left");
	m_pBtnSag        = GetChildByID("btn_right");
	m_pBtnRenkGeri   = GetChildByID("btn_colordown");
	m_pBtnRenkIleri  = GetChildByID("btn_colorup");
	m_pBtnDesenGeri  = GetChildByID("btn_patterndown");
	m_pBtnDesenIleri = GetChildByID("btn_patternup");

	// Alttaki 3 dugme: Buy / Cancel / Ticket Exchange. Ucuncu dugme ayni dosyanin Cancel dugmesinden kopyalanir
	// (ayni resim), uc dugme pencerenin altina esit dagitilir.
	CN3UIString* pYaziAl    = YaziBul(this, "Buy");
	CN3UIString* pYaziIptal = YaziBul(this, "Cancel");
	{
		UifYaziTipi yazi;
		auto* pKopya = new CN3UIBase();
		if (pKopya->LoadFromFile(UIF_PELERIN))
		{
			CN3UIBase* pBtn     = pKopya->GetChildByID("btn_cancel");
			CN3UIString* pYazi  = YaziBul(pKopya, "Cancel");
			if (pBtn != nullptr && pYazi != nullptr)
			{
				pBtn->SetParent(this);
				pBtn->SetID("btn_ticket");
				pYazi->SetParent(this);
				pYazi->SetString("Ticket Exchange");
				m_pBtnBilet = pBtn;

				const RECT rb   = Bolge(m_pBtnAl);
				const int t     = rb.top, b = rb.bottom;
				const int w     = 105, gap = 13;
				const int x0    = (Bolge(this).right - Bolge(this).left - (3 * w + 2 * gap)) / 2;
				const int dy    = Bolge(pYaziAl).top - t;
				const int dh    = Bolge(pYaziAl).bottom - Bolge(pYaziAl).top;
				CN3UIBase* btn[3]  = { m_pBtnAl, m_pBtnIptal, pBtn };
				CN3UIBase* yaz[3]  = { pYaziAl, pYaziIptal, pYazi };
				for (int i = 0; i < 3; i++)
				{
					const int l = x0 + i * (w + gap);
					Yerlestir(btn[i], l, t, l + w, b);
					Yerlestir(yaz[i], l, t + dy, l + w, t + dy + dh);
				}
			}
		}
		delete pKopya;
	}

	// Myko: arka plan resminde eski 2 dugmenin yuvalari var; 3 dugme yayilinca arkada gorunuyordu.
	// Dugme sirasinin arkasi seffaf: arka plan dugme bandinin ustu + alt kenar + sol / sag kenar olarak cizilir.
	if (m_pBtnAl != nullptr)
	{
		auto ArkaPlanBul = [](CN3UIBase* pUI) -> CN3UIImage*
		{
			const RECT rp = pUI->GetRegion();
			for (CN3UIBase* p : pUI->GetChildren())
			{
				if (p == nullptr || p->UIType() != UI_TYPE_IMAGE || !p->m_szID.empty())
					continue;
				const RECT r = p->GetRegion();
				if (r.right - r.left >= (rp.right - rp.left) - 4 && r.bottom - r.top >= (rp.bottom - rp.top) - 4)
					return static_cast<CN3UIImage*>(p);
			}
			return nullptr;
		};

		CN3UIImage* pArka = ArkaPlanBul(this);
		if (pArka != nullptr)
		{
			const RECT ra          = pArka->GetRegion();
			const __FLOAT_RECT uv  = *pArka->GetUVRect();
			const RECT rb          = Bolge(m_pBtnAl);
			const int iBantUst     = rb.top - 2;
			const int iBantAlt     = rb.bottom + 2;
			constexpr int KENAR    = 7;
			const float fW         = static_cast<float>(ra.right - ra.left);
			const float fH         = static_cast<float>(ra.bottom - ra.top);

			auto Parca = [&](CN3UIImage* pImg, int l, int t, int r, int b)
			{
				if (pImg == nullptr || r <= l || b <= t)
					return;
				RECT rc = { l, t, r, b };
				pImg->SetRegion(rc);
				pImg->SetUVRect(uv.left + (uv.right - uv.left) * (l - ra.left) / fW,
					uv.top + (uv.bottom - uv.top) * (t - ra.top) / fH,
					uv.left + (uv.right - uv.left) * (r - ra.left) / fW,
					uv.top + (uv.bottom - uv.top) * (b - ra.top) / fH);
			};

			// ust kisim: mevcut arka plan resmi kisaltilir
			Parca(pArka, ra.left, ra.top, ra.right, iBantUst);

			// alt kenar, sol ve sag kenar: ayni dosyadan arka plan resmi kopyalanir
			struct ParcaTanim
			{
				int l, t, r, b;
			};
			const ParcaTanim parcalar[3] = {
				{ ra.left, iBantAlt, ra.right, ra.bottom },
				{ ra.left, iBantUst, ra.left + KENAR, iBantAlt },
				{ ra.right - KENAR, iBantUst, ra.right, iBantAlt },
			};
			for (const ParcaTanim& pt : parcalar)
			{
				UifYaziTipi yazi;
				auto* pKopya = new CN3UIBase();
				if (pKopya->LoadFromFile(UIF_PELERIN))
				{
					CN3UIImage* pImg = ArkaPlanBul(pKopya);
					if (pImg != nullptr)
					{
						pImg->SetParent(this);
						Parca(pImg, pt.l, pt.t, pt.r, pt.b);
					}
				}
				delete pKopya;
			}
		}
	}

	SetPosCenter();
	SetVisibleWithNoSound(false);
	SetStyle(UISTYLE_USER_MOVE_HIDE);
	m_bYuklendi = true;
	return true;
}

void CUIMykoPelerinDukkan::Ac(Packet& pkt)
{
	auto oku2 = [&pkt]() -> std::string
	{
		std::string s;
		const int iLen = pkt.read<int16_t>();
		if (iLen > 0 && iLen < 200)
			pkt.readString(s, iLen);
		return s;
	};

	m_iGrade         = pkt.read<uint8_t>();
	m_iGerekenGrade  = pkt.read<uint8_t>();
	m_bLider         = pkt.read<uint8_t>() != 0;
	m_bAnahtar       = pkt.read<uint8_t>() != 0;
	m_iMevcut        = pkt.read<int16_t>();
	m_dwAnahtarFiyat = pkt.read<uint32_t>();
	m_dwAnahtarEsya  = pkt.read<uint32_t>();
	m_Renkler.clear();
	const int n = pkt.read<uint8_t>();
	for (int i = 0; i < n && i < 20; i++)
	{
		__Renk r;
		r.iRenk     = pkt.read<uint8_t>();
		r.szAd      = oku2();
		r.dwDuz     = pkt.read<uint32_t>();
		r.dwDesenli = pkt.read<uint32_t>();
		m_Renkler.push_back(r);
	}
	m_iDesenSayisi = std::clamp(static_cast<int>(pkt.read<uint8_t>()), 0, 5);

	const bool bIlk = !IsVisible();
	if (bIlk)
	{
		// mevcut pelerin seciliyle acilir
		m_iSecRenk  = 0;
		m_iSecDesen = 0;
		for (size_t i = 0; i < m_Renkler.size(); i++)
		{
			if (m_iMevcut > 0 && m_iMevcut != 999 && m_Renkler[i].iRenk == m_iMevcut % 100)
			{
				m_iSecRenk  = static_cast<int>(i);
				m_iSecDesen = m_iMevcut / 100;
			}
		}
		if (m_iSecDesen == 0 && !m_Renkler.empty() && m_Renkler[m_iSecRenk].dwDuz == 0)
			m_iSecDesen = 1; // siyah sadece desenli satilir
		m_iRenkSayfa  = m_iSecRenk / 6;
		m_iDesenSayfa = m_iSecDesen / 4;
		m_fAci        = 198.0f;
	}
	Guncelle();
	if (bIlk)
	{
		SetPosCenter();
		SetVisible(true);
	}
}

uint32_t CUIMykoPelerinDukkan::Fiyat(int iKod) const
{
	for (const __Renk& r : m_Renkler)
	{
		if (r.iRenk == iKod % 100)
			return iKod >= 100 ? r.dwDesenli : r.dwDuz;
	}
	return 0;
}

int CUIMykoPelerinDukkan::SeciliKod() const
{
	if (m_iSecRenk < 0 || m_iSecRenk >= static_cast<int>(m_Renkler.size()))
		return 0;
	return m_iSecDesen * 100 + m_Renkler[m_iSecRenk].iRenk;
}

void CUIMykoPelerinDukkan::Guncelle()
{
	const int iRenkSayfaSay  = std::max(1, (static_cast<int>(m_Renkler.size()) + 5) / 6);
	const int iDesenSayfaSay = std::max(1, (m_iDesenSayisi + 1 + 3) / 4);
	m_iRenkSayfa             = std::clamp(m_iRenkSayfa, 0, iRenkSayfaSay - 1);
	m_iDesenSayfa            = std::clamp(m_iDesenSayfa, 0, iDesenSayfaSay - 1);

	for (int i = 0; i < 6; i++)
	{
		const int idx  = m_iRenkSayfa * 6 + i;
		const bool bVar = idx < static_cast<int>(m_Renkler.size());
		if (m_pImgRenk[i] != nullptr)
		{
			if (bVar)
				m_pImgRenk[i]->SetTex(fmt::format("item\\cloak_c_{:02}.dxt", m_Renkler[idx].iRenk));
			m_pImgRenk[i]->SetVisible(bVar);
		}
		if (m_pAlanRenk[i] != nullptr)
			m_pAlanRenk[i]->SetVisible(bVar);
	}

	const int iRenk = (m_iSecRenk >= 0 && m_iSecRenk < static_cast<int>(m_Renkler.size())) ? m_Renkler[m_iSecRenk].iRenk : 1;
	for (int i = 0; i < 4; i++)
	{
		const int iDesen = m_iDesenSayfa * 4 + i; // 0 = desensiz
		const bool bVar  = iDesen <= m_iDesenSayisi;
		if (m_pImgZemin[i] != nullptr)
		{
			if (bVar)
				m_pImgZemin[i]->SetTex(fmt::format("item\\cloak_c_{:02}.dxt", iRenk));
			m_pImgZemin[i]->SetVisible(bVar);
		}
		if (m_pImgDesen[i] != nullptr)
		{
			if (bVar && iDesen > 0)
				m_pImgDesen[i]->SetTex(fmt::format("item\\cloak_m_{:02}.dxt", iDesen));
			m_pImgDesen[i]->SetVisible(bVar && iDesen > 0);
		}
		if (m_pAlanDesen[i] != nullptr)
			m_pAlanDesen[i]->SetVisible(bVar);
	}
	if (m_pTxtRenkSayfa != nullptr)
		m_pTxtRenkSayfa->SetString(std::to_string(m_iRenkSayfa + 1));
	if (m_pTxtDesenSayfa != nullptr)
		m_pTxtDesenSayfa->SetString(std::to_string(m_iDesenSayfa + 1));

	constexpr D3DCOLOR C_TAMAM = 0xff80ff80, C_EKSIK = 0xffff8080;
	const int iKod      = SeciliKod();
	const uint32_t dwFiyat = Fiyat(iKod);
	const bool bParaVar = CGameBase::s_pPlayer != nullptr && CGameBase::s_pPlayer->m_InfoExt.iGold >= static_cast<int64_t>(dwFiyat);
	if (m_pTxtPara != nullptr)
	{
		std::string sz;
		if (iKod == m_iMevcut)
			sz = "Your clan already has this cape.";
		else if (dwFiyat == 0)
			sz = "This cape is not for sale.";
		else
			sz = fmt::format("Price: {} Coins", ParaYaz(dwFiyat));
		m_pTxtPara->SetString(sz);
		m_pTxtPara->SetColor(dwFiyat > 0 && bParaVar && iKod != m_iMevcut ? C_TAMAM : C_EKSIK);
	}
	if (m_pTxtEsya != nullptr)
	{
		if (m_bAnahtar)
			m_pTxtEsya->SetString("Cape key: exchanged");
		else
			m_pTxtEsya->SetString(fmt::format("Cape key needed: Brain of Centaur + {} Coins (Ticket Exchange)",
				ParaYaz(m_dwAnahtarFiyat)));
		m_pTxtEsya->SetColor(m_bAnahtar ? C_TAMAM : C_EKSIK);
	}
	if (m_pTxtGrade != nullptr)
	{
		const bool bGrade = m_iGrade <= m_iGerekenGrade;
		std::string sz    = fmt::format("Clan grade {} (needs grade {} or higher)", m_iGrade, m_iGerekenGrade);
		if (!m_bLider)
			sz += " - only the clan leader can buy";
		m_pTxtGrade->SetString(sz);
		m_pTxtGrade->SetColor(bGrade && m_bLider ? C_TAMAM : C_EKSIK);
	}
}

bool CUIMykoPelerinDukkan::ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg)
{
	if (dwMsg != UIMSG_BUTTON_CLICK || pSender == nullptr)
		return true;

	if (pSender == m_pBtnIptal)
	{
		SetVisible(false);
		return true;
	}
	if (pSender == m_pBtnAl)
	{
		const int iKod = SeciliKod();
		if (iKod > 0)
			Gonder(C_PELERIN_AL, static_cast<int16_t>(iKod), true);
		return true;
	}
	if (pSender == m_pBtnBilet)
	{
		Gonder(C_ANAHTAR_AL, 0, false);
		return true;
	}
	if (pSender == m_pBtnSol)
		m_fAci -= 20.0f;
	else if (pSender == m_pBtnSag)
		m_fAci += 20.0f;
	else if (pSender == m_pBtnRenkGeri)
		m_iRenkSayfa--;
	else if (pSender == m_pBtnRenkIleri)
		m_iRenkSayfa++;
	else if (pSender == m_pBtnDesenGeri)
		m_iDesenSayfa--;
	else if (pSender == m_pBtnDesenIleri)
		m_iDesenSayfa++;
	else
	{
		for (int i = 0; i < 6; i++)
		{
			if (pSender == m_pAlanRenk[i])
			{
				const int idx = m_iRenkSayfa * 6 + i;
				if (idx < static_cast<int>(m_Renkler.size()))
				{
					m_iSecRenk = idx;
					if (m_iSecDesen == 0 && m_Renkler[idx].dwDuz == 0)
						m_iSecDesen = 1;
				}
			}
		}
		for (int i = 0; i < 4; i++)
		{
			if (pSender == m_pAlanDesen[i])
			{
				const int iDesen = m_iDesenSayfa * 4 + i;
				if (iDesen <= m_iDesenSayisi)
					m_iSecDesen = iDesen;
			}
		}
	}
	Guncelle();
	return true;
}

void CUIMykoPelerinDukkan::Tick()
{
	CN3UIBase::Tick();
	if (!IsVisible())
		return;
	// ok dugmesi basili tutulursa karakter donmeye devam eder
	if (BasiliMi(m_pBtnSol))
		m_fAci -= 90.0f * CN3Base::s_fSecPerFrm;
	if (BasiliMi(m_pBtnSag))
		m_fAci += 90.0f * CN3Base::s_fSecPerFrm;
	if (CGameBase::s_pPlayer != nullptr)
		CGameBase::s_pPlayer->InventoryChrTick();
}

void CUIMykoPelerinDukkan::Render()
{
	if (!IsVisible())
		return;
	CN3UIBase::Render();

	// secili renk / desen cercevesi
	constexpr D3DCOLOR C_SECILI = 0xffffe060;
	const int iRenkYer = m_iSecRenk - m_iRenkSayfa * 6;
	if (iRenkYer >= 0 && iRenkYer < 6 && m_pAlanRenk[iRenkYer] != nullptr)
		Cerceve(m_pAlanRenk[iRenkYer]->GetRegion(), C_SECILI);
	const int iDesenYer = m_iSecDesen - m_iDesenSayfa * 4;
	if (iDesenYer >= 0 && iDesenYer < 4 && m_pAlanDesen[iDesenYer] != nullptr)
		Cerceve(m_pAlanDesen[iDesenYer]->GetRegion(), C_SECILI);

	const int iKlan = CGameBase::s_pPlayer != nullptr ? CGameBase::s_pPlayer->m_InfoBase.iKnightsID : 0;
	OnizleCiz(m_pAlanKarakter, m_fAci, SeciliKod(), iKlan);
}

// ---- klan simgesi (Register Knights Symbol) ----

namespace
{
class CUIMykoSimgeChr : public CN3UIBase
{
public:
	CUIMykoSimge* m_pSahip = nullptr;

	bool ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg) override
	{
		return m_pSahip != nullptr ? m_pSahip->ReceiveMessage(pSender, dwMsg) : true;
	}

	void Render() override
	{
		if (!IsVisible())
			return;
		CN3UIBase::Render();
		if (m_pSahip != nullptr)
			m_pSahip->ChrCiz();
	}
};
} // namespace

CUIMykoSimge::~CUIMykoSimge()
{
	delete m_pChr;
	m_pChr = nullptr;
	delete s_pSimgeAlan;
	s_pSimgeAlan = nullptr;
}

bool CUIMykoSimge::Yukle()
{
	if (m_bYuklendi)
		return true;
	if (!UifVar(UIF_SIMGE) || !UifVar(UIF_SIMGE_CHR))
		return false;

	UifYaziTipi yazi;
	Init(CGameProcedure::s_pUIMgr);
	if (!LoadFromFile(UIF_SIMGE))
		return false;
	m_pAlanSimge = GetChildByID("area_crest");
	m_pBtnOnizle = GetChildByID("btn_ok");
	m_pBtnSonra  = GetChildByID("btn_cancel");
	SetPosCenter();
	SetVisibleWithNoSound(false);
	SetStyle(UISTYLE_USER_MOVE_HIDE);

	auto* pChr     = new CUIMykoSimgeChr();
	pChr->m_pSahip = this;
	pChr->Init(CGameProcedure::s_pUIMgr);
	if (!pChr->LoadFromFile(UIF_SIMGE_CHR))
	{
		delete pChr;
		return false;
	}
	m_pChr          = pChr;
	m_pChrAlanSimge = m_pChr->GetChildByID("area_crest");
	m_pChrAlan      = m_pChr->GetChildByID("area_chr");
	m_pChrBtnUygula = m_pChr->GetChildByID("btn_ok");
	m_pChrBtnIptal  = m_pChr->GetChildByID("btn_cancel");
	m_pChr->SetPosCenter();
	m_pChr->SetVisibleWithNoSound(false);
	m_pChr->SetStyle(UISTYLE_USER_MOVE_HIDE);
	m_bYuklendi = true;
	return true;
}

bool CUIMykoSimge::DosyaOku(bool bMesaj)
{
	std::string szHata;
	m_Simge.clear();
	m_bDosya = SimgeDosyaOku(m_Simge, szHata);
	if (!m_bDosya)
	{
		m_Simge.clear();
		if (bMesaj)
			ChatYaz("Symbol\\Symbol.bmp bulunamadi ya da okunamadi. Oyun klasorundeki Symbol klasorune 32x32 Symbol.bmp koyun.",
				0xffff8080);
	}
	SimgeAlanDokusu(m_Simge);
	// onizleme klani (-1): pelerinin uzerinde bu simge
	if (m_bDosya)
		s_Simgeler[-1] = m_Simge;
	else
		s_Simgeler.erase(-1);
	s_SimgeSurum[-1]++;
	return m_bDosya;
}

void CUIMykoSimge::Ac(Packet& pkt)
{
	const uint32_t dwFiyat = pkt.read<uint32_t>();
	/*const bool bVar =*/pkt.read<uint8_t>();
	if (CN3UIString* p = YaziBul(this, "5,000,000"); p != nullptr && dwFiyat != 5000000)
		p->SetString(ParaYaz(dwFiyat));
	DosyaOku(false);
	if (m_pChr != nullptr)
		m_pChr->SetVisible(false);
	SetPosCenter();
	SetVisible(true);
}

void CUIMykoSimge::Kapat()
{
	SetVisible(false);
	if (m_pChr != nullptr)
		m_pChr->SetVisible(false);
}

bool CUIMykoSimge::ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg)
{
	if (dwMsg != UIMSG_BUTTON_CLICK || pSender == nullptr)
		return true;

	if (pSender == m_pBtnSonra)
	{
		Kapat();
	}
	else if (pSender == m_pBtnOnizle)
	{
		// Preview: Symbol\Symbol.bmp yeniden okunur, karakter pelerin + simge ile gosterilir
		if (DosyaOku(true) && m_pChr != nullptr)
		{
			m_fAci = 198.0f;
			m_pChr->SetPosCenter();
			m_pChr->SetVisible(true);
		}
	}
	else if (pSender == m_pChrBtnUygula)
	{
		if (m_bDosya)
			SimgeGonder(m_Simge);
		Kapat();
	}
	else if (pSender == m_pChrBtnIptal)
	{
		if (m_pChr != nullptr)
			m_pChr->SetVisible(false);
	}
	return true;
}

void CUIMykoSimge::Tick()
{
	CN3UIBase::Tick();
	if (m_pChr != nullptr && m_pChr->IsVisible())
	{
		m_fAci += 30.0f * CN3Base::s_fSecPerFrm; // onizlemede karakter yavasca doner
		if (CGameBase::s_pPlayer != nullptr)
			CGameBase::s_pPlayer->InventoryChrTick();
	}
}

void CUIMykoSimge::Render()
{
	if (IsVisible())
	{
		CN3UIBase::Render();
		SimgeAlanCiz(m_pAlanSimge);
	}
}

void CUIMykoSimge::ChrCiz()
{
	if (m_pChr != nullptr && m_pChr->IsVisible())
	{
		const int iKlan = CGameBase::s_pPlayer != nullptr ? CGameBase::s_pPlayer->m_InfoBase.iKnightsID : 0;
		int iKod        = MykoPelerinNo(iKlan);
		if (iKod <= 0)
			iKod = 999;
		OnizleCiz(m_pChrAlan, m_fAci, iKod, -1);
	}
}
