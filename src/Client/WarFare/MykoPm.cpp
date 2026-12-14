// MykoPm.cpp: klasik 1299 ozel mesaj (PM) pencereleri. Aciklama MykoPm.h icinde.

#include "StdAfx.h"
#include "MykoPm.h"
#include "GameBase.h"
#include "GameDef.h"
#include "GameProcMain.h"
#include "PacketDef.h"
#include "PlayerMySelf.h"
#include "PlayerOther.h"
#include "PlayerOtherMgr.h"
#include "UIHotKeyDlg.h"
#include "UIChat.h"
#include "UIManager.h"
#include "ClientResourceFormatter.h"
#include "text_resources.h"

#include <N3Base/N3Base.h>
#include <N3Base/N3UIDef.h>
#include <N3Base/N3UIEdit.h>
#include <N3Base/N3UIImage.h>
#include <N3Base/N3UIScrollBar.h>
#include <N3Base/N3UIString.h>

#include <algorithm>
#include <cmath>
#include <fmt/format.h>

namespace
{

constexpr const char* UIF_ACIK_VARSAYILAN   = "UI_us\\co_whisper_open_us.uif";
constexpr const char* UIF_KAPALI_VARSAYILAN = "UI_us\\co_whisper_close_us.uif";
constexpr size_t AZAMI_SATIR                = 200;

constexpr D3DCOLOR RENK_GELEN               = 0xffffffff; // karsi tarafin mesaji
constexpr D3DCOLOR RENK_GIDEN               = 0xff79dcff; // kendi mesajimiz
constexpr D3DCOLOR RENK_BILGI               = 0xffffff00;
constexpr D3DCOLOR RENK_YANIP_MAVI          = 0xffef9c39; // okunmamis: kutucuk mavi yanip soner
constexpr D3DCOLOR RENK_YANIP_ACIK          = 0xffffffff;
constexpr D3DCOLOR RENK_KUTU_SOLUK          = 0xff8c8c8c; // okundu / kucultuldu: sonuk kutucuk
constexpr D3DCOLOR RENK_SOLUK               = 0xffb4bccc; // sonuk kutucuktaki nick
constexpr float BUYUTME                     = 1.3f;       // pencere ve cubuk biraz buyuk
constexpr float NICK_YAZI_BUYUTME           = 1.3f;       // nick kalin ve buyuk

// Dosyadaki boyutlari buyut (kok 0,0'da iken). Dugme ve trackbar kendi resimlerini SetRegion ile yerlestirir.
void Olcekle(CN3UIBase* p, float k)
{
	for (CN3UIBase* c : p->GetChildren())
	{
		if (c == nullptr)
			continue;
		const RECT rc = c->GetRegion();
		const RECT yeni { static_cast<LONG>(std::lround(rc.left * k)), static_cast<LONG>(std::lround(rc.top * k)),
			static_cast<LONG>(std::lround(rc.right * k)), static_cast<LONG>(std::lround(rc.bottom * k)) };
		c->SetRegion(yeni);
		if (c->UIType() != UI_TYPE_BUTTON && c->UIType() != UI_TYPE_TRACKBAR)
			Olcekle(c, k);
	}
}

void KokOlcekle(CN3UIBase* p, float k)
{
	const RECT rc = p->GetRegion();
	p->SetPos(0, 0);
	Olcekle(p, k);
	const RECT yeni { 0, 0, static_cast<LONG>(std::lround((rc.right - rc.left) * k)),
		static_cast<LONG>(std::lround((rc.bottom - rc.top) * k)) };
	p->SetRegion(yeni);
}

void KalinBuyukYazi(CN3UIString* p)
{
	if (p == nullptr || p->GetFontName().empty())
		return;
	const uint32_t dwBoy = static_cast<uint32_t>(std::lround(p->GetFontHeight() * NICK_YAZI_BUYUTME));
	p->SetFont(p->GetFontName(), dwBoy, TRUE, FALSE);
}

void ResimleriBoya(CN3UIBase* p, D3DCOLOR cr)
{
	for (CN3UIBase* c : p->GetChildren())
	{
		if (c == nullptr)
			continue;
		if (c->UIType() == UI_TYPE_IMAGE)
			static_cast<CN3UIImage*>(c)->SetColor(cr);
		ResimleriBoya(c, cr);
	}
}

// arayuz yazilari oyunun geri kalani gibi mob isimlerindeki yazi tipiyle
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

bool DosyaVar(const std::string& szGoreli)
{
	const DWORD a = GetFileAttributesA((CN3Base::PathGet() + szGoreli).c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

void ChatYaz(const std::string& s, D3DCOLOR c)
{
	if (CGameProcedure::s_pProcMain != nullptr)
		CGameProcedure::s_pProcMain->MsgOutput(s, c);
}

bool AyniNick(const std::string& a, const std::string& b)
{
	return !a.empty() && a.size() == b.size() && _strnicmp(a.c_str(), b.c_str(), a.size()) == 0;
}

template <typename T>
T* Cocuk(CN3UIBase* pUI, const char* szID, eUI_TYPE eTur)
{
	CN3UIBase* p = pUI->GetChildByID(szID);
	return (p != nullptr && p->UIType() == eTur) ? static_cast<T*>(p) : nullptr;
}

std::string UifYolu(bool bAcik)
{
	std::string sz;
	if (CGameBase::s_pPlayer != nullptr)
	{
		__TABLE_UI_RESRC* pTbl = CGameBase::s_pTbl_UI.Find(CGameBase::s_pPlayer->m_InfoBase.eNation);
		if (pTbl != nullptr)
			sz = bAcik ? pTbl->szOpenChat : pTbl->szCloseChat;
	}
	if (sz.empty() || !DosyaVar(sz))
		sz = bAcik ? UIF_ACIK_VARSAYILAN : UIF_KAPALI_VARSAYILAN;
	return sz;
}

} // namespace

// ---------------------------------------------------------------- acik pencere

bool CUIMykoPmAcik::Yukle(const std::string& szDosya)
{
	{
		UifYaziTipi yazi;
		Init(CGameProcedure::s_pUIMgr);
		if (!LoadFromFile(szDosya))
			return false;
	}

	m_pTxtNick   = Cocuk<CN3UIString>(this, "exit_id", UI_TYPE_STRING);
	m_pTxtYazi   = Cocuk<CN3UIString>(this, "exit_chat", UI_TYPE_STRING);
	m_pEdit      = Cocuk<CN3UIEdit>(this, "edit_chat", UI_TYPE_EDIT);
	m_pScroll    = Cocuk<CN3UIScrollBar>(this, "scroll", UI_TYPE_SCROLLBAR);
	m_pBtnKucult = GetChildByID("btn_hide");
	m_pBtnKapat  = GetChildByID("btn_close");
	m_pBtnYaz    = GetChildByID("btn_chat");
	m_pBtnBaslik = GetChildByID("btn_bar");

	if (m_pTxtYazi == nullptr || m_pEdit == nullptr)
		return false;

	KokOlcekle(this, BUYUTME);
	KalinBuyukYazi(m_pTxtNick);

	m_pEdit->SetMaxString(128);
	m_rcYazi = m_pTxtYazi->GetRegion();
	m_pTxtYazi->SetString("");

	// mesaj satirlari: exit_chat alanina, onun yazi tipiyle tek satirlik yazilar
	SIZE size {};
	int iSatirBoy = 14;
	if (m_pTxtYazi->GetTextExtent("Ag", 2, &size) && size.cy > 0)
		iSatirBoy = size.cy;

	const int iSatirSayisi = std::max(1, static_cast<int>((m_rcYazi.bottom - m_rcYazi.top) / iSatirBoy));
	for (int i = 0; i < iSatirSayisi; i++)
	{
		RECT rc { m_rcYazi.left + 2, m_rcYazi.top + i * iSatirBoy, m_rcYazi.right, m_rcYazi.top + (i + 1) * iSatirBoy };
		auto* p = new CN3UIString();
		p->Init(this);
		p->SetRegion(rc);
		p->SetStyle(UISTYLE_STRING_SINGLELINE | UISTYLE_STRING_ALIGNLEFT | UISTYLE_STRING_ALIGNTOP);
		const uint32_t dwFlag = m_pTxtYazi->GetFontFlags();
		p->SetFont(m_pTxtYazi->GetFontName(), m_pTxtYazi->GetFontHeight(), dwFlag & D3DFONT_BOLD, dwFlag & D3DFONT_ITALIC);
		m_Satirlar.push_back(p);
	}

	SetVisibleWithNoSound(false);
	return true;
}

void CUIMykoPmAcik::BaslikYaz(const std::string& szNick)
{
	m_szNick = szNick;
	if (m_pTxtNick != nullptr)
		m_pTxtNick->SetString(szNick);
}

void CUIMykoPmAcik::SatirlariGoster(const std::deque<std::pair<std::string, D3DCOLOR>>& Satirlar, bool bEnAlta)
{
	m_Bolunmus.clear();
	const int iGenislik = std::max(20, static_cast<int>(m_rcYazi.right - m_rcYazi.left) - 4);

	for (const auto& [szSatir, crRenk] : Satirlar)
	{
		size_t iBas = 0;
		while (iBas < szSatir.size())
		{
			// satira sigan en uzun parca (mumkunse bosluktan bol)
			size_t iSon = iBas;
			SIZE size {};
			while (iSon < szSatir.size())
			{
				const std::string szParca = szSatir.substr(iBas, iSon - iBas + 1);
				if (!m_pTxtYazi->GetTextExtent(szParca, static_cast<int>(szParca.size()), &size) || size.cx > iGenislik)
					break;
				++iSon;
			}
			if (iSon == iBas)
				iSon = iBas + 1;
			else if (iSon < szSatir.size())
			{
				const size_t iBosluk = szSatir.rfind(' ', iSon - 1);
				if (iBosluk != std::string::npos && iBosluk > iBas)
					iSon = iBosluk + 1;
			}
			m_Bolunmus.emplace_back(szSatir.substr(iBas, iSon - iBas), crRenk);
			iBas = iSon;
		}
	}

	const int iGorunen = static_cast<int>(m_Satirlar.size());
	const int iEnAlt   = std::max(0, static_cast<int>(m_Bolunmus.size()) - iGorunen);
	const bool bAltta  = m_iUst >= iEnAlt - 1;
	if (bEnAlta || bAltta)
		m_iUst = iEnAlt;
	m_iUst = std::clamp(m_iUst, 0, iEnAlt);

	if (m_pScroll != nullptr)
	{
		m_pScroll->SetRange(0, iEnAlt);
		m_pScroll->SetCurrentPos(m_iUst);
	}
	SatirlariCiz();
}

void CUIMykoPmAcik::SatirlariCiz()
{
	for (size_t i = 0; i < m_Satirlar.size(); i++)
	{
		const size_t iSatir = static_cast<size_t>(m_iUst) + i;
		if (iSatir < m_Bolunmus.size())
		{
			m_Satirlar[i]->SetColor(m_Bolunmus[iSatir].second);
			m_Satirlar[i]->SetString(m_Bolunmus[iSatir].first);
		}
		else
		{
			m_Satirlar[i]->SetString("");
		}
	}
}

void CUIMykoPmAcik::YaziyaOdaklan()
{
	if (m_pEdit == nullptr)
		return;
	CGameProcedure::s_pUIMgr->SetFocusedUI(this);
	m_pEdit->SetFocus();
}

bool CUIMykoPmAcik::YaziOdakta() const
{
	return IsVisible() && m_pEdit != nullptr && CN3UIBase::GetFocusedEdit() == m_pEdit;
}

bool CUIMykoPmAcik::ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg)
{
	if (pSender == nullptr || m_pYonetici == nullptr)
		return false;

	if (dwMsg == UIMSG_BUTTON_CLICK)
	{
		if (pSender == m_pBtnKucult)
		{
			m_pYonetici->Kucult(m_szNick);
			return true;
		}
		if (pSender == m_pBtnKapat)
		{
			m_pYonetici->Kapat(m_szNick); // gizlenir, sonra yeniden kullanilir
			return true;
		}
		if (pSender == m_pBtnYaz)
		{
			const std::string szMetin = m_pEdit->GetString();
			if (!szMetin.empty())
				m_pYonetici->Gonder(m_szNick, szMetin);
			m_pEdit->SetString("");
			YaziyaOdaklan(); // Windows yazi kutusu da temizlenir (onceki mesaj geri gelmesin)
			return true;
		}
	}
	else if (dwMsg == UIMSG_EDIT_RETURN && pSender == m_pEdit)
	{
		const std::string szMetin = m_pEdit->GetString();
		if (szMetin.empty())
		{
			m_pEdit->KillFocus(); // bos Enter: yazmayi birak
			return true;
		}
		m_pYonetici->Gonder(m_szNick, szMetin);
		// SetString sadece ekrandaki yaziyi siler; odagi yenileyince Windows yazi kutusu da bosalir.
		// Yoksa sonraki mesaj oncekinin ustune yazilir.
		m_pEdit->SetString("");
		m_pEdit->SetFocus();
		return true;
	}
	else if (dwMsg == UIMSG_SCROLLBAR_POS && pSender == m_pScroll)
	{
		m_iUst = m_pScroll->GetCurrentPos();
		SatirlariCiz();
		return true;
	}

	return CN3UIBase::ReceiveMessage(pSender, dwMsg);
}

uint32_t CUIMykoPmAcik::MouseProc(uint32_t dwFlags, const POINT& ptCur, const POINT& ptOld)
{
	// baslik cubugundan tutup surukleme (kucult / kapat dugmeleri haric)
	if (IsVisible() && m_eState != UI_STATE_COMMON_MOVE && (dwFlags & UI_MOUSE_LBCLICK) && m_pBtnBaslik != nullptr)
	{
		const RECT rc     = m_pBtnBaslik->GetRegion();
		const bool bDugme = (m_pBtnKucult != nullptr && m_pBtnKucult->IsIn(ptCur.x, ptCur.y))
							|| (m_pBtnKapat != nullptr && m_pBtnKapat->IsIn(ptCur.x, ptCur.y));
		if (!bDugme && PtInRect(&rc, ptCur))
		{
			m_bTasindi = true;
			SetState(UI_STATE_COMMON_MOVE);
			CGameProcedure::s_pUIMgr->SetFocusedUI(this);
			return UI_MOUSEPROC_DONESOMETHING | UI_MOUSEPROC_INREGION;
		}
	}
	return CN3UIBase::MouseProc(dwFlags, ptCur, ptOld);
}

void CUIMykoPmAcik::Tick()
{
	CN3UIBase::Tick();
	// baslik cubugu dugmesi mouse ustune gelince parlamasin (yanip sonme gibi gorunuyordu)
	if (m_pBtnBaslik != nullptr)
		m_pBtnBaslik->SetState(UI_STATE_BUTTON_NORMAL);
}

// ---------------------------------------------------------------- kucuk cubuk

bool CUIMykoPmKapali::Yukle(const std::string& szDosya)
{
	{
		UifYaziTipi yazi;
		Init(CGameProcedure::s_pUIMgr);
		if (!LoadFromFile(szDosya))
			return false;
	}

	m_pTxtNick  = Cocuk<CN3UIString>(this, "exit_id", UI_TYPE_STRING);
	m_pBtnAc    = GetChildByID("btn_open");
	m_pBtnCubuk = GetChildByID("btn_bar");
	KokOlcekle(this, BUYUTME);
	KalinBuyukYazi(m_pTxtNick);
	SetVisibleWithNoSound(false);
	return true;
}

void CUIMykoPmKapali::BaslikYaz(const std::string& szNick)
{
	m_szNick = szNick;
	if (m_pTxtNick != nullptr)
		m_pTxtNick->SetString(szNick);
}

void CUIMykoPmKapali::Renk(D3DCOLOR cr)
{
	ResimleriBoya(this, cr);
}

void CUIMykoPmKapali::Yanip(bool bOkunmamis)
{
	m_bOkunmamis = bOkunmamis;
	if (m_pTxtNick != nullptr)
		m_pTxtNick->SetColor(bOkunmamis ? 0xffffffff : RENK_SOLUK);
	Renk(bOkunmamis ? RENK_YANIP_MAVI : RENK_KUTU_SOLUK);
}

void CUIMykoPmKapali::Tick()
{
	CN3UIBase::Tick();
	if (!IsVisible())
		return;

	// okunana kadar kutucugun kendisi mavi yanip soner; okununca sonuk kalir
	if (m_bOkunmamis)
	{
		const bool bMavi = std::fmod(CN3Base::TimeGet(), 0.8f) < 0.4f;
		Renk(bMavi ? RENK_YANIP_MAVI : RENK_YANIP_ACIK);
	}
	else
	{
		Renk(RENK_KUTU_SOLUK); // dugme resmi degisse de sonuk kalsin
	}
}

bool CUIMykoPmKapali::ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg)
{
	if (pSender == nullptr || m_pYonetici == nullptr)
		return false;

	if (dwMsg == UIMSG_BUTTON_CLICK && (pSender == m_pBtnAc || pSender == m_pBtnCubuk))
	{
		m_pYonetici->PencereAc(m_szNick);
		return true;
	}

	return CN3UIBase::ReceiveMessage(pSender, dwMsg);
}

