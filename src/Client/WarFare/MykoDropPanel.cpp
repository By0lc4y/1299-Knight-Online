// MykoDropPanel.cpp: hedef cubugunun yanindaki "D" dugmesi ve drop listesi penceresi.

#include "StdAfx.h"
#include "MykoDropPanel.h"
#include "LocalInput.h"
#include "text_resources.h"

#include <N3Base/DFont.h>
#include <N3Base/N3Base.h>
#include <N3Base/N3UIDef.h>

#include <algorithm>

namespace
{
constexpr int BUTTON_SIZE   = 22;
constexpr int PANEL_PADDING = 8;
constexpr int FONT_SIZE     = 10;
} // namespace

CMykoDropPanel::CMykoDropPanel()
{
	m_pFont      = nullptr;
	m_pBtnFont   = nullptr;
	m_bOpen      = false;
	m_bTextDirty = true;
	m_rcBtn      = {};
	m_rcPanel    = {};
}

CMykoDropPanel::~CMykoDropPanel()
{
	Release();
}

void CMykoDropPanel::Release()
{
	delete m_pFont;
	m_pFont = nullptr;

	delete m_pBtnFont;
	m_pBtnFont   = nullptr;

	m_bTextDirty = true;
}

void CMykoDropPanel::SetText(const std::string& szText)
{
	if (szText == m_szText)
		return;

	m_szText     = szText;
	m_bTextDirty = true;
}

void CMykoDropPanel::EnsureFonts()
{
	if (CN3Base::s_lpD3DDev == nullptr)
		return;

	std::string szFont = fmt::format_text_resource(IDS_FONT_ID);

	if (m_pFont == nullptr)
	{
		m_pFont = new CDFont(szFont, FONT_SIZE);
		m_pFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
		m_pFont->RestoreDeviceObjects();
		m_bTextDirty = true;
	}

	if (m_pBtnFont == nullptr)
	{
		m_pBtnFont = new CDFont(szFont, 12, D3DFONT_BOLD);
		m_pBtnFont->InitDeviceObjects(CN3Base::s_lpD3DDev);
		m_pBtnFont->RestoreDeviceObjects();
		m_pBtnFont->SetText("D");
	}

	if (m_bTextDirty && m_pFont != nullptr)
	{
		std::string szShow = m_szText.empty() ? std::string("Drop listesi yukleniyor...\n(Sunucuda drop bilgisi kapaliysa gelmez.)")
											  : m_szText;
		szShow += "\n\n[D] dugmesine tekrar basinca kapanir.";
		m_pFont->SetText(szShow);
		m_bTextDirty = false;
	}
}

void CMykoDropPanel::Layout(const RECT& rcTargetBar)
{
	const int iScreenW = static_cast<int>(CN3Base::s_CameraData.vp.Width);
	const int iScreenH = static_cast<int>(CN3Base::s_CameraData.vp.Height);

	m_rcBtn.left       = rcTargetBar.right + 4;
	m_rcBtn.top        = rcTargetBar.top + std::max(0, static_cast<int>((rcTargetBar.bottom - rcTargetBar.top) - BUTTON_SIZE) / 2);
	m_rcBtn.right      = m_rcBtn.left + BUTTON_SIZE;
	m_rcBtn.bottom     = m_rcBtn.top + BUTTON_SIZE;

	SIZE size { 200, 40 };
	if (m_pFont != nullptr)
		size = m_pFont->GetSize();

	int iW           = size.cx + PANEL_PADDING * 2;
	int iH           = size.cy + PANEL_PADDING * 2;

	m_rcPanel.left   = rcTargetBar.left;
	m_rcPanel.top    = std::max(rcTargetBar.bottom, m_rcBtn.bottom) + 4;
	m_rcPanel.right  = m_rcPanel.left + iW;
	m_rcPanel.bottom = m_rcPanel.top + iH;

	if (m_rcPanel.right > iScreenW - 4)
	{
		int iShift        = m_rcPanel.right - (iScreenW - 4);
		m_rcPanel.left   -= iShift;
		m_rcPanel.right  -= iShift;
	}

	if (m_rcPanel.left < 4)
	{
		int iShift        = 4 - m_rcPanel.left;
		m_rcPanel.left   += iShift;
		m_rcPanel.right  += iShift;
	}

	if (m_rcPanel.bottom > iScreenH - 4)
		m_rcPanel.bottom = iScreenH - 4;
}

bool CMykoDropPanel::IsIn(const RECT& rc, const POINT& pt)
{
	return pt.x >= rc.left && pt.x < rc.right && pt.y >= rc.top && pt.y < rc.bottom;
}

