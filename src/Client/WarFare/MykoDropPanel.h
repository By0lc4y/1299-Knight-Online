// MykoDropPanel.h: hedef cubugunun yanindaki "D" dugmesi ve drop listesi penceresi.
//
// Dugmeye basinca secili mobun neyi hangi oranda dusurdugu bir pencerede gosterilir.
// Metin sunucunun WIZ_DROP_INFO cevabindan gelir (CGameProcMain::MsgRecv_DropInfo).

#pragma once

#include <N3Base/My_3DStruct.h>

#include <cstdint>
#include <string>

class CDFont;

class CMykoDropPanel
{
public:
	CMykoDropPanel();
	~CMykoDropPanel();

	void Release();

	/// Drop listesi metni (bos = henuz gelmedi).
	void SetText(const std::string& szText);
	bool HasText() const
	{
		return !m_szText.empty();
	}

	bool IsOpen() const
	{
		return m_bOpen;
	}

	void Close()
	{
		m_bOpen = false;
	}

	/// Fare dugmenin ya da pencerenin uzerindeyse sol tik bayraklarini yutar.
	/// Dugmeye tiklandiysa true doner (pencere acildi/kapandi).
	bool HandleMouse(uint32_t& dwMouseFlags, const POINT& ptCur, const RECT& rcTargetBar, bool bShowButton);

	void Render(const RECT& rcTargetBar, bool bShowButton, const POINT& ptCur);

private:
	void EnsureFonts();
	void Layout(const RECT& rcTargetBar);
	static void FillRect(const RECT& rc, D3DCOLOR color);
	static void FrameRect(const RECT& rc, D3DCOLOR color);
	static bool IsIn(const RECT& rc, const POINT& pt);

	CDFont* m_pFont;
	CDFont* m_pBtnFont;
	bool m_bOpen;
	bool m_bTextDirty;
	std::string m_szText;
	RECT m_rcBtn;
	RECT m_rcPanel;
};