// ---------------------------------------------------------------- yonetici

CMykoPm::~CMykoPm()
{
	Release();
}

void CMykoPm::Release()
{
	for (__Sohbet* p : m_Sohbetler)
	{
		delete p->pAcik;
		delete p->pKapali;
		delete p;
	}
	m_Sohbetler.clear();
	for (__Sohbet* p : m_Bos)
	{
		delete p->pAcik;
		delete p->pKapali;
		delete p;
	}
	m_Bos.clear();
	m_Bekleyen.clear();
	lastSender.clear();
	blockedSenders.clear();
	m_szOnayli.clear();
	m_szIstenen.clear();
}

CMykoPm::__Sohbet* CMykoPm::Bul(const std::string& szNick)
{
	for (__Sohbet* p : m_Sohbetler)
	{
		if (AyniNick(p->szNick, szNick))
			return p;
	}
	return nullptr;
}

CMykoPm::__Sohbet* CMykoPm::BulYaDaAc(const std::string& szNick)
{
	if (szNick.empty())
		return nullptr;

	__Sohbet* p = Bul(szNick);
	if (p != nullptr)
		return p;

	// kapatilan pencereler yeniden kullanilir (dugme mesaji icinde silinmesinler diye)
	if (!m_Bos.empty())
	{
		p = m_Bos.back();
		m_Bos.pop_back();
		p->szNick     = szNick;
		p->unread = 0;
		p->bOkunmamis = false;
		p->Satirlar.clear();
		p->pAcik->BaslikYaz(szNick);
		p->pKapali->BaslikYaz(szNick);
		p->pKapali->Yanip(false);
		m_Sohbetler.push_back(p);
		return p;
	}

	p         = new __Sohbet;
	p->szNick = szNick;
	if (!Hazirla(*p))
	{
		delete p->pAcik;
		delete p->pKapali;
		delete p;
		return nullptr;
	}
	m_Sohbetler.push_back(p); // yeni gelen en uste dizilir
	return p;
}

