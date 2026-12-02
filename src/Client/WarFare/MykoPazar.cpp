// MykoPazar.cpp: oyuncu pazari (merchant / tezgah) penceresi. Aciklama: MykoPazar.h

#include "StdAfx.h"
#include "MykoPazar.h"
#include "APISocket.h"
#include "GameProcMain.h"
#include "LocalInput.h"
#include "PlayerMySelf.h"
#include "PlayerOther.h"
#include "PlayerOtherMgr.h"
#include "UIChat.h"
#include "UIInventory.h"
#include "UIImageTooltipDlg.h"
#include "UIPartyOrForce.h"
#include "PacketDef.h"
#include "resource.h"

#include <N3Base/DFont.h>
#include <N3Base/N3Base.h>
#include <N3Base/N3Texture.h>
#include <N3Base/N3UIDef.h>
#include <shared/packets.h>

#include <algorithm>
#include <cmath>

namespace
{
constexpr int SLOT         = 48; // Myko: pencere biraz buyutuldu (40 -> 48)
constexpr int GAP          = 4;
constexpr int PAD          = 14;
constexpr int CANTA_KOLON  = 7;
constexpr int KARE_KOLON   = 6;
constexpr int FIYAT_H      = 16;
constexpr int PANEL_W      = PAD * 2 + CANTA_KOLON * (SLOT + GAP) - GAP;

constexpr int FONT_BASLIK  = 13;
constexpr int FONT_YAZI    = 10;
constexpr int FONT_KUCUK   = 9;

constexpr D3DCOLOR C_ZEMIN = 0xe0141210;
constexpr D3DCOLOR C_KENAR = 0xffa08040;
constexpr D3DCOLOR C_KARE  = 0xff2a2620;
constexpr D3DCOLOR C_KAREK = 0xff5a4a30;
constexpr D3DCOLOR C_ALTIN = 0xffffd27a;
constexpr D3DCOLOR C_YAZI  = 0xffe8e0d0;
constexpr D3DCOLOR C_SOLUK = 0xff9a8f80;
constexpr D3DCOLOR C_BEYAZ = 0xffffffff;

const char* const FONT_ADI = "Arial"; // Myko: pazar yazilari Arial Bold

constexpr float TEZGAH_GORUNME_M = 8.0f; // kafa ustu vitrin bu mesafeden yakinda cizilir

// Myko: oyuncunun cizdigi pencere ve vitrin cercevesi (KOVeri\\Misc). Yoksa eski cizim kullanilir.
const char* const PENCERE_RESMI = "Misc\\myko_pazar_pencere.png"; // 1050 x 1498 orani
const char* const VITRIN_RESMI  = "Misc\\myko_pazar_vitrin.png";  // 980 x 241 orani (4 kare)
const char* const GIRIS_RESMI   = "Misc\\myko_pazar_giris.png";   // 1794 x 877 orani (adet / fiyat / onay kutusu)

// giris kutusu resmindeki yerler (orijinal 1794 x 877)
constexpr float GR_W = 1794.0f, GR_H = 877.0f;
constexpr int GR_ALAN_L = 377, GR_ALAN_T = 360, GR_ALAN_R = 1543, GR_ALAN_B = 497; // siyah yazi alani
constexpr int GR_D1_L = 183, GR_D1_R = 868, GR_D2_L = 925, GR_D2_R = 1610, GR_D_T = 531, GR_D_B = 705; // 2 dugme
constexpr int GR_SORU_Y = 250; // soru yazisinin ortasi
const char* const DUGME_RESMI = "Misc\\myko_pazar_dugme.png"; // giris kutusu resminden kesilmis dugme

constexpr size_t ILAN_EN_COK  = 100;        // pazar ilani en cok harf
constexpr D3DCOLOR C_ILAN     = 0xff9890d0; // ilan rengi (soluk mor-mavi)

// pencere resmindeki yerler (orijinal 1050 x 1498 piksel)
constexpr float PR_W = 1050.0f, PR_H = 1498.0f;
constexpr int PR_UST_X[6] = { 87, 237, 386, 534, 682, 830 };
constexpr int PR_UST_Y[2] = { 75, 225 };
constexpr int PR_ALT_X[7] = { 47, 188, 326, 463, 602, 740, 878 };
constexpr int PR_ALT_Y[4] = { 472, 624, 776, 928 };

// vitrin resmindeki 4 kare (orijinal 1713 x 500)
constexpr float VR_W = 980.0f, VR_H = 241.0f; // Myko: yeni vitrin resmi (980 x 241, ic kareler)
constexpr int VR_KARE_X[4] = { 83, 300, 515, 728 };
constexpr int VR_KARE_Y = 41, VR_KARE_W = 172, VR_KARE_H = 158;
constexpr int VR_ICERI = 10;

std::string Tr(const char* szUtf8)
{
	int iWide = ::MultiByteToWideChar(CP_UTF8, 0, szUtf8, -1, nullptr, 0);
	if (iWide <= 0)
		return szUtf8;

	std::wstring wsz(iWide, L'\0');
	::MultiByteToWideChar(CP_UTF8, 0, szUtf8, -1, wsz.data(), iWide);

	int iAnsi = ::WideCharToMultiByte(CP_ACP, 0, wsz.c_str(), -1, nullptr, 0, nullptr, nullptr);
	if (iAnsi <= 0)
		return szUtf8;

	std::string sz(iAnsi, '\0');
	::WideCharToMultiByte(CP_ACP, 0, wsz.c_str(), -1, sz.data(), iAnsi, nullptr, nullptr);
	sz.resize(iAnsi - 1);
	return sz;
}

std::string Tr(const std::string& sz)
{
	return Tr(sz.c_str());
}

std::string Para(int64_t v)
{
	return CGameBase::FormatNumber(static_cast<int>(std::clamp<int64_t>(v, 0, 0x7fffffff)));
}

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

void Gonder(const uint8_t* buf, int len)
{
	if (CGameProcedure::s_pSocket != nullptr)
		CGameProcedure::s_pSocket->Send(const_cast<uint8_t*>(buf), len);
}

void Mesaj(const std::string& szUtf8, D3DCOLOR c = 0xffffff00)
{
	if (CGameProcedure::s_pProcMain != nullptr)
		CGameProcedure::s_pProcMain->MsgOutput(Tr(szUtf8), c);
}
} // namespace

CMykoPazar::CMykoPazar()
	: m_eMod(MOD_YOK), m_bSatiyor(false), m_bSoruAcik(false), m_iSaticiId(-1), m_iSurukKare(-1), m_iSurukCanta(-1),
	  m_eGiris(GIRIS_YOK), m_iGirisEnCok(0), m_iHedefKare(-1), m_iHedefCanta(-1), m_iGirisAdet(0), m_rcPanel {},
	  m_rcKareler {}, m_rcCanta {}, m_rcTamam {}, m_rcIptal {}, m_rcGiris {}, m_rcGirisTamam {}, m_rcGirisIptal {}
{
}

CMykoPazar::~CMykoPazar()
{
	Release();
}

void CMykoPazar::Release()
{
	for (auto& [_, p] : m_Yazilar)
		delete p;
	m_Yazilar.clear();
	m_Ikonlar.clear();
}

// ---------------------------------------------------------------------------------------------
// yardimcilar

CDFont* CMykoPazar::Yazi(int iSize, const std::string& szText)
{
	if (CN3Base::s_lpD3DDev == nullptr || szText.empty())
		return nullptr;

	auto key = std::make_pair(iSize, szText);
	auto it  = m_Yazilar.find(key);
	if (it != m_Yazilar.end())
		return it->second;

	if (m_Yazilar.size() > 600)
		Release();

	CDFont* pFont = new CDFont(FONT_ADI, iSize, D3DFONT_BOLD);
	pFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
	pFont->RestoreDeviceObjects();
	pFont->SetText(szText);
	m_Yazilar[key] = pFont;
	return pFont;
}

SIZE CMykoPazar::YaziBoyu(int iSize, const std::string& szText)
{
	CDFont* p = Yazi(iSize, szText);
	return p != nullptr ? p->GetSize() : SIZE { 0, 0 };
}

void CMykoPazar::YaziCiz(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bOrta)
{
	CDFont* p = Yazi(iSize, szText);
	if (p == nullptr)
		return;

	if (bOrta)
		x -= p->GetSize().cx / 2;

	p->DrawText(static_cast<float>(x + 1), static_cast<float>(y + 1), 0xc0000000, 0);
	p->DrawText(static_cast<float>(x), static_cast<float>(y), color, 0);
}

CN3Texture* CMykoPazar::Ikon(const std::string& szFN)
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

