// MykoDropPanel.cpp: can barindaki "D" dugmesi ve drop listesi penceresi.

#include "StdAfx.h"
#include "MykoDropPanel.h"
#include "LocalInput.h"
#include "resource.h"

#include <N3Base/DFont.h>
#include <N3Base/N3Base.h>
#include <N3Base/N3Texture.h>
#include <N3Base/N3UIDef.h>
#include <N3Base/N3UIImage.h>

#include <algorithm>
#include <cmath>

namespace
{
constexpr int PANEL_W          = 280;
constexpr int COLS             = 5;
constexpr int SLOT             = 44;
constexpr int SLOT_GAP         = 4;
constexpr int LABEL_H          = 14;
constexpr int ROW_STEP         = SLOT + LABEL_H + 4;
constexpr int MAIN_TOP         = 74;  // ana ekranda slotlarin basladigi y (pencereye gore)
constexpr int GROUP_TOP        = 128; // grup ekraninda slotlarin basladigi y
constexpr int BOTTOM_SPACE     = 36;  // en alttaki ipucu yazisi + cerceve
constexpr int MIN_PANEL_H      = 210;

constexpr int FONT_TITLE       = 11;
constexpr int FONT_TEXT        = 9;
constexpr int FONT_SMALL       = 8;

constexpr D3DCOLOR COLOR_GOLD  = 0xffffd27a;
constexpr D3DCOLOR COLOR_TEXT  = 0xffe8e0d0;
constexpr D3DCOLOR COLOR_DIM   = 0xff9a8f80;
constexpr D3DCOLOR COLOR_WHITE = 0xffffffff;

const char* const FONT_NAME    = "Open Sans SemiBold";

// Gomulu dokular
enum e_Tex
{
	TEX_PANEL_MAIN = 0,
	TEX_PANEL_GROUP,
	TEX_SLOT,
	TEX_GROUP_ICON,
	TEX_BTN_D,
	TEX_BTN_BACK,
	TEX_GLYPH_D,
	TEX_COUNT
};

constexpr int TEX_RES_IDS[TEX_COUNT] = { IDR_MYKO_PANEL_MAIN, IDR_MYKO_PANEL_GROUP, IDR_MYKO_SLOT, IDR_MYKO_GROUP_ICON,
	IDR_MYKO_BTN_D, IDR_MYKO_BTN_BACK, IDR_MYKO_GLYPH_D };

LPDIRECT3DTEXTURE9 s_pTex[TEX_COUNT] = {};
bool s_bTexTried[TEX_COUNT]          = {};
HANDLE s_hFontRes                    = nullptr;
bool s_bFontTried                    = false;

bool GetResource(int iResID, const void*& pData, DWORD& dwSize)
{
	HMODULE hModule = ::GetModuleHandle(nullptr);
	HRSRC hRes      = ::FindResource(hModule, MAKEINTRESOURCE(iResID), RT_RCDATA);
	if (hRes == nullptr)
		return false;

	HGLOBAL hData = ::LoadResource(hModule, hRes);
	if (hData == nullptr)
		return false;

	pData  = ::LockResource(hData);
	dwSize = ::SizeofResource(hModule, hRes);
	return pData != nullptr && dwSize > 0;
}

LPDIRECT3DTEXTURE9 GetTex(int iTex)
{
	if (iTex < 0 || iTex >= TEX_COUNT || CN3Base::s_lpD3DDev == nullptr)
		return nullptr;

	if (s_pTex[iTex] == nullptr && !s_bTexTried[iTex])
	{
		s_bTexTried[iTex]  = true;

		const void* pData  = nullptr;
		DWORD dwSize       = 0;
		if (!GetResource(TEX_RES_IDS[iTex], pData, dwSize))
			return nullptr;

		HRESULT hr = D3DXCreateTextureFromFileInMemoryEx(CN3Base::s_lpD3DDev, pData, dwSize, D3DX_DEFAULT, D3DX_DEFAULT,
			D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_TRIANGLE, D3DX_FILTER_BOX, 0, nullptr, nullptr,
			&s_pTex[iTex]);
		if (FAILED(hr))
			s_pTex[iTex] = nullptr;
	}

	return s_pTex[iTex];
}

void ReleaseTextures()
{
	for (int i = 0; i < TEX_COUNT; i++)
	{
		if (s_pTex[i] != nullptr)
			s_pTex[i]->Release();
		s_pTex[i]      = nullptr;
		s_bTexTried[i] = false;
	}
}

/// Open Sans SemiBold'u sadece bu oyun icin yukler (Windows'a kurmaz).
/// Yuklenemezse Windows kendiliginden benzer bir yazi tipi secer; oyun hata vermez.
void EnsureFontLoaded()
{
	if (s_bFontTried)
		return;

	s_bFontTried      = true;

	const void* pData = nullptr;
	DWORD dwSize      = 0;
	if (!GetResource(IDR_MYKO_FONT, pData, dwSize))
		return;

	DWORD dwFonts = 0;
	s_hFontRes    = ::AddFontMemResourceEx(const_cast<void*>(pData), dwSize, nullptr, &dwFonts);
}

/// Kaynak koddaki UTF-8 Turkce yaziyi oyunun kullandigi ANSI kod sayfasina cevirir.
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

std::string Percent(double fPercent)
{
	if (fPercent > 0.0 && fPercent < 0.01)
		return fmt::format("%{:.3f}", fPercent);

	if (fPercent >= 100.0)
		return "%100";

	return fmt::format("%{:.2f}", fPercent);
}

bool IsIn(const RECT& rc, const POINT& pt)
{
	return pt.x >= rc.left && pt.x < rc.right && pt.y >= rc.top && pt.y < rc.bottom;
}

struct RenderStateBackup
{
	DWORD dwZ = 0, dwFog = 0, dwAlpha = 0, dwSrcBlend = 0, dwDestBlend = 0, dwAlphaTest = 0, dwCull = 0;
	DWORD dwCOP = 0, dwCA1 = 0, dwCA2 = 0, dwAOP = 0, dwAA1 = 0, dwAA2 = 0, dwFVF = 0;
	DWORD dwMin = 0, dwMag = 0, dwMip = 0, dwAddrU = 0, dwAddrV = 0;
	IDirect3DBaseTexture9* pTex = nullptr;