bool CMykoPm::Hazirla(__Sohbet& s)
{
	const std::string szAcik = UifYolu(true), szKapali = UifYolu(false);
	if (!DosyaVar(szAcik) || !DosyaVar(szKapali))
	{
		ChatYaz("Arayuz dosyasi bulunamadi: " + (DosyaVar(szAcik) ? szKapali : szAcik), 0xffff8080);
		return false;
	}

	s.pAcik              = new CUIMykoPmAcik();
	s.pAcik->m_pYonetici = this;
	if (!s.pAcik->Yukle(szAcik))
		return false;
	s.pAcik->BaslikYaz(s.szNick);

	s.pKapali              = new CUIMykoPmKapali();
	s.pKapali->m_pYonetici = this;
	if (!s.pKapali->Yukle(szKapali))
		return false;
	s.pKapali->BaslikYaz(s.szNick);
	s.pKapali->Yanip(false);
	return true;
}

void CMykoPm::Sil(__Sohbet* p)
{
	auto it = std::find(m_Sohbetler.begin(), m_Sohbetler.end(), p);
	if (it != m_Sohbetler.end())
		m_Sohbetler.erase(it);
	p->Satirlar.clear();
	p->unread = 0;
	p->bOkunmamis = false;
	p->pAcik->SetVisibleWithNoSound(false);
	p->pKapali->SetVisibleWithNoSound(false);
	m_Bos.push_back(p);
}

