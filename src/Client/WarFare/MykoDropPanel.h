// MykoDropPanel.h: can barindaki "D" dugmesi ve drop listesi penceresi.
//
// D dugmesi Q / P dugmelerinin yanina, onlarla ayni boyutta ve ayni basma davranisiyla
// (CN3UIButton) eklenir. Basinca secili mobun neyi hangi oranda dusurdugu bir pencerede
// slotlar halinde gosterilir. Veri sunucunun WIZ_DROP_INFO cevabindan gelir
// (CGameProcMain::MsgRecv_DropInfo).
//
// Pencere gorselleri ve Open Sans SemiBold yazi tipi exe'ye gomuludur (Resource.rc,
// myko_ui klasoru); oyun klasorune ek dosya gerekmez. Yazi tipi yalnizca bu islem icin
// (FR_PRIVATE) yuklenir, Windows'a kurulmaz.

#pragma once

#include <N3Base/My_3DStruct.h>
#include <N3Base/N3UIButton.h>

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

class CDFont;
class CN3Texture;

/// Drop listesindeki tek bir esya.
struct __MykoDropItem
{
	int iItemID    = 0;
	int iCount     = 1;
	double fChance = 0.0;  // yuzde (0..100)
	std::string szName;
	std::string szIconFN;  // bos = ikon yok
};

/// Mobun drop tablosundaki bir satir.
struct __MykoDropEntry
{
	int iKind      = 0;    // 0 = tek esya, 1 = esya grubu, 2 = rastgele uretilen esya
	int iID        = 0;    // esya numarasi ya da grup numarasi
	int iCount     = 1;
	double fChance = 0.0;  // yuzde (0..100)
	std::string szName;
	std::string szIconFN;
	std::vector<__MykoDropItem> GroupItems; // iKind == 1 icin (her birinin sansi zaten hesaplanmis)
};

struct __MykoDropData
{
	int iTargetID = -1;
	std::string szMobName;
	int iMoneyMin = 0;
	int iMoneyMax = 0;
	std::vector<__MykoDropEntry> Entries;
};

/// Q / P gibi davranan dugme. P dugmesinin kopyasidir (ayni gorsel durumlar, ses, basma efekti);
/// cizerken P'nin harfsiz kenar / zemin kismini kullanip ustune "D" harfi koyar.
class CMykoDropButton : public CN3UIButton
{
public:
	void Render() override;
};

class CN3UIImage;

class CMykoDropPanel
{
public:
	CMykoDropPanel();
	~CMykoDropPanel();

	void Release();

	/// Pencereyi acar / kapatir. Acildiysa true doner.
	bool Toggle();
	bool IsOpen() const
	{
		return m_bOpen;
	}

	void Close();

	/// Yeni hedef secildi: veri gelene kadar "yukleniyor" gosterilir.
	void SetLoading(int iTargetID, const std::string& szMobName);
	void SetData(const __MykoDropData& data);
	bool HasDataFor(int iTargetID) const;
	bool IsLoadingFor(int iTargetID) const;

	/// UI'dan once cagrilir. Pencere aciksa ve fare pencerenin uzerindeyse tiklari yutar,
	/// pencere disina (ya da pencerenin bos bir yerine) tiklaninca pencereyi kapatir.
	/// Silinmesi gereken fare bayraklarini doner.
	uint32_t CaptureMouse(uint32_t dwMouseFlags, const POINT& ptCur, const RECT& rcDButton);

	void Render(const RECT& rcDButton, const POINT& ptCur);

	/// D dugmesinin gorseli (normal / uzerinde / basili). pRefImg: P dugmesinin o durumdaki resmi.
	static void RenderDButton(const RECT& rc, int iState, CN3UIImage* pRefImg);

private:
	enum e_View
	{
		VIEW_MAIN = 0,
		VIEW_GROUP
	};

	enum e_State
	{
		STATE_NO_TARGET = 0,
		STATE_LOADING,
		STATE_READY
	};

	struct __Slot
	{
		RECT rc;
		int iEntry;     // ana ekranda: Entries indeksi
		int iGroupItem; // grup ekraninda: GroupItems indeksi
	};

	void Layout(const RECT& rcDButton);
	void BuildSlots();
	int HitSlot(const POINT& pt) const;

	CDFont* Text(int iSize, const std::string& szText);
	void DrawText(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bCenter = false);
	SIZE TextSize(int iSize, const std::string& szText);
	CN3Texture* IconTex(const std::string& szFN);
	void ClearTextCache();

	void RenderPanelBg(bool bGroup);
	void RenderSlotIcon(const RECT& rc, bool bGroupIcon, const std::string& szIconFN, int iCount, bool bHover);
	void RenderTooltip(const POINT& ptCur, const std::vector<std::string>& lines);

	bool m_bOpen;
	e_View m_eView;
	e_State m_eState;
	int m_iGroupEntry;
	int m_iLoadingTarget;
	std::string m_szLoadingName;
	__MykoDropData m_Data;

	RECT m_rcPanel;
	RECT m_rcBack;
	RECT m_rcGroupIcon;
	std::vector<__Slot> m_Slots;
	int m_iContentTop;

	std::map<std::pair<int, std::string>, CDFont*> m_Texts;
	std::map<std::string, CN3Texture*> m_Icons;
};