	RenderStateBackup()
	{
		auto* dev = CN3Base::s_lpD3DDev;
		dev->GetRenderState(D3DRS_ZENABLE, &dwZ);
		dev->GetRenderState(D3DRS_FOGENABLE, &dwFog);
		dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlpha);
		dev->GetRenderState(D3DRS_SRCBLEND, &dwSrcBlend);
		dev->GetRenderState(D3DRS_DESTBLEND, &dwDestBlend);
		dev->GetRenderState(D3DRS_ALPHATESTENABLE, &dwAlphaTest);
		dev->GetRenderState(D3DRS_CULLMODE, &dwCull);
		dev->GetTextureStageState(0, D3DTSS_COLOROP, &dwCOP);
		dev->GetTextureStageState(0, D3DTSS_COLORARG1, &dwCA1);
		dev->GetTextureStageState(0, D3DTSS_COLORARG2, &dwCA2);
		dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &dwAOP);
		dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &dwAA1);
		dev->GetTextureStageState(0, D3DTSS_ALPHAARG2, &dwAA2);
		dev->GetSamplerState(0, D3DSAMP_MINFILTER, &dwMin);
		dev->GetSamplerState(0, D3DSAMP_MAGFILTER, &dwMag);
		dev->GetSamplerState(0, D3DSAMP_MIPFILTER, &dwMip);
		dev->GetSamplerState(0, D3DSAMP_ADDRESSU, &dwAddrU);
		dev->GetSamplerState(0, D3DSAMP_ADDRESSV, &dwAddrV);
		dev->GetTexture(0, &pTex);
		dev->GetFVF(&dwFVF);

		dev->SetRenderState(D3DRS_ZENABLE, FALSE);
		dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
		dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	}

	~RenderStateBackup()
	{
		auto* dev = CN3Base::s_lpD3DDev;
		dev->SetRenderState(D3DRS_ZENABLE, dwZ);
		dev->SetRenderState(D3DRS_FOGENABLE, dwFog);
		dev->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlpha);
		dev->SetRenderState(D3DRS_SRCBLEND, dwSrcBlend);
		dev->SetRenderState(D3DRS_DESTBLEND, dwDestBlend);
		dev->SetRenderState(D3DRS_ALPHATESTENABLE, dwAlphaTest);
		dev->SetRenderState(D3DRS_CULLMODE, dwCull);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, dwCOP);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, dwCA1);
		dev->SetTextureStageState(0, D3DTSS_COLORARG2, dwCA2);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, dwAOP);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, dwAA1);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, dwAA2);
		dev->SetSamplerState(0, D3DSAMP_MINFILTER, dwMin);
		dev->SetSamplerState(0, D3DSAMP_MAGFILTER, dwMag);
		dev->SetSamplerState(0, D3DSAMP_MIPFILTER, dwMip);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSU, dwAddrU);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSV, dwAddrV);
		dev->SetTexture(0, pTex);
		if (pTex != nullptr)
			pTex->Release();
		dev->SetFVF(dwFVF);
	}

	RenderStateBackup(const RenderStateBackup&)            = delete;
	RenderStateBackup& operator=(const RenderStateBackup&) = delete;
};