void CMykoPm::SecimIstendi(const std::string& szNick, bool bPencereAc)
{
	m_Bekleyen.emplace_back(szNick, bPencereAc);
	m_szIstenen = szNick;
}

void CMykoPm::SecimCevabi(const std::string& szNick)
{
	std::string szIstenen;
	bool bPencereAc = true;
	if (!m_Bekleyen.empty())
	{
		szIstenen  = m_Bekleyen.front().first;
		bPencereAc = m_Bekleyen.front().second;
		m_Bekleyen.pop_front();
	}

	m_szOnayli = szNick;

	if (szNick.empty())
	{
		// sunucu hedefi temizledi; bir sonraki mesajda yeniden secilir
		if (AyniNick(m_szIstenen, szIstenen))
			m_szIstenen.clear();

		const std::string szMsg = szIstenen + " " + fmt::format_text_resource(IDS_CHAT_SELECT_TARGET_FAIL);
		if (__Sohbet* p = Bul(szIstenen); p != nullptr)
		{
			p->Satirlar.emplace_back(szMsg, RENK_BILGI);
			if (p->pAcik != nullptr && p->pAcik->IsVisible())
				p->pAcik->SatirlariGoster(p->Satirlar, true);
		}
		else
		{
			ChatYaz(szMsg, RENK_BILGI);
		}
		return;
	}

	if (bPencereAc)
		PencereAc(szNick);
}