void CMykoPazar::IkonCiz(const RECT& rc, const std::string& szIconFN, int iCount, bool bSoluk)
{
	CN3Texture* p = Ikon(szIconFN);
	if (p != nullptr && p->Get() != nullptr)
	{
		constexpr float UV = 45.0f / 64.0f;
		Dortgen(p->Get(), (float) rc.left + 2, (float) rc.top + 2, (float) rc.right - 2, (float) rc.bottom - 2, 0, 0, UV, UV,
			bSoluk ? 0x70ffffff : 0xffffffff);
	}

	if (iCount > 1)
	{
		std::string sz = fmt::format("{}", iCount);
		SIZE s         = YaziBoyu(FONT_KUCUK, sz);
		YaziCiz(FONT_KUCUK, sz, rc.right - 3 - s.cx, rc.bottom - 2 - s.cy, C_BEYAZ);
	}
}

void CMykoPazar::DisDugme(const RECT& rc, const std::string& szText, bool bUzerinde)
{
	DugmeCiz(rc, szText, bUzerinde);
}

void CMykoPazar::DugmeCiz(const RECT& rc, const std::string& szText, bool bUzerinde, bool bAktif)
{
	CN3Texture* pTex = Ikon(DUGME_RESMI);
	if (pTex != nullptr && pTex->Get() != nullptr)
	{
		// Myko: oyuncunun cizdigi dugme
		Dortgen(pTex->Get(), (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, 0, 0, 1, 1,
			bAktif ? 0xffffffff : 0xff808080);
		if (bUzerinde && bAktif)
			Doldur(rc, 0x28ffffff);
	}
	else
	{
		Doldur(rc, !bAktif ? 0xff302c28 : (bUzerinde ? 0xff6a5430 : 0xff4a3c24));
		Cerceve(rc, C_KENAR);
	}
	const int iBoy = (rc.bottom - rc.top) >= 30 ? FONT_BASLIK : FONT_YAZI;
	const SIZE t   = YaziBoyu(iBoy, szText);
	YaziCiz(iBoy, szText, (rc.left + rc.right) / 2, (rc.top + rc.bottom - t.cy) / 2, bAktif ? (bUzerinde ? C_BEYAZ : C_ALTIN) : C_SOLUK, true);
}

bool CMykoPazar::EsyaBilgi(int iItemID, std::string& szIconFN, std::string& szName, bool& bSayili)
{
	__TABLE_ITEM_BASIC* pItem = CGameBase::s_pTbl_Items_Basic.Find(iItemID / 1000 * 1000);
	__TABLE_ITEM_EXT* pExt    = nullptr;
	if (pItem != nullptr && pItem->byExtIndex < MAX_ITEM_EXTENSION)
		pExt = CGameBase::s_pTbl_Items_Exts[pItem->byExtIndex].Find(iItemID % 1000);
	if (pItem == nullptr)
		return false;

	e_PartPosition ePart = PART_POS_UNKNOWN;
	e_PlugPosition ePlug = PLUG_POS_UNKNOWN;
	CGameBase::MakeResrcFileNameForUPC(pItem, pExt, nullptr, &szIconFN, ePart, ePlug, CGameBase::s_pPlayer->m_InfoBase.eRace);
	szName  = (pExt != nullptr && !pExt->szHeader.empty() ? pExt->szHeader + " " : std::string()) + pItem->szName;
	bSayili = pItem->byContable == UIITEM_TYPE_COUNTABLE || pItem->byContable == UIITEM_TYPE_COUNTABLE_SMALL;
	return true;
}

const __IconItemSkill* CMykoPazar::CantaEsya(int i) const
{
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr || pMain->m_pUIInventory == nullptr || i < 0 || i >= MAX_ITEM_INVENTORY)
		return nullptr;
	return pMain->m_pUIInventory->m_pMyInvWnd[i];
}

bool CMykoPazar::CantaKullanimda(int iInvPos) const
{
	for (const __Kare& k : m_Kareler)
		if (k.iItemID != 0 && k.iInvPos == iInvPos)
			return true;
	return false;
}

// ---------------------------------------------------------------------------------------------
// yerlesim

bool CMykoPazar::ResimliYerlesim()
{
	CN3Texture* pTex = Ikon(PENCERE_RESMI);
	m_bResim         = pTex != nullptr && pTex->Get() != nullptr;
	if (!m_bResim)
		return false;

	const int W     = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int H     = static_cast<int>(CN3Base::s_CameraData.vp.Height);
	const float ph  = std::clamp(H * 0.8f, 420.0f, 660.0f);
	const float s   = ph / PR_H;
	const int pw    = static_cast<int>(PR_W * s);
	const int x     = std::max(0, (W - pw) / 2);
	const int y     = std::max(0, (H - static_cast<int>(ph)) / 2 - 20);
	auto R          = [&](float l, float t, float w, float h) -> RECT
	{
		return { x + static_cast<int>(l * s), y + static_cast<int>(t * s), x + static_cast<int>((l + w) * s),
			y + static_cast<int>((t + h) * s) };
	};

	m_rcPanel = R(0, 0, PR_W, PR_H);
	for (int i = 0; i < KARE; i++)
		m_rcKareler[i] = R(static_cast<float>(PR_UST_X[i % 6] + 10), static_cast<float>(PR_UST_Y[i / 6] + 10), 115, 113);
	for (int i = 0; i < MAX_ITEM_INVENTORY; i++)
		m_rcCanta[i] = R(static_cast<float>(PR_ALT_X[i % 7] + 9), static_cast<float>(PR_ALT_Y[i / 7] + 9), 110, 117);
	m_rcAlt   = R(45, 1133, 963, 264);
	m_rcKapat = R(965, 4, 76, 76);

	const int cx = (m_rcPanel.left + m_rcPanel.right) / 2;
	// Myko: dugmeler pencerenin altinda (daha asagida), alt panel = pazar ilani
	const int by = std::min<int>(m_rcPanel.bottom + 6, H - 38);
	const int bw = 130;
	m_rcTamam    = { cx - bw - 10, by, cx - 10, by + 34 };
	m_rcIptal    = { cx + 10, by, cx + 10 + bw, by + 34 };
	m_rcIlan     = { m_rcAlt.left + 14, m_rcAlt.top + 30, m_rcAlt.right - 14, m_rcAlt.bottom - 26 };

	GirisYerlesim(cx, y + static_cast<int>(400 * s) + 55);
	return true;
}

void CMykoPazar::Yerlesim()
{
	if (ResimliYerlesim())
		return;
	m_rcKapat = {};

	const int W     = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int H     = static_cast<int>(CN3Base::s_CameraData.vp.Height);

	const int ustH  = 2 * (SLOT + FIYAT_H + GAP);
	const int altH  = 4 * (SLOT + GAP);
	const int top   = 34 + ustH + 26 + altH + 28 + 36;

	const int x     = std::max(0, (W - PANEL_W) / 2);
	const int y     = std::max(0, (H - top) / 2 - 40);
	m_rcPanel       = { x, y, x + PANEL_W, y + top };

	const int kareW = KARE_KOLON * (SLOT + GAP) - GAP;
	const int kx    = x + (PANEL_W - kareW) / 2;
	int yy          = y + 34;
	for (int i = 0; i < KARE; i++)
	{
		const int c     = i % KARE_KOLON;
		const int r     = i / KARE_KOLON;
		const int l     = kx + c * (SLOT + GAP);
		const int t     = yy + r * (SLOT + FIYAT_H + GAP);
		m_rcKareler[i]  = { l, t, l + SLOT, t + SLOT };
	}

	yy += ustH + 26;
	for (int i = 0; i < MAX_ITEM_INVENTORY; i++)
	{
		const int c   = i % CANTA_KOLON;
		const int r   = i / CANTA_KOLON;
		const int l   = x + PAD + c * (SLOT + GAP);
		const int t   = yy + r * (SLOT + GAP);
		m_rcCanta[i]  = { l, t, l + SLOT, t + SLOT };
	}

	const int by  = m_rcPanel.bottom - 34;
	const int bw  = 110;
	m_rcTamam     = { x + PANEL_W / 2 - bw - 8, by, x + PANEL_W / 2 - 8, by + 24 };
	m_rcIptal     = { x + PANEL_W / 2 + 8, by, x + PANEL_W / 2 + 8 + bw, by + 24 };
	m_rcIlan      = {};

	GirisYerlesim(x + PANEL_W / 2, y + 125);
}

// Myko: adet / fiyat / onay kutusu. Oyuncunun cizdigi resim (Misc\\myko_pazar_giris.png) varsa onun olculeri kullanilir.
void CMykoPazar::GirisYerlesim(int cx, int cy)
{
	CN3Texture* pTex = Ikon(GIRIS_RESMI);
	m_bGirisResmi    = pTex != nullptr && pTex->Get() != nullptr;
	if (!m_bGirisResmi)
	{
		const int gw   = 240;
		const int gh   = 110;
		const int gx   = cx - gw / 2;
		const int gy   = cy - gh / 2;
		m_rcGiris      = { gx, gy, gx + gw, gy + gh };
		m_rcGirisTamam = { gx + 20, gy + gh - 32, gx + gw / 2 - 6, gy + gh - 10 };
		m_rcGirisIptal = { gx + gw / 2 + 6, gy + gh - 32, gx + gw - 20, gy + gh - 10 };
		return;
	}

	constexpr int gw = 420;
	const float s    = gw / GR_W;
	const int gh     = static_cast<int>(GR_H * s);
	const int gx     = cx - gw / 2;
	const int gy     = cy - gh / 2;
	auto X           = [&](int v) { return gx + static_cast<int>(v * s); };
	auto Y           = [&](int v) { return gy + static_cast<int>(v * s); };
	m_rcGiris        = { gx, gy, gx + gw, gy + gh };
	m_rcGirisTamam   = { X(GR_D1_L), Y(GR_D_T), X(GR_D1_R), Y(GR_D_B) };
	m_rcGirisIptal   = { X(GR_D2_L), Y(GR_D_T), X(GR_D2_R), Y(GR_D_B) };
}