/// Dokulu dortgen. tex == nullptr ise duz renkli dortgen cizer.
void DrawQuad(LPDIRECT3DTEXTURE9 tex, float l, float t, float r, float b, float u0, float v0, float u1, float v1,
	D3DCOLOR color)
{
	auto* dev = CN3Base::s_lpD3DDev;
	if (dev == nullptr)
		return;

	// D3D9 piksel merkezi duzeltmesi
	l -= 0.5f;
	t -= 0.5f;
	r -= 0.5f;
	b -= 0.5f;

	__VertexTransformed v[4];
	v[0].Set(l, t, UI_DEFAULT_Z, UI_DEFAULT_RHW, color, u0, v0);
	v[1].Set(r, t, UI_DEFAULT_Z, UI_DEFAULT_RHW, color, u1, v0);
	v[2].Set(l, b, UI_DEFAULT_Z, UI_DEFAULT_RHW, color, u0, v1);
	v[3].Set(r, b, UI_DEFAULT_Z, UI_DEFAULT_RHW, color, u1, v1);

	RenderStateBackup backup;
	if (tex != nullptr)
	{
		dev->SetTexture(0, tex);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	}
	else
	{
		dev->SetTexture(0, nullptr);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	}

	dev->SetFVF(FVF_TRANSFORMED);
	dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(__VertexTransformed));
}