void CMykoPm::MesajGeldi(const std::string& szGonderen, const std::string& szMetin, bool bBenden)
{
	// kendi mesajimizin yankisi sunucuda secili hedefin penceresine gider
	if (!bBenden)
		for (const auto& nick : blockedSenders)
			if (AyniNick(nick, szGonderen))
				return;
	const std::string szNick = bBenden ? m_szOnayli : szGonderen;
	__Sohbet* p              = BulYaDaAc(szNick);
	if (p == nullptr)
		return;

	if (!bBenden)
		p->szNick = szGonderen; // nickin dogru yazilisi
	if (p->pAcik != nullptr)
		p->pAcik->BaslikYaz(p->szNick);
	if (p->pKapali != nullptr)
		p->pKapali->BaslikYaz(p->szNick);

	if (!bBenden)
		lastSender = szGonderen;
	SYSTEMTIME time {};
	GetLocalTime(&time);
	const auto line = fmt::format("{:02}:{:02} {} > {}", time.wHour, time.wMinute,
		bBenden ? std::string("Ben") : p->szNick, szMetin);
	p->Satirlar.emplace_back(line, bBenden ? RENK_GIDEN : RENK_GELEN);
	while (p->Satirlar.size() > AZAMI_SATIR)
		p->Satirlar.pop_front();

	if (p->pAcik != nullptr && p->pAcik->IsVisible())
	{
		p->pAcik->SatirlariGoster(p->Satirlar, bBenden);
		return;
	}

	// sohbetin Private kismindan yazildi ve oyuncu oyunda (yanki geldi): kucuk kalmasin, PM penceresi acilir
	if (bBenden)
	{
		PencereAc(p->szNick);
		return;
	}

	if (!bBenden)
	{
		p->bOkunmamis = true;
		++p->unread;
		if (p->pKapali && p->pKapali->m_pTxtNick)
			p->pKapali->m_pTxtNick->SetString(fmt::format("({}) {}", p->unread, p->szNick));
		if (p->pKapali != nullptr)
			p->pKapali->Yanip(true);
	}
	Duzenle();
}