int CMykoPazar::KareBul(const POINT& pt) const
{
	for (int i = 0; i < KARE; i++)
		if (Icinde(m_rcKareler[i], pt))
			return i;
	return -1;
}

int CMykoPazar::CantaBul(const POINT& pt) const
{
	for (int i = 0; i < MAX_ITEM_INVENTORY; i++)
		if (Icinde(m_rcCanta[i], pt))
			return i;
	return -1;
}

// ---------------------------------------------------------------------------------------------
// acma / kapama

void CMykoPazar::KurulumAc()
{
	if (m_bSatiyor)
	{
		KapatmaSor();
		return;
	}

	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr)
		return;

	m_Kareler     = {};
	m_bIlanOdak   = false;
	m_eMod        = MOD_KURULUM;
	m_eGiris      = GIRIS_YOK;
	m_iSurukCanta = -1;
	m_iSurukKare  = -1;
	pMain->MykoPencereleriKapat();
	Yerlesim();
}

void CMykoPazar::BakisIste(int iSaticiId)
{
	uint8_t buf[8];
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_MERCHANT);
	CAPISocket::MP_AddByte(buf, i, MERCHANT_ITEM_LIST);
	CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(iSaticiId));
	Gonder(buf, i);
}

void CMykoPazar::PanelKapat()
{
	if (m_eMod == MOD_KURULUM)
		m_Kareler = {};
	m_eMod        = MOD_YOK;
	m_eGiris      = GIRIS_YOK;
	m_bIlanOdak   = false;
	m_iSurukCanta = -1;
	m_iSurukKare  = -1;
}

void CMykoPazar::KapatmaSor()
{
	if (!m_bSatiyor || m_bSoruAcik)
		return;

	m_bSoruAcik = true;
	CGameProcedure::MessageBoxPost(Tr("Pazarınız kapatılsın mı?"), "", MB_YESNO, BEHAVIOR_MYKO_PAZAR_KAPAT);
}

void CMykoPazar::KapatmaOnaylandi()
{
	m_bSoruAcik = false;
	uint8_t buf[4];
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_MERCHANT);
	CAPISocket::MP_AddByte(buf, i, MERCHANT_CLOSE);
	Gonder(buf, i);
}

void CGameProcMain::MykoPazarKapatCevap(bool bEvet)
{
	if (m_pMykoPazar == nullptr)
		return;

	if (bEvet)
		m_pMykoPazar->KapatmaOnaylandi();
	else
		m_pMykoPazar->KapatmaReddedildi();
}

void CMykoPazar::KapatmaReddedildi()
{
	m_bSoruAcik = false;
}

// ---------------------------------------------------------------------------------------------
// sayi girisi

void CMykoPazar::GirisBasla(e_Giris eGiris, int iVarsayilan, int iEnCok)
{
	m_eGiris      = eGiris;
	m_iGirisEnCok = iEnCok;
	m_szGiris     = iVarsayilan > 0 ? fmt::format("{}", iVarsayilan) : std::string();
}

void CMykoPazar::GirisIptal()
{
	m_eGiris      = GIRIS_YOK;
	m_iHedefKare  = -1;
	m_iHedefCanta = -1;
}

void CMykoPazar::GirisTamam()
{
	int64_t v = 0;
	for (char c : m_szGiris)
		if (c >= '0' && c <= '9')
			v = std::min<int64_t>(v * 10 + (c - '0'), 2100000000);

	switch (m_eGiris)
	{
		case GIRIS_ADET:
		{
			if (v <= 0 || v > m_iGirisEnCok)
			{
				Mesaj(fmt::format("Adet 1 ile {} arasında olmalı.", m_iGirisEnCok), 0xffff8080);
				return;
			}

			m_iGirisAdet = static_cast<int>(v);
			if (m_eMod == MOD_KURULUM)
				GirisBasla(GIRIS_FIYAT, 0, 2100000000);
			else
				GirisBasla(GIRIS_ONAY, 0, 0);
			return;
		}

		case GIRIS_FIYAT:
		{
			if (v <= 0)
			{
				Mesaj("Fiyat 0'dan büyük olmalı.", 0xffff8080);
				return;
			}

			const __IconItemSkill* pEsya = CantaEsya(m_iHedefCanta);
			if (pEsya == nullptr || m_iHedefKare < 0 || m_iHedefKare >= KARE)
			{
				GirisIptal();
				return;
			}

			__Kare& k     = m_Kareler[m_iHedefKare];
			k             = {};
			k.iItemID     = pEsya->GetItemID();
			k.iCount      = m_iGirisAdet;
			k.iDurability = pEsya->iDurability;
			k.dwPrice     = static_cast<uint32_t>(v);
			k.iInvPos     = m_iHedefCanta;
			EsyaBilgi(k.iItemID, k.szIconFN, k.szName, k.bSayili);
			GirisIptal();
			return;
		}

		case GIRIS_ONAY:
			SatinAlGonder();
			GirisIptal();
			return;

		default:
			GirisIptal();
			return;
	}
}

// Myko: pazar ilani yazma (sadece ingilizce harf / rakam / isaret)
bool CMykoPazar::IlanKlavye()
{
	CLocalInput* in = CGameProcedure::s_pLocalInput;
	if (in == nullptr)
		return true;

	if (in->IsKeyPress(DIK_RETURN) || in->IsKeyPress(DIK_NUMPADENTER))
	{
		m_bIlanOdak = false;
		return true;
	}
	if (in->IsKeyPress(DIK_BACK) && !m_szIlan.empty())
		m_szIlan.pop_back();

	const bool bShift = in->IsKeyDown(DIK_LSHIFT) || in->IsKeyDown(DIK_RSHIFT);
	struct Tus
	{
		int dik;
		char c, cShift;
	};
	static const Tus tuslar[] = { { DIK_A, 'a', 'A' }, { DIK_B, 'b', 'B' }, { DIK_C, 'c', 'C' }, { DIK_D, 'd', 'D' },
		{ DIK_E, 'e', 'E' }, { DIK_F, 'f', 'F' }, { DIK_G, 'g', 'G' }, { DIK_H, 'h', 'H' }, { DIK_I, 'i', 'I' },
		{ DIK_J, 'j', 'J' }, { DIK_K, 'k', 'K' }, { DIK_L, 'l', 'L' }, { DIK_M, 'm', 'M' }, { DIK_N, 'n', 'N' },
		{ DIK_O, 'o', 'O' }, { DIK_P, 'p', 'P' }, { DIK_Q, 'q', 'Q' }, { DIK_R, 'r', 'R' }, { DIK_S, 's', 'S' },
		{ DIK_T, 't', 'T' }, { DIK_U, 'u', 'U' }, { DIK_V, 'v', 'V' }, { DIK_W, 'w', 'W' }, { DIK_X, 'x', 'X' },
		{ DIK_Y, 'y', 'Y' }, { DIK_Z, 'z', 'Z' }, { DIK_1, '1', '!' }, { DIK_2, '2', '\'' }, { DIK_3, '3', '^' },
		{ DIK_4, '4', '+' }, { DIK_5, '5', '%' }, { DIK_6, '6', '&' }, { DIK_7, '7', '/' }, { DIK_8, '8', '(' },
		{ DIK_9, '9', ')' }, { DIK_0, '0', '=' }, { DIK_NUMPAD0, '0', '0' }, { DIK_NUMPAD1, '1', '1' },
		{ DIK_NUMPAD2, '2', '2' }, { DIK_NUMPAD3, '3', '3' }, { DIK_NUMPAD4, '4', '4' }, { DIK_NUMPAD5, '5', '5' },
		{ DIK_NUMPAD6, '6', '6' }, { DIK_NUMPAD7, '7', '7' }, { DIK_NUMPAD8, '8', '8' }, { DIK_NUMPAD9, '9', '9' },
		{ DIK_SPACE, ' ', ' ' }, { DIK_BACKSLASH, ',', ';' }, { DIK_MINUS, '*', '?' }, // Turkce Q klavye yerleri
		{ DIK_EQUALS, '-', '_' }, { DIK_SLASH, '.', ':' }, { DIK_ADD, '+', '+' }, { DIK_SUBTRACT, '-', '-' },
		{ DIK_MULTIPLY, '*', '*' }, { DIK_DIVIDE, '/', '/' }, { DIK_DECIMAL, ',', ',' } };
	for (const Tus& t : tuslar)
	{
		if (in->IsKeyPress(t.dik) && m_szIlan.size() < ILAN_EN_COK)
			m_szIlan.push_back(bShift ? t.cShift : t.c);
	}
	return true;
}