void DrawRect(LPDIRECT3DTEXTURE9 tex, const RECT& rc, D3DCOLOR color = 0xffffffff)
{
	DrawQuad(tex, (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void FillRect(const RECT& rc, D3DCOLOR color)
{
	DrawQuad(nullptr, (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, 0, 0, 0, 0, color);
}

void FrameRect(const RECT& rc, D3DCOLOR color)
{
	FillRect({ rc.left, rc.top, rc.right, rc.top + 1 }, color);
	FillRect({ rc.left, rc.bottom - 1, rc.right, rc.bottom }, color);
	FillRect({ rc.left, rc.top, rc.left + 1, rc.bottom }, color);
	FillRect({ rc.right - 1, rc.top, rc.right, rc.bottom }, color);
}
} // namespace

//////////////////////////////////////////////////////////////////////////
// D dugmesi

void CMykoDropButton::Render()
{
	if (!m_bVisible)
		return;

	int iState = 0;
	switch (m_eState)
	{
		case UI_STATE_BUTTON_ON:
			iState = 1;
			break;

		case UI_STATE_BUTTON_DOWN:
		case UI_STATE_BUTTON_DOWN_2CHECKDOWN:
		case UI_STATE_BUTTON_DOWN_2CHECKUP:
			iState = 2;
			break;

		default:
			iState = 0;
			break;
	}

	CN3UIImage* pImg = nullptr;
	if (iState == 2)
		pImg = m_ImageRef[BS_DOWN];
	else if (iState == 1)
		pImg = m_ImageRef[BS_ON];
	if (pImg == nullptr)
		pImg = m_ImageRef[BS_NORMAL];

	CMykoDropPanel::RenderDButton(m_rcRegion, iState, pImg);
}

void CMykoDropPanel::RenderDButton(const RECT& rc, int iState, CN3UIImage* pRefImg)
{
	// 1) P dugmesinin kendi resmi varsa: harfin olmadigi kenar ve zemin seritlerinden 9 parca ciz,
	//    boylece mavi zemin, kenar ve basma / uzerine gelme gorunumu Q / P ile birebir ayni olur.
	CN3Texture* pRefTex = (pRefImg != nullptr) ? pRefImg->GetTex() : nullptr;
	if (pRefTex != nullptr && pRefTex->Get() != nullptr)
	{
		LPDIRECT3DTEXTURE9 t   = pRefTex->Get();
		const __FLOAT_RECT uv  = *pRefImg->GetUVRect();
		constexpr float EDGE   = 0.13f; // kenar kalinligi (dugme boyuna oranla)
		constexpr float STRIP  = 0.04f; // zemin icin kullanilan harfsiz serit

		const float x0         = (float) rc.left;
		const float y0         = (float) rc.top;
		const float x1         = (float) rc.right;
		const float y1         = (float) rc.bottom;
		const float c          = std::max(1.0f, std::round(std::min(x1 - x0, y1 - y0) * EDGE));
		const float cu         = (uv.right - uv.left) * EDGE;
		const float cv         = (uv.bottom - uv.top) * EDGE;
		const float su         = (uv.right - uv.left) * STRIP;
		const D3DCOLOR white   = 0xffffffff;

		// koseler
		DrawQuad(t, x0, y0, x0 + c, y0 + c, uv.left, uv.top, uv.left + cu, uv.top + cv, white);
		DrawQuad(t, x1 - c, y0, x1, y0 + c, uv.right - cu, uv.top, uv.right, uv.top + cv, white);
		DrawQuad(t, x0, y1 - c, x0 + c, y1, uv.left, uv.bottom - cv, uv.left + cu, uv.bottom, white);
		DrawQuad(t, x1 - c, y1 - c, x1, y1, uv.right - cu, uv.bottom - cv, uv.right, uv.bottom, white);
		// ust / alt kenar (soldaki harfsiz seritten uzatilir)
		DrawQuad(t, x0 + c, y0, x1 - c, y0 + c, uv.left + cu, uv.top, uv.left + cu + su, uv.top + cv, white);
		DrawQuad(t, x0 + c, y1 - c, x1 - c, y1, uv.left + cu, uv.bottom - cv, uv.left + cu + su, uv.bottom, white);
		// sol / sag kenar
		DrawQuad(t, x0, y0 + c, x0 + c, y1 - c, uv.left, uv.top + cv, uv.left + cu, uv.bottom - cv, white);
		DrawQuad(t, x1 - c, y0 + c, x1, y1 - c, uv.right - cu, uv.top + cv, uv.right, uv.bottom - cv, white);
		// zemin
		DrawQuad(t, x0 + c, y0 + c, x1 - c, y1 - c, uv.left + cu, uv.top + cv, uv.left + cu + su, uv.bottom - cv, white);

		// "D" harfi (Q / P gibi beyaz, koyu kenarli). Basiliyken 1 piksel kayar.
		LPDIRECT3DTEXTURE9 glyph = GetTex(TEX_GLYPH_D);
		if (glyph != nullptr)
		{
			float o = (iState == 2) ? 1.0f : 0.0f;
			DrawQuad(glyph, x0 + o, y0 + o, x1 + o, y1 + o, 0.0f, 0.0f, 1.0f, 1.0f, white);
		}

		return;
	}

	// 2) P bulunamadiysa kendi atlasimiz.
	LPDIRECT3DTEXTURE9 tex = GetTex(TEX_BTN_D);
	if (tex == nullptr)
	{
		// Doku yuklenemezse yine de gorunur ve tiklanabilir olsun.
		FillRect(rc, iState == 2 ? 0xd0201008 : (iState == 1 ? 0xd0705010 : 0xc0302010));
		FrameRect(rc, 0xffe0b040);
		return;
	}

	// Atlas: normal | uzerinde | basili
	float u0 = iState / 3.0f;
	DrawQuad(tex, (float) rc.left, (float) rc.top, (float) rc.right, (float) rc.bottom, u0, 0.0f, u0 + 1.0f / 3.0f, 1.0f,
		0xffffffff);
}

//////////////////////////////////////////////////////////////////////////
// Drop penceresi

CMykoDropPanel::CMykoDropPanel()
{
	m_bOpen          = false;
	m_eView          = VIEW_MAIN;
	m_eState         = STATE_NO_TARGET;
	m_iGroupEntry    = -1;
	m_iLoadingTarget = -1;
	m_rcPanel        = {};
	m_rcBack         = {};
	m_rcGroupIcon    = {};
	m_iContentTop    = MAIN_TOP;
}

CMykoDropPanel::~CMykoDropPanel()
{
	Release();
}

void CMykoDropPanel::Release()
{
	ClearTextCache();

	for (auto& [szFN, pTex] : m_Icons)
	{
		if (pTex != nullptr)
			CN3Base::s_MngTex.Delete(&pTex);
	}
	m_Icons.clear();

	ReleaseTextures();
}

void CMykoDropPanel::ClearTextCache()
{
	for (auto& [key, pFont] : m_Texts)
		delete pFont;
	m_Texts.clear();
}

bool CMykoDropPanel::Toggle()
{
	if (m_bOpen)
	{
		Close();
		return false;
	}

	m_bOpen       = true;
	m_eView       = VIEW_MAIN;
	m_iGroupEntry = -1;
	return true;
}

void CMykoDropPanel::Close()
{
	m_bOpen       = false;
	m_eView       = VIEW_MAIN;
	m_iGroupEntry = -1;
}

void CMykoDropPanel::SetLoading(int iTargetID, const std::string& szMobName)
{
	m_eState         = STATE_LOADING;
	m_iLoadingTarget = iTargetID;
	m_szLoadingName  = szMobName;
	m_eView          = VIEW_MAIN;
	m_iGroupEntry    = -1;
}

void CMykoDropPanel::SetData(const __MykoDropData& data)
{
	m_Data           = data;
	m_eState         = STATE_READY;
	m_iLoadingTarget = -1;
	m_eView          = VIEW_MAIN;
	m_iGroupEntry    = -1;

	// Eski yazilarin dokulari birikmesin.
	if (m_Texts.size() > 200)
		ClearTextCache();
}

bool CMykoDropPanel::HasDataFor(int iTargetID) const
{
	return m_eState == STATE_READY && m_Data.iTargetID == iTargetID;
}

bool CMykoDropPanel::IsLoadingFor(int iTargetID) const
{
	return m_eState == STATE_LOADING && m_iLoadingTarget == iTargetID;
}

CDFont* CMykoDropPanel::Text(int iSize, const std::string& szText)
{
	if (CN3Base::s_lpD3DDev == nullptr || szText.empty())
		return nullptr;

	auto key = std::make_pair(iSize, szText);
	auto it  = m_Texts.find(key);
	if (it != m_Texts.end())
		return it->second;

	EnsureFontLoaded();

	CDFont* pFont = new CDFont(FONT_NAME, iSize);
	pFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
	pFont->RestoreDeviceObjects();
	pFont->SetText(szText);
	m_Texts[key] = pFont;
	return pFont;
}

SIZE CMykoDropPanel::TextSize(int iSize, const std::string& szText)
{
	CDFont* pFont = Text(iSize, szText);
	if (pFont == nullptr)
		return { 0, 0 };

	return pFont->GetSize();
}

void CMykoDropPanel::DrawText(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bCenter)
{
	CDFont* pFont = Text(iSize, szText);
	if (pFont == nullptr)
		return;

	if (bCenter)
		x -= pFont->GetSize().cx / 2;

	// Golge + yazi
	pFont->DrawText(static_cast<float>(x + 1), static_cast<float>(y + 1), 0xc0000000, 0);
	pFont->DrawText(static_cast<float>(x), static_cast<float>(y), color, 0);
}

CN3Texture* CMykoDropPanel::IconTex(const std::string& szFN)
{
	if (szFN.empty())
		return nullptr;

	auto it = m_Icons.find(szFN);
	if (it != m_Icons.end())
		return it->second;

	CN3Texture* pTex = CN3Base::s_MngTex.Get(szFN);
	m_Icons[szFN]    = pTex;
	return pTex;
}

void CMykoDropPanel::Layout(const RECT& rcDButton)
{
	const int iScreenW = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int iScreenH = static_cast<int>(CN3Base::s_CameraData.vp.Height);

	int iCount         = 0;
	bool bMessage      = false;
	if (m_eView == VIEW_GROUP && m_iGroupEntry >= 0 && m_iGroupEntry < static_cast<int>(m_Data.Entries.size()))
	{
		iCount   = static_cast<int>(m_Data.Entries[m_iGroupEntry].GroupItems.size());
		bMessage = (iCount == 0);
	}
	else
	{
		iCount   = (m_eState == STATE_READY) ? static_cast<int>(m_Data.Entries.size()) : 0;
		bMessage = (iCount == 0);
	}

	m_iContentTop = (m_eView == VIEW_GROUP) ? GROUP_TOP : MAIN_TOP;

	int iRows     = (iCount + COLS - 1) / COLS;
	int iH        = m_iContentTop + (bMessage ? 40 : iRows * ROW_STEP) + BOTTOM_SPACE;
	iH            = std::max(iH, MIN_PANEL_H);
	iH            = std::min(iH, std::max(MIN_PANEL_H, iScreenH - 8));

	// D dugmesinin altina ac, ekrandan tasmasin.
	int x         = rcDButton.left;
	int y         = rcDButton.bottom + 6;
	if (rcDButton.right <= rcDButton.left)
	{
		x = 8;
		y = 120;
	}

	x                = std::clamp(x, 4, std::max(4, iScreenW - PANEL_W - 4));
	y                = std::clamp(y, 4, std::max(4, iScreenH - iH - 4));

	m_rcPanel        = { x, y, x + PANEL_W, y + iH };

	// Grup penceresi gorselindeki sol ust kare = geri dugmesi
	m_rcBack         = { x + 14, y + 20, x + 90, y + 95 };
	m_rcGroupIcon    = { x + PANEL_W / 2 - 32, y + 24, x + PANEL_W / 2 + 32, y + 88 };

	BuildSlots();
}

void CMykoDropPanel::BuildSlots()
{
	m_Slots.clear();

	int iCount = 0;
	bool bGroup = (m_eView == VIEW_GROUP && m_iGroupEntry >= 0 && m_iGroupEntry < static_cast<int>(m_Data.Entries.size()));
	if (bGroup)
		iCount = static_cast<int>(m_Data.Entries[m_iGroupEntry].GroupItems.size());
	else if (m_eState == STATE_READY)
		iCount = static_cast<int>(m_Data.Entries.size());

	const int iRowW = COLS * SLOT + (COLS - 1) * SLOT_GAP;
	const int iLeft = m_rcPanel.left + (PANEL_W - iRowW) / 2;
	const int iTop  = m_rcPanel.top + m_iContentTop;

	for (int i = 0; i < iCount; i++)
	{
		int iCol  = i % COLS;
		int iRow  = i / COLS;

		__Slot s {};
		s.rc.left   = iLeft + iCol * (SLOT + SLOT_GAP);
		s.rc.top    = iTop + iRow * ROW_STEP;
		s.rc.right  = s.rc.left + SLOT;
		s.rc.bottom = s.rc.top + SLOT;
		if (s.rc.bottom > m_rcPanel.bottom - BOTTOM_SPACE + 10)
			break; // ekrana sigmadi

		s.iEntry     = bGroup ? m_iGroupEntry : i;
		s.iGroupItem = bGroup ? i : -1;
		m_Slots.push_back(s);
	}
}

int CMykoDropPanel::HitSlot(const POINT& pt) const
{
	for (size_t i = 0; i < m_Slots.size(); i++)
	{
		if (IsIn(m_Slots[i].rc, pt))
			return static_cast<int>(i);
	}

	return -1;
}

uint32_t CMykoDropPanel::CaptureMouse(uint32_t dwMouseFlags, const POINT& ptCur, const RECT& rcDButton)
{
	if (!m_bOpen)
		return 0;

	constexpr uint32_t LeftFlags  = MOUSE_LBCLICK | MOUSE_LBCLICKED | MOUSE_LBDOWN | MOUSE_LBDBLCLK;
	constexpr uint32_t RightFlags = MOUSE_RBCLICK | MOUSE_RBCLICKED | MOUSE_RBDOWN | MOUSE_RBDBLCLK;

	// D dugmesinin kendisi: dugme ac/kapa yapsin (basma efektiyle).
	if (IsIn(rcDButton, ptCur))
		return 0;

	Layout(rcDButton);

	if (!IsIn(m_rcPanel, ptCur))
	{
		// Pencere disinda bos bir yere tiklandi: kapat.
		if (dwMouseFlags & MOUSE_LBCLICK)
		{
			Close();
			return LeftFlags;
		}

		return 0;
	}

	// Pencerenin uzerindeki tiklar alttaki oyuna / pencerelere gitmesin.
	if (dwMouseFlags & MOUSE_LBCLICK)
	{
		if (m_eView == VIEW_GROUP && IsIn(m_rcBack, ptCur))
		{
			m_eView       = VIEW_MAIN;
			m_iGroupEntry = -1;
			return LeftFlags | RightFlags;
		}

		int iSlot = HitSlot(ptCur);
		if (iSlot >= 0)
		{
			const __Slot& s = m_Slots[iSlot];
			if (m_eView == VIEW_MAIN && s.iEntry >= 0 && s.iEntry < static_cast<int>(m_Data.Entries.size())
				&& m_Data.Entries[s.iEntry].iKind == 1)
			{
				m_eView       = VIEW_GROUP;
				m_iGroupEntry = s.iEntry;
			}

			return LeftFlags | RightFlags;
		}

		if (m_eView == VIEW_GROUP && IsIn(m_rcGroupIcon, ptCur))
			return LeftFlags | RightFlags;

		// Pencerenin bos bir yeri: kapat.
		Close();
	}

	return LeftFlags | RightFlags;
}

void CMykoDropPanel::RenderPanelBg(bool bGroup)
{
	LPDIRECT3DTEXTURE9 tex = GetTex(bGroup ? TEX_PANEL_GROUP : TEX_PANEL_MAIN);
	if (tex == nullptr)
	{
		FillRect(m_rcPanel, 0xe0101010);
		FrameRect(m_rcPanel, 0xffe0b040);
		return;
	}

	// Dikey 3 parca: ust (kose suslemeleri, sol ust kare) ve alt sabit, orta uzar.
	constexpr float V_TOP      = 0.30f;
	constexpr float V_BOTTOM   = 0.82f;
	constexpr float TEX_H_PX   = 768.0f * (PANEL_W / 512.0f); // dogal yukseklik

	float l                    = (float) m_rcPanel.left;
	float r                    = (float) m_rcPanel.right;
	float t                    = (float) m_rcPanel.top;
	float b                    = (float) m_rcPanel.bottom;
	float fH                   = b - t;

	float fTop                 = TEX_H_PX * V_TOP;
	float fBottom              = TEX_H_PX * (1.0f - V_BOTTOM);
	if (fTop + fBottom > fH)
	{
		float fScale  = fH / (fTop + fBottom);
		fTop         *= fScale;
		fBottom      *= fScale;
	}

	DrawQuad(tex, l, t, r, t + fTop, 0.0f, 0.0f, 1.0f, V_TOP, 0xffffffff);
	DrawQuad(tex, l, t + fTop, r, b - fBottom, 0.0f, V_TOP, 1.0f, V_BOTTOM, 0xffffffff);
	DrawQuad(tex, l, b - fBottom, r, b, 0.0f, V_BOTTOM, 1.0f, 1.0f, 0xffffffff);
}

void CMykoDropPanel::RenderSlotIcon(const RECT& rc, bool bGroupIcon, const std::string& szIconFN, int iCount, bool bHover)
{
	if (bGroupIcon)
	{
		DrawRect(GetTex(TEX_GROUP_ICON), rc);
	}
	else
	{
		DrawRect(GetTex(TEX_SLOT), rc);

		CN3Texture* pIcon = IconTex(szIconFN);
		RECT rcIcon       = { rc.left + 6, rc.top + 6, rc.right - 6, rc.bottom - 6 };
		if (pIcon != nullptr && pIcon->Get() != nullptr)
		{
			constexpr float UV = 45.0f / 64.0f; // oyunun esya ikonlari 64x64 dokunun 45x45'i
			DrawQuad(pIcon->Get(), (float) rcIcon.left, (float) rcIcon.top, (float) rcIcon.right, (float) rcIcon.bottom, 0.0f,
				0.0f, UV, UV, 0xffffffff);
		}
		else
		{
			DrawText(FONT_TITLE, "?", (rc.left + rc.right) / 2, rc.top + 12, COLOR_DIM, true);
		}

		if (iCount > 1)
		{
			std::string szCount = fmt::format("{}", iCount);
			SIZE sz             = TextSize(FONT_SMALL, szCount);
			DrawText(FONT_SMALL, szCount, rc.right - 6 - sz.cx, rc.bottom - 6 - sz.cy, COLOR_WHITE);
		}
	}

	if (bHover)
	{
		RECT rcIn = { rc.left + 3, rc.top + 3, rc.right - 3, rc.bottom - 3 };
		FillRect(rcIn, 0x30ffc860);
	}
}

void CMykoDropPanel::RenderTooltip(const POINT& ptCur, const std::vector<std::string>& lines)
{
	if (lines.empty())
		return;

	const int iScreenW = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int iScreenH = static_cast<int>(CN3Base::s_CameraData.vp.Height);

	int iW             = 0;
	int iH             = 0;
	for (size_t i = 0; i < lines.size(); i++)
	{
		SIZE sz  = TextSize(i == 0 ? FONT_TEXT : FONT_SMALL, lines[i]);
		iW       = std::max(iW, static_cast<int>(sz.cx));
		iH      += sz.cy + 2;
	}

	iW      += 16;
	iH      += 12;

	int x    = ptCur.x + 16;
	int y    = ptCur.y + 16;
	if (x + iW > iScreenW - 4)
		x = ptCur.x - iW - 8;
	if (y + iH > iScreenH - 4)
		y = ptCur.y - iH - 8;

	RECT rc = { x, y, x + iW, y + iH };
	FillRect(rc, 0xf0141210);
	FrameRect(rc, 0xffb07a30);
	FrameRect({ rc.left + 2, rc.top + 2, rc.right - 2, rc.bottom - 2 }, 0x60b07a30);

	int iY = y + 6;
	for (size_t i = 0; i < lines.size(); i++)
	{
		int iSize = (i == 0) ? FONT_TEXT : FONT_SMALL;
		DrawText(iSize, lines[i], x + 8, iY, i == 0 ? COLOR_GOLD : COLOR_TEXT);
		iY += TextSize(iSize, lines[i]).cy + 2;
	}
}

void CMykoDropPanel::Render(const RECT& rcDButton, const POINT& ptCur)
{
	if (!m_bOpen || CN3Base::s_lpD3DDev == nullptr)
		return;

	EnsureFontLoaded();

	// Grup ekranindayken veri degistiyse ana ekrana don.
	if (m_eView == VIEW_GROUP
		&& (m_eState != STATE_READY || m_iGroupEntry < 0 || m_iGroupEntry >= static_cast<int>(m_Data.Entries.size())
			|| m_Data.Entries[m_iGroupEntry].iKind != 1))
	{
		m_eView       = VIEW_MAIN;
		m_iGroupEntry = -1;
	}

	Layout(rcDButton);

	const bool bGroup = (m_eView == VIEW_GROUP);
	const int iCX     = (m_rcPanel.left + m_rcPanel.right) / 2;

	RenderPanelBg(bGroup);

	std::vector<std::string> tooltip;

	if (bGroup)
	{
		const __MykoDropEntry& e = m_Data.Entries[m_iGroupEntry];

		// Geri dugmesi (sol ust kare)
		bool bBackHover          = IsIn(m_rcBack, ptCur);
		LPDIRECT3DTEXTURE9 back  = GetTex(TEX_BTN_BACK);
		RECT rcArrow             = { m_rcBack.left + 14, m_rcBack.top + 14, m_rcBack.right - 14, m_rcBack.bottom - 14 };
		if (back != nullptr)
		{
			float u0 = bBackHover ? 0.5f : 0.0f;
			DrawQuad(back, (float) rcArrow.left, (float) rcArrow.top, (float) rcArrow.right, (float) rcArrow.bottom, u0, 0.0f,
				u0 + 0.5f, 1.0f, 0xffffffff);
		}
		else
		{
			DrawText(FONT_TITLE, "<", (rcArrow.left + rcArrow.right) / 2, rcArrow.top + 10, COLOR_GOLD, true);
		}

		if (bBackHover)
			tooltip = { Tr("Geri"), Tr("Önceki drop ekranına dön") };

		// Grup ikonu (ust orta)
		bool bIconHover = IsIn(m_rcGroupIcon, ptCur);
		RenderSlotIcon(m_rcGroupIcon, true, "", 0, false);
		if (bIconHover)
			tooltip = { e.szName, Tr(fmt::format("Şans: {}", Percent(e.fChance)).c_str()),
				Tr("Düşerse içinden 1 tane çıkar") };

		std::string szCaption = Tr(fmt::format("{}  -  {}", e.szName, Percent(e.fChance)).c_str());
		DrawText(FONT_TEXT, szCaption, iCX, m_rcPanel.top + 94, COLOR_GOLD, true);
		DrawText(FONT_SMALL, Tr("İçinden 1 tane çıkar:"), iCX, m_rcPanel.top + 110, COLOR_DIM, true);

		if (e.GroupItems.empty())
			DrawText(FONT_TEXT, Tr("Grup boş, bir şey düşmez"), iCX, m_rcPanel.top + m_iContentTop + 8, COLOR_TEXT, true);
	}
	else
	{
		std::string szTitle = (m_eState == STATE_READY)	  ? m_Data.szMobName
							: (m_eState == STATE_LOADING) ? m_szLoadingName
														  : std::string();
		if (szTitle.empty())
			szTitle = Tr("Drop Listesi");

		DrawText(FONT_TITLE, szTitle, iCX, m_rcPanel.top + 24, COLOR_GOLD, true);

		if (m_eState == STATE_READY && m_Data.iMoneyMax > 0)
			DrawText(FONT_TEXT, Tr(fmt::format("Para: {} - {}", m_Data.iMoneyMin, m_Data.iMoneyMax).c_str()), iCX,
				m_rcPanel.top + 48, COLOR_TEXT, true);

		const int iMsgY = m_rcPanel.top + m_iContentTop + 8;
		if (m_eState == STATE_NO_TARGET)
			DrawText(FONT_TEXT, Tr("Önce bir mob seç"), iCX, iMsgY, COLOR_TEXT, true);
		else if (m_eState == STATE_LOADING)
			DrawText(FONT_TEXT, Tr("Yükleniyor..."), iCX, iMsgY, COLOR_TEXT, true);
		else if (m_Data.Entries.empty())
			DrawText(FONT_TEXT, Tr("Bu mob eşya düşürmez"), iCX, iMsgY, COLOR_TEXT, true);
	}

	// Slotlar
	for (const __Slot& s : m_Slots)
	{
		bool bHover = IsIn(s.rc, ptCur);

		if (s.iGroupItem >= 0)
		{
			const __MykoDropItem& it = m_Data.Entries[s.iEntry].GroupItems[s.iGroupItem];
			RenderSlotIcon(s.rc, false, it.szIconFN, it.iCount, bHover);
			DrawText(FONT_SMALL, Percent(it.fChance), (s.rc.left + s.rc.right) / 2, s.rc.bottom + 1, COLOR_TEXT, true);

			if (bHover)
			{
				tooltip = { it.szName, Tr(fmt::format("Şans: {}", Percent(it.fChance)).c_str()) };
				if (it.iCount > 1)
					tooltip.push_back(Tr(fmt::format("Adet: {}", it.iCount).c_str()));
			}
		}
		else
		{
			const __MykoDropEntry& e = m_Data.Entries[s.iEntry];
			bool bGroupIcon          = (e.iKind != 0);
			RenderSlotIcon(s.rc, bGroupIcon, e.szIconFN, e.iCount, bHover);
			DrawText(FONT_SMALL, Percent(e.fChance), (s.rc.left + s.rc.right) / 2, s.rc.bottom + 1, COLOR_TEXT, true);

			if (bHover)
			{
				if (e.iKind == 0)
				{
					tooltip = { e.szName, Tr(fmt::format("Şans: {}", Percent(e.fChance)).c_str()) };
					if (e.iCount > 1)
						tooltip.push_back(Tr(fmt::format("Adet: {}", e.iCount).c_str()));
				}
				else if (e.iKind == 1)
				{
					tooltip = { e.szName, Tr(fmt::format("Şans: {}", Percent(e.fChance)).c_str()),
						Tr(fmt::format("{} eşyadan 1 tanesi", e.GroupItems.size()).c_str()),
						Tr("Tıkla: içindekileri gör") };
				}
				else
				{
					tooltip = { Tr("Rastgele üretilen eşya"), Tr(fmt::format("Şans: {}", Percent(e.fChance)).c_str()),
						Tr("(mob seviyesine göre)") };
				}
			}
		}
	}

	DrawText(FONT_SMALL, Tr("Kapatmak için boş bir yere tıkla"), iCX, m_rcPanel.bottom - 30, COLOR_DIM, true);

	RenderTooltip(ptCur, tooltip);
}