void CMykoPm::PencereAc(const std::string& szNick)
{
	__Sohbet* p = BulYaDaAc(szNick);
	if (p == nullptr || p->pAcik == nullptr)
		return;

	// ayni anda tek pencere acik; digerleri cubuk olur
	for (__Sohbet* d : m_Sohbetler)
	{
		if (d != p && d->pAcik != nullptr && d->pAcik->IsVisible())
		{
			if (d->pAcik->YaziOdakta())
				d->pAcik->m_pEdit->KillFocus();
			d->pAcik->SetVisibleWithNoSound(false);
		}
	}

	p->unread = 0;
	p->bOkunmamis = false;
	if (p->pKapali != nullptr)
		p->pKapali->Yanip(false);

	if (p->pKapali)
		p->pKapali->BaslikYaz(p->szNick);
	p->pAcik->SetVisible(true);
	p->pAcik->SatirlariGoster(p->Satirlar, true);
	Duzenle();
	p->pAcik->YaziyaOdaklan();
}

void CMykoPm::Kucult(const std::string& szNick)
{
	__Sohbet* p = Bul(szNick);
	if (p == nullptr || p->pAcik == nullptr)
		return;
	if (p->pAcik->YaziOdakta())
		p->pAcik->m_pEdit->KillFocus();
	p->pAcik->SetVisible(false);
	p->unread = 0;
	p->bOkunmamis = false;
	if (p->pKapali != nullptr)
		p->pKapali->Yanip(false); // kucultulunce sonuk hale doner
	Duzenle();
}