bool CMykoPazar::KlavyeIsle()
{
	if (!PanelAcik())
		return false;

	CLocalInput* in = CGameProcedure::s_pLocalInput;
	if (in == nullptr)
		return true;

	if (in->IsKeyPress(DIK_ESCAPE))
	{
		if (m_eGiris != GIRIS_YOK)
			GirisIptal();
		else
			PanelKapat();
		return true;
	}

	if (m_eGiris == GIRIS_YOK && m_eMod == MOD_KURULUM && m_bIlanOdak)
		return IlanKlavye();

	if (m_eGiris == GIRIS_YOK)
	{
		// alici: hareket tusu pencereyi kapatir ve harekete izin verir
		if (m_eMod == MOD_BAKIS
			&& (in->IsKeyDown(KM_MOVE_FOWARD) || in->IsKeyDown(KM_MOVE_BACKWARD) || in->IsKeyDown(KM_ROTATE_LEFT)
				|| in->IsKeyDown(KM_ROTATE_RIGHT) || in->IsKeyDown(DIK_UP) || in->IsKeyDown(DIK_DOWN)))
		{
			PanelKapat();
			return false;
		}
		return true;
	}

	if (in->IsKeyPress(DIK_RETURN) || in->IsKeyPress(DIK_NUMPADENTER))
	{
		GirisTamam();
		return true;
	}

	if (in->IsKeyPress(DIK_BACK) && !m_szGiris.empty())
		m_szGiris.pop_back();

	if (m_eGiris == GIRIS_ONAY)
		return true;

	static const int tuslar[10][2] = { { DIK_0, DIK_NUMPAD0 }, { DIK_1, DIK_NUMPAD1 }, { DIK_2, DIK_NUMPAD2 },
		{ DIK_3, DIK_NUMPAD3 }, { DIK_4, DIK_NUMPAD4 }, { DIK_5, DIK_NUMPAD5 }, { DIK_6, DIK_NUMPAD6 },
		{ DIK_7, DIK_NUMPAD7 }, { DIK_8, DIK_NUMPAD8 }, { DIK_9, DIK_NUMPAD9 } };
	for (int d = 0; d < 10; d++)
	{
		if ((in->IsKeyPress(tuslar[d][0]) || in->IsKeyPress(tuslar[d][1])) && m_szGiris.size() < 10)
		{
			if (m_szGiris == "0")
				m_szGiris.clear();
			m_szGiris.push_back(static_cast<char>('0' + d));
		}
	}

	return true;
}

// ---------------------------------------------------------------------------------------------
// fare

void CMykoPazar::SurukBirak(const POINT& pt)
{
	if (m_eMod == MOD_KURULUM && m_iSurukCanta >= 0)
	{
		const int iKare = KareBul(pt);
		const int iYer  = m_iSurukCanta;
		m_iSurukCanta   = -1;

		const __IconItemSkill* pEsya = CantaEsya(iYer);
		if (iKare < 0 || pEsya == nullptr || CantaKullanimda(iYer))
			return;

		if (m_Kareler[iKare].iItemID != 0)
		{
			Mesaj("Bu kare dolu. Önce kareye tıklayıp boşaltın.", 0xffff8080);
			return;
		}

		m_iHedefKare  = iKare;
		m_iHedefCanta = iYer;
		m_iGirisAdet  = 1;
		if (pEsya->IsStackable() && pEsya->iCount > 1)
			GirisBasla(GIRIS_ADET, pEsya->iCount, pEsya->iCount);
		else
			GirisBasla(GIRIS_FIYAT, 0, 2100000000);
		return;
	}

	if (m_eMod == MOD_BAKIS && m_iSurukKare >= 0)
	{
		const int iKare = m_iSurukKare;
		m_iSurukKare    = -1;

		// cantanin uzerine birakildiysa satin al
		RECT rcCanta    = { m_rcCanta[0].left - GAP, m_rcCanta[0].top - GAP, m_rcCanta[27].right + GAP, m_rcCanta[27].bottom + GAP };
		if (!Icinde(rcCanta, pt) || m_Kareler[iKare].iItemID == 0)
			return;

		const __Kare& k = m_Kareler[iKare];
		m_iHedefKare    = iKare;
		m_iGirisAdet    = 1;
		if (k.bSayili && k.iCount > 1)
			GirisBasla(GIRIS_ADET, 1, k.iCount);
		else
			GirisBasla(GIRIS_ONAY, 0, 0);
	}
}

uint32_t CMykoPazar::FareYakala(uint32_t dwMouseFlags, const POINT& ptCur)
{
	if (!PanelAcik())
		return VitrinYakala(dwMouseFlags, ptCur);

	const uint32_t dwTik     = dwMouseFlags & (MOUSE_LBCLICK | MOUSE_RBCLICK | MOUSE_LBDBLCLK);
	const uint32_t dwTumFare = MOUSE_LBCLICK | MOUSE_LBCLICKED | MOUSE_LBDOWN | MOUSE_LBDBLCLK | MOUSE_RBCLICK
							   | MOUSE_RBCLICKED | MOUSE_RBDOWN | MOUSE_RBDBLCLK;

	const bool bPanelde      = Icinde(m_rcPanel, ptCur) || Icinde(m_rcTamam, ptCur) || Icinde(m_rcIptal, ptCur);

	// --- sayi girisi kutusu acik ---
	if (m_eGiris != GIRIS_YOK)
	{
		if (dwMouseFlags & MOUSE_LBCLICK)
		{
			if (Icinde(m_rcGirisTamam, ptCur))
				GirisTamam();
			else if (Icinde(m_rcGirisIptal, ptCur))
				GirisIptal();
		}
		return bPanelde || (dwMouseFlags & dwTumFare) ? (dwMouseFlags & dwTumFare) : 0;
	}

	// --- birakma ---
	if ((dwMouseFlags & MOUSE_LBCLICKED) && (m_iSurukCanta >= 0 || m_iSurukKare >= 0))
	{
		SurukBirak(ptCur);
		return dwMouseFlags & dwTumFare;
	}

	if (!bPanelde)
	{
		// alici: bos bir yere tiklamak pencereyi kapatir (tik oyuna gitmez)
		if (m_eMod == MOD_BAKIS && (dwMouseFlags & MOUSE_LBCLICK))
		{
			PanelKapat();
			return dwMouseFlags & dwTumFare;
		}
		return (m_iSurukCanta >= 0 || m_iSurukKare >= 0) ? (dwMouseFlags & dwTumFare) : 0;
	}

	if (dwMouseFlags & MOUSE_LBCLICK)
		m_bIlanOdak = m_eMod == MOD_KURULUM && m_rcIlan.right > m_rcIlan.left && Icinde(m_rcIlan, ptCur);

	if (dwMouseFlags & MOUSE_LBCLICK)
	{
		if (Icinde(m_rcIptal, ptCur) || (m_bResim && Icinde(m_rcKapat, ptCur)))
		{
			PanelKapat();
		}
		else if (m_eMod == MOD_KURULUM && Icinde(m_rcTamam, ptCur))
		{
			PazariAcGonder();
		}
		else if (m_eMod == MOD_KURULUM)
		{
			const int iKare = KareBul(ptCur);
			if (iKare >= 0 && m_Kareler[iKare].iItemID != 0)
			{
				m_Kareler[iKare] = {}; // kareye tik -> esya geri cantaya
			}
			else
			{
				const int iYer = CantaBul(ptCur);
				if (iYer >= 0 && CantaEsya(iYer) != nullptr && !CantaKullanimda(iYer))
					m_iSurukCanta = iYer;
			}
		}
		else if (m_eMod == MOD_BAKIS)
		{
			const int iKare = KareBul(ptCur);
			if (iKare >= 0 && m_Kareler[iKare].iItemID != 0)
				m_iSurukKare = iKare;
		}
	}

	// alici: cift tik = satin al
	if (m_eMod == MOD_BAKIS && (dwMouseFlags & MOUSE_LBDBLCLK))
	{
		const int iKare = KareBul(ptCur);
		if (iKare >= 0 && m_Kareler[iKare].iItemID != 0)
		{
			m_iSurukKare = iKare;
			SurukBirak({ m_rcCanta[0].left + 1, m_rcCanta[0].top + 1 });
		}
	}

	(void) dwTik;
	return dwMouseFlags & dwTumFare;
}

// ---------------------------------------------------------------------------------------------
// ag