bool CMykoDropPanel::HandleMouse(uint32_t& dwMouseFlags, const POINT& ptCur, const RECT& rcTargetBar, bool bShowButton)
{
	if (!bShowButton)
		return false;

	Layout(rcTargetBar);

	constexpr uint32_t LeftFlags = MOUSE_LBCLICK | MOUSE_LBCLICKED | MOUSE_LBDOWN | MOUSE_LBDBLCLK;

	if (IsIn(m_rcBtn, ptCur))
	{
		bool bClicked  = (dwMouseFlags & MOUSE_LBCLICK) != 0;
		dwMouseFlags  &= ~LeftFlags;
		if (bClicked)
		{
			m_bOpen = !m_bOpen;
			return true;
		}

		return false;
	}

	if (m_bOpen && IsIn(m_rcPanel, ptCur))
		dwMouseFlags &= ~LeftFlags;

	return false;
}

void CMykoDropPanel::Render(const RECT& rcTargetBar, bool bShowButton, const POINT& ptCur)
{
	if (!bShowButton)
		return;

	EnsureFonts();
	Layout(rcTargetBar);

	bool bHover = IsIn(m_rcBtn, ptCur);

	// Dugme
	FillRect(m_rcBtn, bHover || m_bOpen ? 0xd0705010 : 0xc0302010);
	FrameRect(m_rcBtn, 0xffe0b040);
	if (m_pBtnFont != nullptr)
	{
		SIZE sz = m_pBtnFont->GetSize();
		float x = static_cast<float>(m_rcBtn.left + (BUTTON_SIZE - sz.cx) / 2);
		float y = static_cast<float>(m_rcBtn.top + (BUTTON_SIZE - sz.cy) / 2);
		m_pBtnFont->DrawText(x, y, 0xffffe080, 0);
	}

	if (!m_bOpen || m_pFont == nullptr)
		return;

	// Pencere
	FillRect(m_rcPanel, 0xc8000000);
	FrameRect(m_rcPanel, 0xffe0b040);
	m_pFont->DrawText(static_cast<float>(m_rcPanel.left + PANEL_PADDING), static_cast<float>(m_rcPanel.top + PANEL_PADDING),
		0xffffffff, 0);
}

namespace
{
struct RenderStateBackup
{
	DWORD dwZ = 0, dwFog = 0, dwAlpha = 0, dwSrcBlend = 0, dwDestBlend = 0;
	DWORD dwCOP = 0, dwCA1 = 0, dwAOP = 0, dwAA1 = 0, dwFVF = 0;

	RenderStateBackup()
	{
		auto* dev = CN3Base::s_lpD3DDev;
		dev->GetRenderState(D3DRS_ZENABLE, &dwZ);
		dev->GetRenderState(D3DRS_FOGENABLE, &dwFog);
		dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlpha);
		dev->GetRenderState(D3DRS_SRCBLEND, &dwSrcBlend);
		dev->GetRenderState(D3DRS_DESTBLEND, &dwDestBlend);
		dev->GetTextureStageState(0, D3DTSS_COLOROP, &dwCOP);
		dev->GetTextureStageState(0, D3DTSS_COLORARG1, &dwCA1);
		dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &dwAOP);
		dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &dwAA1);
		dev->GetFVF(&dwFVF);

		dev->SetRenderState(D3DRS_ZENABLE, FALSE);
		dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
		dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
		dev->SetTexture(0, nullptr);
		dev->SetFVF(FVF_TRANSFORMEDCOLOR);
	}

	~RenderStateBackup()
	{
		auto* dev = CN3Base::s_lpD3DDev;
		dev->SetRenderState(D3DRS_ZENABLE, dwZ);
		dev->SetRenderState(D3DRS_FOGENABLE, dwFog);
		dev->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlpha);
		dev->SetRenderState(D3DRS_SRCBLEND, dwSrcBlend);
		dev->SetRenderState(D3DRS_DESTBLEND, dwDestBlend);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, dwCOP);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, dwCA1);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, dwAOP);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, dwAA1);
		dev->SetFVF(dwFVF);
	}
};
} // namespace

void CMykoDropPanel::FillRect(const RECT& rc, D3DCOLOR color)
{
	if (CN3Base::s_lpD3DDev == nullptr)
		return;

	__VertexTransformedColor v[4];
	v[0].Set((float) rc.left, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[1].Set((float) rc.right, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[2].Set((float) rc.left, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[3].Set((float) rc.right, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);

	RenderStateBackup backup;
	CN3Base::s_lpD3DDev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(__VertexTransformedColor));
}

void CMykoDropPanel::FrameRect(const RECT& rc, D3DCOLOR color)
{
	if (CN3Base::s_lpD3DDev == nullptr)
		return;

	__VertexTransformedColor v[5];
	v[0].Set((float) rc.left, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[1].Set((float) rc.right, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[2].Set((float) rc.right, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[3].Set((float) rc.left, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, color);
	v[4] = v[0];

	RenderStateBackup backup;
	CN3Base::s_lpD3DDev->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, v, sizeof(__VertexTransformedColor));
}