void CMykoPm::Kapat(const std::string& szNick)
{
	__Sohbet* p = Bul(szNick);
	if (p == nullptr)
		return;
	if (p->pAcik != nullptr && p->pAcik->YaziOdakta())
		p->pAcik->m_pEdit->KillFocus();
	Sil(p);
	Duzenle();
}

void CMykoPm::Gonder(const std::string& szNick, const std::string& szMetin)
{
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr || szNick.empty() || szMetin.empty())
		return;

	// her mesajdan once hedefi sessizce sec: oyuncu cikip girdiyse de mesaj dogru kisiye gider
	pMain->MsgSend_ChatSelectTarget(szNick, false);

	pMain->MsgSend_Chat(N3_CHAT_PRIVATE, szMetin);
}

bool CMykoPm::YaziOdakta() const
{
	for (const __Sohbet* p : m_Sohbetler)
	{
		if (p->pAcik != nullptr && p->pAcik->YaziOdakta())
			return true;
	}
	return false;
}

void CMykoPm::YaziOdaginiBirak()
{
	for (__Sohbet* p : m_Sohbetler)
	{
		if (p->pAcik != nullptr && p->pAcik->YaziOdakta())
			p->pAcik->m_pEdit->KillFocus();
	}
}

bool CMykoPm::AcikVar() const
{
	for (const __Sohbet* p : m_Sohbetler)
	{
		if (p->pAcik != nullptr && p->pAcik->IsVisible())
			return true;
	}
	return false;
}

void CMykoPm::Esc()
{
	for (__Sohbet* p : m_Sohbetler)
	{
		if (p->pAcik != nullptr && p->pAcik->IsVisible())
		{
			p->pAcik->m_bTasindi = false; // ESC: eski yerine doner
			Kucult(p->szNick);
			return;
		}
	}
}

void CMykoPm::Block(const std::string& nick, bool blocked)
{
	auto it = std::find_if(blockedSenders.begin(), blockedSenders.end(),
		[&](const auto& value) { return AyniNick(value, nick); });
	if (blocked)
	{
		if (it == blockedSenders.end())
			blockedSenders.push_back(nick);
		if (AyniNick(nick, lastSender))
			lastSender.clear();
		Kapat(nick);
	}
	else if (it != blockedSenders.end())
		blockedSenders.erase(it);
	ChatYaz(nick + (blocked ? " PM engellendi" : " PM engeli kaldirildi"), RENK_BILGI);
}