void CMykoPazar::PazariAcGonder()
{
	uint8_t buf[256];
	int i     = 0;
	int adet  = 0;
	for (const __Kare& k : m_Kareler)
		if (k.iItemID != 0)
			adet++;

	if (adet == 0)
	{
		Mesaj("Önce aşağıdaki çantadan üstteki karelere eşya sürükleyin.", 0xffff8080);
		return;
	}

	CAPISocket::MP_AddByte(buf, i, WIZ_MERCHANT);
	CAPISocket::MP_AddByte(buf, i, MERCHANT_OPEN);
	CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(adet));
	for (int k = 0; k < KARE; k++)
	{
		const __Kare& kr = m_Kareler[k];
		if (kr.iItemID == 0)
			continue;
		CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(k));
		CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(kr.iInvPos));
		CAPISocket::MP_AddDword(buf, i, static_cast<uint32_t>(kr.iItemID));
		CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(kr.iCount));
		CAPISocket::MP_AddDword(buf, i, kr.dwPrice);
	}
	// Myko: pazar ilani (u8 uzunluk + yazi)
	const std::string szIlan = m_szIlan.substr(0, ILAN_EN_COK);
	CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(szIlan.size()));
	for (char c : szIlan)
		CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(c));
	Gonder(buf, i);
}

void CMykoPazar::SatinAlGonder()
{
	if (m_iHedefKare < 0 || m_iHedefKare >= KARE || m_Kareler[m_iHedefKare].iItemID == 0)
		return;

	const __Kare& k      = m_Kareler[m_iHedefKare];
	const int64_t toplam = static_cast<int64_t>(k.dwPrice) * m_iGirisAdet;
	if (toplam > CGameBase::s_pPlayer->m_InfoExt.iGold)
	{
		Mesaj("Yeterli paranız yok.", 0xffff8080);
		return;
	}

	uint8_t buf[16];
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_MERCHANT);
	CAPISocket::MP_AddByte(buf, i, MERCHANT_ITEM_BUY);
	CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(m_iSaticiId));
	CAPISocket::MP_AddByte(buf, i, static_cast<uint8_t>(m_iHedefKare));
	CAPISocket::MP_AddDword(buf, i, static_cast<uint32_t>(k.iItemID));
	CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(m_iGirisAdet));
	Gonder(buf, i);
}

void CMykoPazar::MsgRecv(Packet& pkt)
{
	const uint8_t eSub   = pkt.read<uint8_t>();
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;

	switch (eSub)
	{
		case MERCHANT_OPEN:
		{
			if (pkt.read<uint8_t>() == 1)
			{
				m_bSatiyor = true;
				m_eMod     = MOD_YOK;
				m_eGiris   = GIRIS_YOK;
				// satici ayakta kalir (oturmaz); ileri / geri gidemez, sadece doner
				Mesaj("Pazarınız açıldı. Sağa / sola dönebilirsiniz. Kapatmak için komut listesi > Trade > Merchant.");
			}
			else
			{
				Mesaj("Pazar açılamadı.", 0xffff8080);
			}
		}
		break;

		case MERCHANT_CLOSE:
			if (m_bSatiyor)
			{
				Mesaj("Pazarınız kapandı.");
			}
			m_bSatiyor  = false;
			m_bSoruAcik = false;
			m_Kareler   = {};
			break;

		case MERCHANT_ITEM_LIST:
		{
			m_iSaticiId    = pkt.read<int16_t>();
			const int iLen = pkt.read<int16_t>();
			m_szSaticiAd.clear();
			if (iLen > 0 && iLen < 64)
				pkt.readString(m_szSaticiAd, iLen);

			for (int k = 0; k < KARE; k++)
			{
				__Kare& kr     = m_Kareler[k];
				kr             = {};
				kr.iItemID     = static_cast<int>(pkt.read<uint32_t>());
				kr.iCount      = pkt.read<int16_t>();
				kr.iDurability = pkt.read<int16_t>();
				kr.dwPrice     = pkt.read<uint32_t>();
				if (kr.iItemID != 0 && !EsyaBilgi(kr.iItemID, kr.szIconFN, kr.szName, kr.bSayili))
					kr.szName = fmt::format("{}", kr.iItemID);
			}

			if (m_eMod != MOD_BAKIS)
			{
				if (pMain != nullptr)
					pMain->MykoPencereleriKapat();
				m_eMod        = MOD_BAKIS;
				m_eGiris      = GIRIS_YOK;
				m_iSurukKare  = -1;
				m_iSurukCanta = -1;
				Yerlesim();
			}
		}
		break;

		case MERCHANT_ITEM_BUY:
			if (pkt.read<uint8_t>() == 1)
				Mesaj("Satın alındı.");
			break;

		case MERCHANT_MYKO_ILAN:
		{
			// Myko: pazar ilani -> all chat, soluk mor-mavi
			std::string szAd, szIlan;
			const int iAd = pkt.read<int16_t>();
			if (iAd > 0 && iAd < 64)
				pkt.readString(szAd, iAd);
			const int iIlan = pkt.read<int16_t>();
			if (iIlan > 0 && iIlan <= 200)
				pkt.readString(szIlan, iIlan);
			if (pMain != nullptr && pMain->m_pUIChatDlg != nullptr && !szIlan.empty())
				pMain->m_pUIChatDlg->AddChatMsg(N3_CHAT_NORMAL, "[Merchant] " + szAd + " : " + szIlan, C_ILAN);
			break;
		}

		case MERCHANT_ITEM_PURCHASED:
		{
			const int iKare    = pkt.read<uint8_t>();
			const int iSatilan = pkt.read<int16_t>();
			/*const int iKalan =*/pkt.read<int16_t>();
			const uint32_t dwKazanc = pkt.read<uint32_t>();
			const int iLen          = pkt.read<int16_t>();
			std::string szAlici;
			if (iLen > 0 && iLen < 64)
				pkt.readString(szAlici, iLen);

			std::string szEsya = "?";
			std::string szIcon;
			bool bSayili = false;
			if (iKare >= 0 && iKare < KARE)
				szEsya = m_Kareler[iKare].szName;
			(void) szIcon;
			(void) bSayili;
			if (CGameProcedure::s_pProcMain != nullptr)
				CGameProcedure::s_pProcMain->MsgOutput(
					szAlici + Tr(fmt::format(" satın aldı: {} x{}  (+{} gold)", szEsya, iSatilan, Para(dwKazanc))),
					0xff80ff80);
		}
		break;

		default:
			break;
	}
}

void CMykoPazar::MsgRecvInOut(Packet& pkt)
{
	const uint8_t bAcik = pkt.read<uint8_t>();
	const int iID       = pkt.read<int16_t>();

	if (bAcik == 0)
	{
		m_Tezgahlar.erase(iID);
		if (m_eMod == MOD_BAKIS && m_iSaticiId == iID)
		{
			PanelKapat();
			Mesaj("Satıcı pazarını kapattı.");
		}
		return;
	}

	__Tezgah t;
	for (int& e : t.Esyalar)
		e = static_cast<int>(pkt.read<uint32_t>());
	for (uint32_t& f : t.Fiyatlar)
		f = pkt.read<uint32_t>();

	// Myko: biri esya aldiginda sunucu vitrini yeniden yollar; bu saticinin penceresi aciksa liste de yenilenir.
	const auto it      = m_Tezgahlar.find(iID);
	const bool bDegisti = it != m_Tezgahlar.end() && it->second.Esyalar != t.Esyalar;
	if (it != m_Tezgahlar.end())
	{
		// vitrin guncellemesi: tezgahin yeri / yonu degismez
		t.bKonum = it->second.bKonum;
		t.vKonum = it->second.vKonum;
		t.fYaw   = it->second.fYaw;
	}
	m_Tezgahlar[iID]   = t;
	if (bDegisti && m_eMod == MOD_BAKIS && m_iSaticiId == iID && m_eGiris == GIRIS_YOK)
		BakisIste(iID);
}

// ---------------------------------------------------------------------------------------------
// cizim

void CMykoPazar::TezgahKonumlari(std::vector<std::pair<__Vector3, float>>& v) const
{
	v.clear();
	for (const auto& [iID, t] : m_Tezgahlar)
	{
		if (!t.bKonum)
		{
			CPlayerBase* p = nullptr;
			if (CGameBase::s_pPlayer != nullptr && iID == CGameBase::s_pPlayer->IDNumber())
				p = CGameBase::s_pPlayer;
			else if (CGameProcedure::s_pOPMgr != nullptr)
				p = CGameProcedure::s_pOPMgr->UPCGetByID(iID, false);
			if (p == nullptr)
				continue;

			// ilk gorulen yer ve yon saklanir; sonra karakter donse de tezgah yerinde kalir
			t.bKonum = true;
			t.vKonum = p->Position();
			t.fYaw   = p->Yaw();
		}

		const __Vector3 vDir(std::sin(t.fYaw), 0, std::cos(t.fYaw));
		v.emplace_back(t.vKonum + vDir * 0.9f, t.fYaw);
	}
}

void CMykoPazar::RenderTezgahYazilari()
{
	m_VitrinAlanlari.clear();
	if (m_Tezgahlar.empty() || CN3Base::s_lpD3DDev == nullptr)
		return;

	CN3Texture* pVitrin = Ikon(VITRIN_RESMI);
	const bool bVitrinResmi = pVitrin != nullptr && pVitrin->Get() != nullptr;

	const __Vector3 vBen = CGameBase::s_pPlayer != nullptr ? CGameBase::s_pPlayer->Position() : __Vector3(0, 0, 0);
	for (const auto& [iID, t] : m_Tezgahlar)
	{
		CPlayerBase* p = nullptr;
		if (CGameBase::s_pPlayer != nullptr && iID == CGameBase::s_pPlayer->IDNumber())
			p = CGameBase::s_pPlayer;
		else if (CGameProcedure::s_pOPMgr != nullptr)
			p = CGameProcedure::s_pOPMgr->UPCGetByID(iID, false);
		// Myko: vitrin 8 metreden yakinda gorunur
		if (p == nullptr || (p->Position() - vBen).Magnitude() > TEZGAH_GORUNME_M)
			continue;

		__Vector3 vBas = p->Position();
		vBas.y += p->Height() + 0.5f;

		__Vector3 vGoz = vBas;
		vGoz *= CN3Base::s_CameraData.mtxView;
		if (vGoz.z <= 0.5f)
			continue;

		_POINT pt = ::_Convert3D_To_2DCoordinate(vBas, CN3Base::s_CameraData.mtxView, CN3Base::s_CameraData.mtxProjection,
			CN3Base::s_CameraData.vp.Width, CN3Base::s_CameraData.vp.Height);

		if (bVitrinResmi)
		{
			// oyuncunun cizdigi 4 kareli cerceve
			constexpr float fW = 240.0f;
			const float s      = fW / VR_W;
			const int w        = static_cast<int>(fW);
			const int h        = static_cast<int>(VR_H * s);
			RECT rc            = { pt.x - w / 2, pt.y - h, pt.x - w / 2 + w, pt.y };
			Dortgen(pVitrin->Get(), (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, 0, 0, 1, 1, 0xffffffff);
			for (int k = 0; k < 4; k++)
			{
				RECT r = { rc.left + static_cast<int>((VR_KARE_X[k] + VR_ICERI) * s), rc.top + static_cast<int>((VR_KARE_Y + VR_ICERI) * s),
					rc.left + static_cast<int>((VR_KARE_X[k] + VR_KARE_W - VR_ICERI) * s),
					rc.top + static_cast<int>((VR_KARE_Y + VR_KARE_H - VR_ICERI) * s) };
				const int e = t.Esyalar[k];
				if (e == 0)
					continue;
				std::string szIcon, szName;
				bool bSayili = false;
				if (EsyaBilgi(e, szIcon, szName, bSayili))
					IkonCiz(r, szIcon, 0, false);
				m_VitrinAlanlari.push_back({ r, e, iID, t.Fiyatlar[k] });
			}
			continue;
		}

		// Myko: "isim - Pazar" yazisi kaldirildi, sadece vitrin (4 esya) biraz daha buyuk
		constexpr int IK     = 38;
		const int w          = 4 * (IK + 4) + 10;
		const int h          = IK + 12;
		RECT rc              = { pt.x - w / 2, pt.y - h, pt.x + w / 2, pt.y };
		Doldur(rc, 0xb0101010);
		Cerceve(rc, C_KENAR);

		int ix = pt.x - (4 * (IK + 4) - 4) / 2;
		const int iy = rc.top + 6;
		for (int k = 0; k < 4; k++)
		{
			const int e = t.Esyalar[k];
			RECT r = { ix, iy, ix + IK, iy + IK };
			Doldur(r, C_KARE);
			Cerceve(r, C_KAREK);
			if (e != 0)
			{
				std::string szIcon, szName;
				bool bSayili = false;
				if (EsyaBilgi(e, szIcon, szName, bSayili))
					IkonCiz(r, szIcon, 0, false);
				m_VitrinAlanlari.push_back({ r, e, iID, t.Fiyatlar[k] });
			}
			ix += IK + 4;
		}
	}
}

uint32_t CMykoPazar::VitrinYakala(uint32_t dwMouseFlags, const POINT& ptCur)
{
	constexpr uint32_t dwTik = MOUSE_LBCLICK | MOUSE_LBCLICKED | MOUSE_LBDOWN | MOUSE_LBDBLCLK | MOUSE_RBCLICK | MOUSE_RBCLICKED;
	if ((dwMouseFlags & dwTik) == 0)
		return 0;

	for (const __VitrinAlan& a : m_VitrinAlanlari)
	{
		if (!Icinde(a.rc, ptCur))
			continue;

		// Myko: vitrine tiklamak hicbir sey yapmaz (pazari bozmaz, acmaz; tik oyuna gitmez).
		// Pazar sadece satici secilip sag tiklaninca acilir.
		return dwMouseFlags & dwTik;
	}
	return 0;
}

void CMykoPazar::EsyaIpucu(int iItemID, int iCount, int iDurability, const POINT& pt, uint32_t dwFiyat)
{
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr || pMain->m_pUIInventory == nullptr || pMain->m_pUIInventory->MykoIpucu() == nullptr)
		return;

	__TABLE_ITEM_BASIC* pItem = CGameBase::s_pTbl_Items_Basic.Find(iItemID / 1000 * 1000);
	if (pItem == nullptr || pItem->byExtIndex >= MAX_ITEM_EXTENSION)
		return;
	__TABLE_ITEM_EXT* pExt = CGameBase::s_pTbl_Items_Exts[pItem->byExtIndex].Find(iItemID % 1000);
	if (pExt == nullptr)
		return;

	static __IconItemSkill s_Esya;
	s_Esya.pUIIcon     = nullptr;
	s_Esya.pItemBasic  = pItem;
	s_Esya.pItemExt    = pExt;
	s_Esya.iCount      = std::max(1, iCount);
	s_Esya.iDurability = iDurability > 0 ? iDurability : pItem->siMaxDurability + pExt->siMaxDurability;
	pMain->m_pUIInventory->MykoIpucu()->DisplayTooltipsEnable(pt.x, pt.y, &s_Esya);
	m_bIpucuBuKare = true;
	m_dwIpucuFiyat = dwFiyat;
}

// Myko: pazar esyasinin bilgi penceresinin en altina "1,250,000 coins" kutusu (normal canta ipucunda yok)
void CMykoPazar::FiyatKutusuCiz()
{
	if (m_dwIpucuFiyat == 0)
		return;
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr || pMain->m_pUIInventory == nullptr || pMain->m_pUIInventory->MykoIpucu() == nullptr)
		return;
	CUIImageTooltipDlg* pIpucu = pMain->m_pUIInventory->MykoIpucu();
	if (!pIpucu->IsVisible())
		return;

	const RECT rcI        = pIpucu->GetRegion();
	const std::string sz  = Para(m_dwIpucuFiyat) + " coins";
	const SIZE s          = YaziBoyu(FONT_YAZI, sz);
	const int w           = std::max<int>(rcI.right - rcI.left, s.cx + 16);
	const int h           = s.cy + 10;
	int y                 = rcI.bottom + 2;
	if (y + h > static_cast<int>(CN3Base::s_CameraData.vp.Height))
		y = rcI.top - h - 2;
	RECT r = { rcI.left, y, rcI.left + w, y + h };
	Doldur(r, 0xf0101010);
	Cerceve(r, C_KENAR);
	YaziCiz(FONT_YAZI, sz, (r.left + r.right) / 2, r.top + 5, C_ALTIN, true);
}

void CMykoPazar::RenderVitrinIpucu(const POINT& ptCur)
{
	if (!PanelAcik())
	{
		for (const __VitrinAlan& a : m_VitrinAlanlari)
		{
			if (Icinde(a.rc, ptCur))
			{
				EsyaIpucu(a.iItemID, 1, 0, ptCur, a.dwFiyat);
				break;
			}
		}
	}

	if (m_bIpucuBuKare)
		FiyatKutusuCiz();
	else
		m_dwIpucuFiyat = 0;

	// sadece bizim actigimiz ipucunu kapat (canta acikken kendi ipucuna dokunma)
	const bool bOnceki = m_bIpucuBizde;
	m_bIpucuBizde      = m_bIpucuBuKare;
	m_bIpucuBuKare     = false;
	if (bOnceki && !m_bIpucuBizde)
	{
		CGameProcMain* pMain = CGameProcedure::s_pProcMain;
		if (pMain != nullptr && pMain->m_pUIInventory != nullptr && pMain->m_pUIInventory->MykoIpucu() != nullptr)
			pMain->m_pUIInventory->MykoIpucu()->DisplayTooltipsDisable();
	}
}