void CMykoPm::Inbox(bool reply)
{
	if (reply && !lastSender.empty())
	{
		PencereAc(lastSender);
		return;
	}
	for (auto* chat : m_Sohbetler)
		if (chat->bOkunmamis)
		{
			PencereAc(chat->szNick);
			return;
		}
	if (!m_Sohbetler.empty())
		PencereAc(m_Sohbetler.back()->szNick);
	else
		ChatYaz("PM: /pm oyuncu  |  /r son mesaj  |  /inbox gelen kutusu", RENK_BILGI);
}

bool CMykoPm::PrivateDugmesi()
{
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr || CGameBase::s_pPlayer == nullptr)
		return false;

	// secili oyuncu varsa onun PM penceresi
	CPlayerOther* pHedef = CGameBase::s_pOPMgr->UPCGetByID(CGameBase::s_pPlayer->m_iIDTarget, false);
	if (pHedef != nullptr && !pHedef->m_InfoBase.szID.empty())
	{
		if (Bul(pHedef->m_InfoBase.szID) != nullptr)
			PencereAc(pHedef->m_InfoBase.szID);
		else
			pMain->MsgSend_ChatSelectTarget(pHedef->m_InfoBase.szID, true);
		return true;
	}

	// secili oyuncu yoksa sohbet private moda gecer; yazilan mesaj oyuncu oyundaysa PM penceresini acar
	if (!m_Sohbetler.empty())
	{
		Inbox(false);
		return true;
	}
	return false;
}

void CMykoPm::Duzenle()
{
	CGameProcMain* pMain = CGameProcedure::s_pProcMain;
	if (pMain == nullptr)
		return;

	// sohbet penceresinin biraz ustu, skill barin biraz sagi
	RECT rcSohbet {};
	if (pMain->m_pUIChatDlg != nullptr && pMain->m_pUIChatDlg->IsVisible())
		rcSohbet = pMain->m_pUIChatDlg->GetRegion();
	else if (pMain->m_pUIChatDlg2 != nullptr)
		rcSohbet = pMain->m_pUIChatDlg2->GetRegion();
	else
		rcSohbet = { 0, static_cast<LONG>(CN3Base::s_CameraData.vp.Height), 0, 0 };

	int iX = rcSohbet.left + 40;
	if (pMain->m_pUIHotKeyDlg != nullptr)
		iX = std::max(iX, static_cast<int>(pMain->m_pUIHotKeyDlg->GetRegion().left) + 40);
	int iY = rcSohbet.top - 20;

	// acik pencere (oyuncu tasimadiysa varsayilan yerinde)
	for (__Sohbet* p : m_Sohbetler)
	{
		if (p->pAcik != nullptr && p->pAcik->IsVisible())
		{
			const RECT rc = p->pAcik->GetRegion();
			iY -= (rc.bottom - rc.top);
			if (!p->pAcik->m_bTasindi)
				p->pAcik->SetPos(iX, iY);
			break;
		}
	}

	// Keep conversations in a separate side rail next to the chat window.
	iX = rcSohbet.right + 8;
	iY = rcSohbet.bottom - 8;
	for (__Sohbet* p : m_Sohbetler)
	{
		if (p->pKapali == nullptr)
			continue;
		const bool bAcik = p->pAcik != nullptr && p->pAcik->IsVisible();
		if (bAcik)
		{
			p->pKapali->SetVisibleWithNoSound(false);
			continue;
		}
		const RECT rc = p->pKapali->GetRegion();
		iY -= (rc.bottom - rc.top);
		if (iY < 8)
		{
			iX += rc.right - rc.left + 4;
			iY = rcSohbet.bottom - 8 - (rc.bottom - rc.top);
		}
		p->pKapali->SetPos(std::min(iX, static_cast<int>(CN3Base::s_CameraData.vp.Width - (rc.right - rc.left))), iY);
		iY -= 3;
		p->pKapali->SetVisibleWithNoSound(true);
	}
}