void CMykoPazar::Render(const POINT& ptCur)
{
	if (!PanelAcik() || CN3Base::s_lpD3DDev == nullptr)
		return;

	Yerlesim();
	const RECT& P = m_rcPanel;
	const int cx = (P.left + P.right) / 2;
	std::string szBaslik = m_eMod == MOD_KURULUM ? Tr("Pazar Kur") : Tr(m_szSaticiAd + " - Pazar");
	const std::string szIpucuSatiri = Tr(m_eMod == MOD_KURULUM ? "Çantadan eşyayı üstteki karelere sürükleyin"
															   : "Almak istediğiniz eşyayı çantaya sürükleyin");
	if (m_bResim)
	{
		// Myko: oyuncunun cizdigi pencere resmi; baslik ve bilgiler alttaki panelde
		CN3Texture* pTex = Ikon(PENCERE_RESMI);
		Dortgen(pTex->Get(), (float) P.left, (float) P.top, (float) P.right, (float) P.bottom, 0, 0, 1, 1, 0xffffffff);
		if (m_eMod == MOD_KURULUM)
		{
			// Myko: alt panel = pazar ilani. Pazar acik oldugu surece 3 dakikada bir all chat'e yazilir.
			YaziCiz(FONT_YAZI, "Stall message (posted to All chat every 3 minutes):", m_rcAlt.left + 16, m_rcAlt.top + 8, C_ALTIN);
			const RECT& I = m_rcIlan;
			if (m_bIlanOdak)
				Cerceve(I, C_KAREK);
			const SIZE ornek  = YaziBoyu(FONT_YAZI, "abcdefghijklmnopqrst");
			const int iSatir  = std::max<int>(10, static_cast<int>((I.right - I.left - 12) * 20 / std::max<LONG>(1, ornek.cx)));
			const int iYuks   = std::max<int>(12, ornek.cy + 2);
			int yy            = I.top + 4;
			std::string szKalan = m_szIlan;
			if (m_szIlan.empty() && !m_bIlanOdak)
				YaziCiz(FONT_YAZI, "(click here and type your message)", I.left + 6, yy, C_SOLUK);
			while (!szKalan.empty() && yy + iYuks <= I.bottom)
			{
				size_t n = std::min<size_t>(szKalan.size(), static_cast<size_t>(iSatir));
				if (n < szKalan.size())
				{
					const size_t bosluk = szKalan.rfind(' ', n);
					if (bosluk != std::string::npos && bosluk > 0)
						n = bosluk + 1;
				}
				YaziCiz(FONT_YAZI, szKalan.substr(0, n), I.left + 6, yy, C_ILAN);
				szKalan.erase(0, n);
				if (!szKalan.empty())
					yy += iYuks;
			}
			if (m_bIlanOdak && (GetTickCount() / 500) % 2)
			{
				// imlec: son satirin sonunda
				int xs = I.left + 6;
				if (!m_szIlan.empty())
				{
					std::string szSatir = m_szIlan;
					while (szSatir.size() > static_cast<size_t>(iSatir))
					{
						size_t n = static_cast<size_t>(iSatir);
						const size_t b = szSatir.rfind(' ', n);
						if (b != std::string::npos && b > 0)
							n = b + 1;
						szSatir.erase(0, n);
					}
					xs += YaziBoyu(FONT_YAZI, szSatir).cx;
				}
				YaziCiz(FONT_YAZI, "I", xs + 1, yy, C_BEYAZ);
			}
		}
		else
		{
			YaziCiz(FONT_BASLIK, szBaslik, cx, m_rcAlt.top + 8, C_ALTIN, true);
			YaziCiz(FONT_KUCUK, szIpucuSatiri, cx, m_rcAlt.top + 30, C_SOLUK, true);
		}
		if (Icinde(m_rcKapat, ptCur))
			Cerceve(m_rcKapat, C_ALTIN);
	}
	else
	{
		Doldur(P, C_ZEMIN);
		Cerceve(P, C_KENAR);
		Cerceve({ P.left + 2, P.top + 2, P.right - 2, P.bottom - 2 }, 0x80a08040);
		YaziCiz(FONT_BASLIK, szBaslik, cx, P.top + 9, C_ALTIN, true);
	}

	// --- ust 12 kare ---
	int iUzerindeKare = KareBul(ptCur);
	for (int i = 0; i < KARE; i++)
	{
		const RECT& r = m_rcKareler[i];
		if (!m_bResim)
			Doldur(r, C_KARE);
		if (!m_bResim || i == iUzerindeKare)
			Cerceve(r, i == iUzerindeKare ? C_ALTIN : C_KAREK);
		const __Kare& k = m_Kareler[i];
		if (k.iItemID == 0)
			continue;

		if (!(m_eMod == MOD_BAKIS && m_iSurukKare == i))
			IkonCiz(r, k.szIconFN, k.iCount, false);
		if (m_bResim)
		{
			Doldur({ r.left + 1, r.bottom - 13, r.right - 1, r.bottom - 1 }, 0xb0000000);
			YaziCiz(FONT_KUCUK, Para(k.dwPrice), (r.left + r.right) / 2, r.bottom - 14, C_ALTIN, true);
		}
		else
		{
			YaziCiz(FONT_KUCUK, Para(k.dwPrice), (r.left + r.right) / 2, r.bottom + 1, C_ALTIN, true);
		}
	}

	// --- ayrac ---
	if (!m_bResim)
	{
		const int ayracY = m_rcCanta[0].top - 16;
		Doldur({ P.left + PAD, ayracY, P.right - PAD, ayracY + 1 }, 0x80a08040);
		YaziCiz(FONT_KUCUK, szIpucuSatiri, cx, ayracY + 3, C_SOLUK, true);
	}

	// --- canta ---
	int iUzerindeCanta = CantaBul(ptCur);
	for (int i = 0; i < MAX_ITEM_INVENTORY; i++)
	{
		const RECT& r = m_rcCanta[i];
		if (!m_bResim)
			Doldur(r, C_KARE);
		if (!m_bResim || (m_eMod == MOD_KURULUM && i == iUzerindeCanta))
			Cerceve(r, (m_eMod == MOD_KURULUM && i == iUzerindeCanta) ? C_ALTIN : C_KAREK);
		const __IconItemSkill* e = CantaEsya(i);
		if (e == nullptr || (m_eMod == MOD_KURULUM && m_iSurukCanta == i))
			continue;
		IkonCiz(r, e->szIconFN, e->iCount, m_eMod == MOD_KURULUM && CantaKullanimda(i));
	}

	// --- para + dugmeler ---
	const int paraY = m_bResim ? m_rcAlt.bottom - 22 : m_rcCanta[27].bottom + 6;
	YaziCiz(FONT_YAZI, Tr("Para: ") + Para(CGameBase::s_pPlayer->m_InfoExt.iGold), P.right - PAD - 4, paraY, C_ALTIN, false);
	{
		std::string sz = Tr("Para: ") + Para(CGameBase::s_pPlayer->m_InfoExt.iGold);
		(void) sz;
	}

	if (m_eMod == MOD_KURULUM)
		DugmeCiz(m_rcTamam, "Ok", Icinde(m_rcTamam, ptCur));
	DugmeCiz(m_rcIptal, m_eMod == MOD_KURULUM ? "Cancel" : "Close", Icinde(m_rcIptal, ptCur));

	// --- surukleme ---
	if (m_eMod == MOD_KURULUM && m_iSurukCanta >= 0)
	{
		const __IconItemSkill* e = CantaEsya(m_iSurukCanta);
		if (e != nullptr)
			IkonCiz({ ptCur.x - SLOT / 2, ptCur.y - SLOT / 2, ptCur.x + SLOT / 2, ptCur.y + SLOT / 2 }, e->szIconFN, e->iCount, false);
	}
	if (m_eMod == MOD_BAKIS && m_iSurukKare >= 0)
	{
		const __Kare& k = m_Kareler[m_iSurukKare];
		IkonCiz({ ptCur.x - SLOT / 2, ptCur.y - SLOT / 2, ptCur.x + SLOT / 2, ptCur.y + SLOT / 2 }, k.szIconFN, k.iCount, false);
	}

	// --- ipucu ---
	if (m_eGiris == GIRIS_YOK && m_iSurukCanta < 0 && m_iSurukKare < 0)
	{
		std::vector<std::string> satirlar;
		if (iUzerindeKare >= 0 && m_Kareler[iUzerindeKare].iItemID != 0)
		{
			const __Kare& k = m_Kareler[iUzerindeKare];
			satirlar.push_back(k.szName);
			satirlar.push_back(Tr(fmt::format("Adet: {}", k.iCount)));
			satirlar.push_back(Tr("Birim fiyat: ") + Para(k.dwPrice));
			if (k.iCount > 1)
				satirlar.push_back(Tr("Toplam: ") + Para(static_cast<int64_t>(k.dwPrice) * k.iCount));
			satirlar.push_back(Tr(m_eMod == MOD_KURULUM ? "(tıkla: çantaya geri al)" : "(sürükle ya da çift tıkla: satın al)"));
		}
		else if (iUzerindeCanta >= 0 && CantaEsya(iUzerindeCanta) != nullptr)
		{
			const __IconItemSkill* e = CantaEsya(iUzerindeCanta);
			std::string szIcon, szName;
			bool bSayili = false;
			EsyaBilgi(e->GetItemID(), szIcon, szName, bSayili);
			satirlar.push_back(szName);
			if (e->iCount > 1)
				satirlar.push_back(Tr(fmt::format("Adet: {}", e->iCount)));
		}

		// Myko: ustteki karelerde oyunun kendi esya bilgi penceresi de acilir (fiyat kutusu solda)
		bool bSola = false;
		if (iUzerindeKare >= 0 && m_Kareler[iUzerindeKare].iItemID != 0)
		{
			const __Kare& k = m_Kareler[iUzerindeKare];
			EsyaIpucu(k.iItemID, k.iCount, k.iDurability, ptCur, k.dwPrice);
			bSola = true;
		}

		if (!satirlar.empty())
		{
			int w = 0, h = 8;
			for (const std::string& s : satirlar)
			{
				SIZE sz = YaziBoyu(FONT_YAZI, s);
				w       = std::max<int>(w, sz.cx);
				h      += sz.cy + 2;
			}
			int x = ptCur.x + 16, y = ptCur.y + 16;
			if (bSola || x + w + 16 > static_cast<int>(CN3Base::s_CameraData.vp.Width))
				x = std::max<int>(0, ptCur.x - w - 36);
			RECT r = { x, y, x + w + 16, y + h };
			Doldur(r, 0xf0101010);
			Cerceve(r, C_KENAR);
			int yy = y + 4;
			for (size_t i = 0; i < satirlar.size(); i++)
			{
				YaziCiz(FONT_YAZI, satirlar[i], x + 8, yy, i == 0 ? C_ALTIN : C_YAZI);
				yy += YaziBoyu(FONT_YAZI, satirlar[i]).cy + 2;
			}
		}
	}

	// --- sayi girisi kutusu ---
	if (m_eGiris != GIRIS_YOK)
	{
		Doldur(P, 0x80000000);
		const RECT& G = m_rcGiris;
		const int gx  = (G.left + G.right) / 2;
		const float s = static_cast<float>(G.right - G.left) / GR_W;

		RECT rcKutu {};
		int ySoru = 0;
		if (m_bGirisResmi)
		{
			// Myko: oyuncunun cizdigi giris kutusu (coin ikonu + siyah yazi alani + 2 dugme)
			CN3Texture* pTex = Ikon(GIRIS_RESMI);
			Dortgen(pTex->Get(), (float) G.left, (float) G.top, (float) G.right, (float) G.bottom, 0, 0, 1, 1, 0xffffffff);
			rcKutu = { G.left + static_cast<int>(GR_ALAN_L * s), G.top + static_cast<int>(GR_ALAN_T * s),
				G.left + static_cast<int>(GR_ALAN_R * s), G.top + static_cast<int>(GR_ALAN_B * s) };
			ySoru  = G.top + static_cast<int>(GR_SORU_Y * s);
		}
		else
		{
			Doldur(G, 0xf81a1612);
			Cerceve(G, C_ALTIN);
			rcKutu = { G.left + 30, G.top + 32, G.right - 30, G.top + 56 };
			ySoru  = G.top + 18;
		}

		auto Dugme = [&](const RECT& rc, const std::string& sz)
		{
			const bool bUzerinde = Icinde(rc, ptCur);
			if (!m_bGirisResmi)
			{
				DugmeCiz(rc, sz, bUzerinde);
				return;
			}
			if (bUzerinde)
				Doldur(rc, 0x28ffffff);
			const SIZE t = YaziBoyu(FONT_BASLIK, sz);
			YaziCiz(FONT_BASLIK, sz, (rc.left + rc.right) / 2, (rc.top + rc.bottom - t.cy) / 2, bUzerinde ? C_BEYAZ : C_ALTIN, true);
		};
		auto Orta = [&](int iSize, const std::string& sz, int yOrta, D3DCOLOR c)
		{
			const SIZE t = YaziBoyu(iSize, sz);
			YaziCiz(iSize, sz, gx, yOrta - t.cy / 2, c, true);
		};

		if (m_eGiris == GIRIS_ONAY && m_iHedefKare >= 0)
		{
			const __Kare& k      = m_Kareler[m_iHedefKare];
			const int64_t toplam = static_cast<int64_t>(k.dwPrice) * m_iGirisAdet;
			Orta(FONT_YAZI, k.szName + Tr(fmt::format("  x{}", m_iGirisAdet)), ySoru, C_ALTIN);
			Orta(FONT_YAZI, "Do you want to buy it?", ySoru + 16, C_YAZI);
			Orta(FONT_BASLIK, Para(toplam) + " coins", (rcKutu.top + rcKutu.bottom) / 2, C_BEYAZ);
			Dugme(m_rcGirisTamam, "Confirm");
			Dugme(m_rcGirisIptal, "Cancel");

			// Myko: alirken de esyanin bilgi penceresi + altinda fiyat kutusu
			EsyaIpucu(k.iItemID, m_iGirisAdet, k.iDurability, POINT { G.right + 8, G.top }, k.dwPrice);
		}
		else
		{
			std::string szSoru;
			if (m_eGiris == GIRIS_ADET)
				szSoru = fmt::format("Please specify the amount. (max {})", m_iGirisEnCok);
			else if (m_eGiris == GIRIS_FIYAT)
				szSoru = "Please set a price.";
			Orta(FONT_YAZI, szSoru, ySoru, C_YAZI);

			if (!m_bGirisResmi)
			{
				Doldur(rcKutu, 0xff000000);
				Cerceve(rcKutu, C_KAREK);
			}
			int64_t v = 0;
			for (char c : m_szGiris)
				v = std::min<int64_t>(v * 10 + (c - '0'), 2100000000);
			// Myko: bos iken yanip sonen "I" imleci; rakam girilince kaybolur
			if (m_szGiris.empty())
			{
				if ((GetTickCount() / 500) % 2)
					Orta(FONT_BASLIK, "I", (rcKutu.top + rcKutu.bottom) / 2, C_BEYAZ);
			}
			else
				Orta(FONT_BASLIK, Para(v), (rcKutu.top + rcKutu.bottom) / 2, C_BEYAZ);
			Dugme(m_rcGirisTamam, "Confirm");
			Dugme(m_rcGirisIptal, "Cancel");
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Myko: parti penceresindeki X dugmesi -> "partiden ayrilmak istiyor musunuz?"

namespace
{
bool MykoPartiXYeri(CUIPartyOrForce* pParty, RECT& rc)
{
	if (pParty == nullptr || !pParty->IsVisible() || pParty->MemberCount() <= 0)
		return false;

	const RECT r = pParty->GetRegion();
	constexpr int X = 18;
	if (r.top >= X + 2)
		rc = { r.right - X, r.top - X - 2, r.right, r.top - 2 };
	else
		rc = { r.left - X - 2, r.top, r.left - 2, r.top + X };
	return true;
}
} // namespace

void CGameProcMain::MykoPartiXCiz()
{
	RECT rc {};
	if (m_pMykoPazar == nullptr || !MykoPartiXYeri(m_pUIPartyOrForce, rc))
		return;

	m_pMykoPazar->DisDugme(rc, "X", Icinde(rc, s_pLocalInput->MouseGetPos()));
}

bool CGameProcMain::MykoPartiXTikla(const POINT& pt)
{
	RECT rc {};
	if (!MykoPartiXYeri(m_pUIPartyOrForce, rc) || !Icinde(rc, pt))
		return false;

	bool bLider = false, bUye = false;
	int iSira            = -1;
	CPlayerBase* pTarget = nullptr;
	PartyOrForceConditionGet(bLider, bUye, iSira, pTarget);

	const char* szSoru = (bLider && m_pUIPartyOrForce->MemberCount() >= 2)
							 ? "Partiden ayrılmak istiyor musunuz? (Lider ayrılırsa parti dağılır.)"
							 : "Partiden ayrılmak istiyor musunuz?";
	MessageBoxPost(Tr(szSoru), "", MB_YESNO, BEHAVIOR_MYKO_PARTI_AYRIL);
	return true;
}

void CGameProcMain::MykoPartidenAyril()
{
	if (m_pUIPartyOrForce == nullptr || m_pUIPartyOrForce->MemberCount() <= 0)
		return;

	bool bLider = false, bUye = false;
	int iSira            = -1;
	CPlayerBase* pTarget = nullptr;
	PartyOrForceConditionGet(bLider, bUye, iSira, pTarget);

	uint8_t buf[8];
	int i = 0;
	CAPISocket::MP_AddByte(buf, i, WIZ_PARTY);
	if (bLider || m_pUIPartyOrForce->MemberCount() <= 1)
	{
		CAPISocket::MP_AddByte(buf, i, N3_SP_PARTY_OR_FORCE_DESTROY);
	}
	else
	{
		CAPISocket::MP_AddByte(buf, i, N3_SP_PARTY_OR_FORCE_REMOVE);
		CAPISocket::MP_AddShort(buf, i, static_cast<int16_t>(s_pPlayer->IDNumber()));
	}
	Gonder(buf, i);

	// tek basina (davet bekleyen) lider: sunucuda parti olmayabilir, pencereyi yine de kapat
	if (m_pUIPartyOrForce->MemberCount() <= 1)
	{
		m_pUIPartyOrForce->MemberDestroy();
		UpdateUI_PartyOrForceButtons();
	}
}
