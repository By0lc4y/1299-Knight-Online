// UIPartyBBS.cpp: implementation of the CUIPartyBBS class.
//
//////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include <shared/MykoParti.h>
#include "UIPartyBBS.h"
#include "GameProcMain.h"
#include "UIVarious.h"
#include "PlayerMySelf.h"
#include "UIManager.h"
#include "APISocket.h"
#include "text_resources.h"

#include <N3Base/N3UIList.h>
#include <N3Base/N3UIString.h>
#include <N3Base/N3UIButton.h>

CUIPartyBBS::CUIPartyBBS()
{
	for (int p = 0; p < PANEL_COUNT; p++)
	{
		m_pPanel[p]              = nullptr;
		m_pBtn_PageUp[p]         = nullptr;
		m_pBtn_PageDown[p]       = nullptr;
		m_pBtn_Refresh[p]        = nullptr;
		m_pBtn_Register[p]       = nullptr;
		m_pBtn_RegisterCancel[p] = nullptr;
		m_pBtn_Party[p]          = nullptr;
		m_pText_Page[p]          = nullptr;

		for (int i = 0; i < PARTY_BBS_MAXSTRING; i++)
			m_pText[p][i] = nullptr;
	}

	m_pBtn_Whisper = nullptr;
	m_pBtn_Close   = nullptr;
	m_pBtn_Pers    = nullptr;
	m_pBtn_Leader  = nullptr;

	m_iCurPage     = 0;
	m_iMaxPage     = 0;
	m_bProcessing  = false;
	m_fTime        = 0.0f;
	m_iCurIndex    = -1;
	m_iMode        = MykoParti::BBS_PERS;
}

CUIPartyBBS::~CUIPartyBBS()
{
}

bool CUIPartyBBS::Load(File& file)
{
	if (!CN3UIBase::Load(file))
		return false;

	// myko: co_PartyBoard_us.uif = kok: personal (panel), party (panel), btn_personal (PERS), btn_party (LEADER), btn_exit (X).
	// Panellerin icinde: btn_party (Invite), btn_refresh, btn_add, btn_delete, btn_whisper (sadece personal),
	// btn_page_up, btn_page_down, string_page, text_00..text_65 (sutun 1 = 00-21, sutun 2 = 22-43, sutun 3 = 44-65).
	m_pBtn_Close  = GetChildByID("btn_exit");
	m_pBtn_Pers   = GetChildByID("btn_personal");
	m_pBtn_Leader = GetChildByID("btn_party");

	m_pPanel[MykoParti::BBS_PERS]   = GetChildByID("personal");
	m_pPanel[MykoParti::BBS_LEADER] = GetChildByID("party");

	for (int p = 0; p < PANEL_COUNT; p++)
	{
		CN3UIBase* pPanel = m_pPanel[p];
		if (pPanel == nullptr)
			continue;

		m_pBtn_PageUp[p]         = pPanel->GetChildByID("btn_page_up");
		m_pBtn_PageDown[p]       = pPanel->GetChildByID("btn_page_down");
		m_pBtn_Refresh[p]        = pPanel->GetChildByID("btn_refresh");
		m_pBtn_Register[p]       = pPanel->GetChildByID("btn_add");
		m_pBtn_RegisterCancel[p] = pPanel->GetChildByID("btn_delete");
		m_pBtn_Party[p]          = pPanel->GetChildByID("btn_party");
		m_pText_Page[p]          = pPanel->GetChildByID<CN3UIString>("string_page");

		for (int i = 0; i < PARTY_BBS_MAXSTRING; i++)
			m_pText[p][i] = pPanel->GetChildByID<CN3UIString>(fmt::format("text_{:02}", i));

		MykoBasliklar(p);
	}

	if (m_pPanel[MykoParti::BBS_PERS] != nullptr)
		m_pBtn_Whisper = m_pPanel[MykoParti::BBS_PERS]->GetChildByID("btn_whisper");

	m_iCurPage = 0; // 현재 페이지..
	MykoPanelSec(MykoParti::BBS_PERS);

	return true;
}

// myko: sutun basliklari. PERS: ID | Job | Level, LEADER: Party Leader ID | Job | Level.
// Baslik yazilari ilk satirin hemen ustundeki isimsiz yazilardir; hangi sutunun ustundeyse ona gore yazilir.
void CUIPartyBBS::MykoBasliklar(int iPanel)
{
	CN3UIBase* pPanel = m_pPanel[iPanel];
	if (pPanel == nullptr || m_pText[iPanel][0] == nullptr || m_pText[iPanel][PARTY_BBS_MAXLINE] == nullptr
		|| m_pText[iPanel][PARTY_BBS_MAXLINE * 2] == nullptr)
		return;

	const RECT rcIlk = m_pText[iPanel][0]->GetRegion();
	const RECT rcS2  = m_pText[iPanel][PARTY_BBS_MAXLINE]->GetRegion();
	const RECT rcS3  = m_pText[iPanel][PARTY_BBS_MAXLINE * 2]->GetRegion();

	for (CN3UIBase* pChild : pPanel->GetChildren())
	{
		if (pChild == nullptr || pChild->UIType() != UI_TYPE_STRING || !pChild->GetID().empty())
			continue;

		const RECT rc = pChild->GetRegion();
		if (rc.bottom > rcIlk.top + 3 || rc.bottom < rcIlk.top - 24)
			continue; // baslik satiri degil (pencere basligi vb.)

		const int iOrta = (rc.left + rc.right) / 2;
		if (iOrta >= rcS2.left && iOrta <= rcS2.right)
			static_cast<CN3UIString*>(pChild)->SetString("Job");
		else if (iOrta >= rcS3.left && iOrta <= rcS3.right)
			static_cast<CN3UIString*>(pChild)->SetString("Level");
	}
}

void CUIPartyBBS::MykoPanelSec(int iMode)
{
	if (iMode != MykoParti::BBS_LEADER)
		iMode = MykoParti::BBS_PERS;

	if (m_iMode != iMode)
	{
		m_Datas.clear();
		m_iCurPage = 0;
		m_iMaxPage = 0;
	}

	m_iMode = iMode;
	for (int p = 0; p < PANEL_COUNT; p++)
	{
		if (m_pPanel[p] != nullptr)
			m_pPanel[p]->SetVisible(p == m_iMode);
	}
}

int CUIPartyBBS::MykoButonPanel(CN3UIBase* pSender, CN3UIBase* const* ppBtns) const
{
	for (int p = 0; p < PANEL_COUNT; p++)
	{
		if (ppBtns[p] != nullptr && ppBtns[p] == pSender)
			return p;
	}

	return -1;
}

bool CUIPartyBBS::SelectedString(CN3UIBase* pSender, int& iID)
{
	for (int i = 0; i < PARTY_BBS_MAXSTRING; i++)
	{
		if (pSender == m_pText[m_iMode][i])
		{
			int iIndex = i % PARTY_BBS_MAXLINE;
			if (iIndex >= static_cast<int>(m_Datas.size()))
				return false;

			iID = iIndex;
			return true;
		}
	}

	return false;
}

bool CUIPartyBBS::ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg)
{
	int iID = -1;
	if (dwMsg == UIMSG_BUTTON_CLICK)
	{
		if (pSender == nullptr)
			return true;

		if (pSender == m_pBtn_Close)
		{
			m_iCurPage = 0;
			m_fTime    = 0.0f;
			this->SetVisible(false);
		}
		else if (pSender == m_pBtn_Pers || pSender == m_pBtn_Leader)
		{
			MykoPanelSec(pSender == m_pBtn_Leader ? MykoParti::BBS_LEADER : MykoParti::BBS_PERS);
			RefreshPage();
			this->MsgSend_RefreshData(0, true);
		}
		else if (MykoButonPanel(pSender, m_pBtn_Refresh) >= 0)
		{
			this->MsgSend_RefreshData(m_iCurPage, true);
		}
		else if (MykoButonPanel(pSender, m_pBtn_PageUp) >= 0)
		{
			int iCurPage = m_iCurPage - 1;
			if (iCurPage >= 0)
				this->MsgSend_RefreshData(iCurPage, true);
		}
		else if (MykoButonPanel(pSender, m_pBtn_PageDown) >= 0)
		{
			int iCurPage = m_iCurPage + 1;
			if (iCurPage < m_iMaxPage)
				this->MsgSend_RefreshData(iCurPage, true);
		}
		else if (MykoButonPanel(pSender, m_pBtn_Register) >= 0)
		{
			std::string szMsg = fmt::format_text_resource(IDS_PARTY_BBS_REGISTER);
			CGameProcedure::MessageBoxPost(szMsg, "", MB_YESNO, BEHAVIOR_PARTY_BBS_REGISTER);
		}
		else if (MykoButonPanel(pSender, m_pBtn_RegisterCancel) >= 0)
		{
			std::string szMsg = fmt::format_text_resource(IDS_PARTY_BBS_REGISTER_CANCEL);
			CGameProcedure::MessageBoxPost(szMsg, "", MB_YESNO, BEHAVIOR_PARTY_BBS_REGISTER_CANCEL);
		}
		else if (pSender == m_pBtn_Whisper)
		{
			RequestWhisper();
		}
		else if (MykoButonPanel(pSender, m_pBtn_Party) >= 0) // Invite
		{
			RequestParty();
		}
	}
	else if (dwMsg == UIMSG_STRING_LCLICK)
	{
		if (SelectedString(pSender, iID))
			m_iCurIndex = iID;
	}

	return true;
}

void CUIPartyBBS::MsgSend_RefreshData(int iCurPage, bool bZorla)
{
	float fTime = CN3Base::TimeGet();

	// myko: cevap gelmezse 3 sn sonra kilidi ac; Refresh/sayfa/PERS/LEADER 0.5 sn arayla calisir
	if (m_bProcessing && fTime - m_fTime < 3.0f)
		return;

	if (fTime - m_fTime < (bZorla ? 0.5f : 3.0f))
		return;

	m_fTime = fTime;

	uint8_t byBuff[8];
	int iOffset = 0;

	CAPISocket::MP_AddByte(byBuff, iOffset, WIZ_PARTY_BBS);
	CAPISocket::MP_AddByte(byBuff, iOffset, N3_SP_PARTY_BBS_DATA);
	CAPISocket::MP_AddShort(byBuff, iOffset, static_cast<int16_t>(iCurPage));
	CAPISocket::MP_AddByte(byBuff, iOffset, static_cast<uint8_t>(m_iMode));
	CGameProcedure::s_pSocket->Send(byBuff, iOffset);

	m_bProcessing = true;
}

void CUIPartyBBS::MsgRecv_RefreshData(Packet& pkt)
{
	m_bProcessing    = false;

	uint8_t byType   = pkt.read<uint8_t>();
	uint8_t byResult = pkt.read<uint8_t>();
	if (byResult != 0x01)
		return; //실패했다면

	switch (byType)
	{
		case N3_SP_PARTY_REGISTER:
			if (!IsVisible())
				SetVisible(true);

			PartyStringSet(byType);
			if (!IsVisible())
				return;
			break;

		case N3_SP_PARTY_REGISTER_CANCEL:
			PartyStringSet(byType);
			if (!IsVisible())
				return;
			break;

		case N3_SP_PARTY_BBS_DATA:
			if (!IsVisible())
				SetVisible(true);
			break;

		default:
			break;
	}

	std::list<__InfoPartyBBS> Datas;
	for (int i = 0; i < PARTY_BBS_MAXLINE; i++)
	{
		__InfoPartyBBS Info;
		int iNameLen = pkt.read<int16_t>();
		pkt.readString(Info.szID, iNameLen);
		Info.iLevel = pkt.read<uint8_t>();
		Info.eClass  = (e_Class) pkt.read<int16_t>();
		Info.iNation = pkt.read<uint8_t>();

		if (iNameLen > 0)
			Datas.push_back(Info);
	}

	int16_t sPage  = pkt.read<int16_t>();
	int16_t sTotal = pkt.read<int16_t>();
	uint8_t byTur  = pkt.read<uint8_t>(); // myko: 0 = PERS, 1 = LEADER

	MykoPanelSec(byTur);
	m_Datas.swap(Datas);

	m_iCurPage = sPage;
	m_iMaxPage = sTotal / PARTY_BBS_MAXLINE;
	if ((sTotal % PARTY_BBS_MAXLINE) > 0)
		m_iMaxPage++;

	RefreshPage();
}

void CUIPartyBBS::MsgSend_Register()
{
	if (m_bProcessing)
		return; //전에 보낸 패킷 응답이 없으면

	uint8_t byBuff[4];
	int iOffset = 0;

	CAPISocket::MP_AddByte(byBuff, iOffset, WIZ_PARTY_BBS);
	CAPISocket::MP_AddByte(byBuff, iOffset, N3_SP_PARTY_REGISTER);
	CGameProcedure::s_pSocket->Send(byBuff, iOffset);

	m_bProcessing = true;
}

void CUIPartyBBS::MsgSend_RegisterCancel()
{
	if (m_bProcessing)
		return; //전에 보낸 패킷 응답이 없으면

	uint8_t byBuff[4];
	int iOffset = 0;

	CAPISocket::MP_AddByte(byBuff, iOffset, WIZ_PARTY_BBS);
	CAPISocket::MP_AddByte(byBuff, iOffset, N3_SP_PARTY_REGISTER_CANCEL);
	CGameProcedure::s_pSocket->Send(byBuff, iOffset);

	m_bProcessing = true;
}

void CUIPartyBBS::RefreshPage()
{
	if (m_pText_Page[m_iMode])
		m_pText_Page[m_iMode]->SetStringAsInt(m_iCurPage + 1); // 페이지 표시..

	ResetContent();

	it_PartyBBS it = m_Datas.begin();

	std::string szClass;
	for (int i = 0; i < PARTY_BBS_MAXLINE; i++)
	{
		if (it == m_Datas.end())
			return;

		const __InfoPartyBBS& IPB = (*it);
		CGameBase::GetTextByClass(IPB.eClass, szClass);
		SetContentString(i, IPB.szID, IPB.iLevel, szClass);

		// myko: nick rengi - kendi ulusum mavi, karsi ulus kirmizi (Moradon'da iki ulus ayni listede)
		if (m_pText[m_iMode][i] != nullptr)
		{
			bool bBenim = (IPB.iNation == static_cast<int>(CGameBase::s_pPlayer->m_InfoBase.eNation));
			m_pText[m_iMode][i]->SetColor(bBenim ? 0xff4080ff : 0xffff3030);
		}
		it++;
	}
}

void CUIPartyBBS::PartyStringSet(uint8_t byType)
{
	switch (byType)
	{
		case N3_SP_PARTY_REGISTER:
			CGameBase::s_pPlayer->m_bRecruitParty = true;
			break;
		case N3_SP_PARTY_REGISTER_CANCEL:
			CGameBase::s_pPlayer->m_bRecruitParty = false;
			break;

		default:
			break;
	}

	if (CGameBase::s_pPlayer->m_bRecruitParty)
	{
		int iLevel = CGameBase::s_pPlayer->m_InfoBase.iLevel;
		int iLMin  = MykoParti::Min(iLevel); // myko: Seeking Party tablosu
		int iLMax  = MykoParti::Max(iLevel);

		std::string szMsg = fmt::format_text_resource(IDS_WANT_PARTY_MEMBER, iLMin, iLMax);
		CGameBase::s_pPlayer->InfoStringSet(szMsg, 0xff00ff00);
		CGameProcedure::s_pProcMain->MsgSend_StateChange(N3_SP_STATE_CHANGE_RECRUIT_PARTY, 0x02); // 파티 요청.. 취소
	}
	else
	{
		CGameBase::s_pPlayer->InfoStringSet("", 0);
		CGameProcedure::s_pProcMain->MsgSend_StateChange(N3_SP_STATE_CHANGE_RECRUIT_PARTY, 0x01); // 파티 요청..
	}
}

void CUIPartyBBS::ResetContent()
{
	if (m_Datas.size() > 0)
		m_iCurIndex = 0;
	else
		m_iCurIndex = -1;

	for (int p = 0; p < PANEL_COUNT; p++)
	{
		for (int i = 0; i < PARTY_BBS_MAXSTRING; i++)
		{
			if (m_pText[p][i])
			{
				m_pText[p][i]->SetString("");
				m_pText[p][i]->SetColor(0xffffffff);
			}
		}
	}
}

// myko: sutun 1 = ID, sutun 2 = Job, sutun 3 = Level (PERS ve LEADER ayni)
void CUIPartyBBS::SetContentString(int iIndex, const std::string& szID, int iLevel, const std::string& szClass)
{
	if (m_pText[m_iMode][iIndex] != nullptr)
		m_pText[m_iMode][iIndex]->SetString(szID);

	if (m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE] != nullptr)
		m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE]->SetString(szClass);

	if (m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE * 2] != nullptr)
		m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE * 2]->SetStringAsInt(iLevel);
}

void CUIPartyBBS::Render()
{
	if (!IsVisible())
		return;

	CN3UIBase::Render();
	RenderSelectContent();
}

void CUIPartyBBS::RenderSelectContent()
{
	if (!IsVisible())
		return;
	if (m_iCurIndex < 0)
		return;
	if (m_iCurIndex >= PARTY_BBS_MAXLINE)
		return;

	RECT rc, rc1;
	if (m_pText[m_iMode][m_iCurIndex])
	{
		rc = m_pText[m_iMode][m_iCurIndex]->GetRegion();
		if (m_pText[m_iMode][m_iCurIndex + PARTY_BBS_MAXLINE * 2])
		{
			rc1      = m_pText[m_iMode][m_iCurIndex + PARTY_BBS_MAXLINE * 2]->GetRegion();
			rc.right = rc1.right;
		}
	}
	else
		return;

	__VertexTransformedColor vLines[5] {};
	vLines[0].Set((float) rc.left, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, 0xff00ff00);
	vLines[1].Set((float) rc.right, (float) rc.top, UI_DEFAULT_Z, UI_DEFAULT_RHW, 0xff00ff00);
	vLines[2].Set((float) rc.right, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, 0xff00ff00);
	vLines[3].Set((float) rc.left, (float) rc.bottom, UI_DEFAULT_Z, UI_DEFAULT_RHW, 0xff00ff00);
	vLines[4] = vLines[0];

	DWORD dwZ = 0, dwFog = 0, dwAlpha = 0, dwCOP = 0, dwCA1 = 0;
	DWORD dwSrcBlend = 0, dwDestBlend = 0, dwVertexShader = 0, dwAOP = 0, dwAA1 = 0;
	CN3Base::s_lpD3DDev->GetRenderState(D3DRS_ZENABLE, &dwZ);
	CN3Base::s_lpD3DDev->GetRenderState(D3DRS_FOGENABLE, &dwFog);
	CN3Base::s_lpD3DDev->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlpha);
	CN3Base::s_lpD3DDev->GetRenderState(D3DRS_SRCBLEND, &dwSrcBlend);
	CN3Base::s_lpD3DDev->GetRenderState(D3DRS_DESTBLEND, &dwDestBlend);
	CN3Base::s_lpD3DDev->GetTextureStageState(0, D3DTSS_COLOROP, &dwCOP);
	CN3Base::s_lpD3DDev->GetTextureStageState(0, D3DTSS_COLORARG1, &dwCA1);
	CN3Base::s_lpD3DDev->GetTextureStageState(0, D3DTSS_ALPHAOP, &dwAOP);
	CN3Base::s_lpD3DDev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &dwAA1);
	CN3Base::s_lpD3DDev->GetFVF(&dwVertexShader);

	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_ZENABLE, FALSE);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_FOGENABLE, FALSE);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);

	CN3Base::s_lpD3DDev->SetFVF(FVF_TRANSFORMEDCOLOR);
	CN3Base::s_lpD3DDev->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, vLines, sizeof(__VertexTransformedColor));

	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_ZENABLE, dwZ);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_FOGENABLE, dwFog);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlpha);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_SRCBLEND, dwSrcBlend);
	CN3Base::s_lpD3DDev->SetRenderState(D3DRS_DESTBLEND, dwDestBlend);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_COLOROP, dwCOP);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_COLORARG1, dwCA1);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_ALPHAOP, dwAOP);
	CN3Base::s_lpD3DDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, dwAA1);
	CN3Base::s_lpD3DDev->SetFVF(dwVertexShader);
}

void CUIPartyBBS::SetStringColor(int iIndex, uint32_t dwColor)
{
	if (m_pText[m_iMode][iIndex])
		m_pText[m_iMode][iIndex]->SetColor(dwColor);

	if (m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE])
		m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE]->SetColor(dwColor);

	if (m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE * 2])
		m_pText[m_iMode][iIndex + PARTY_BBS_MAXLINE * 2]->SetColor(dwColor);
}

void CUIPartyBBS::RequestWhisper()
{
	if (m_iCurIndex <= -1)
		return;

	it_PartyBBS it = m_Datas.begin();

	for (int i = 0; i < PARTY_BBS_MAXLINE; i++, it++)
	{
		if (it == m_Datas.end())
			break;
		if (i == m_iCurIndex)
		{
			const __InfoPartyBBS& IPB = (*it);
			//나 자신에게는 귓속말을 못하게 한다...
			if (lstrcmpi(IPB.szID.c_str(), CGameBase::s_pPlayer->m_InfoBase.szID.c_str()) != 0)
				CGameProcedure::s_pProcMain->MsgSend_ChatSelectTarget(IPB.szID);
			break;
		}
	}
}

void CUIPartyBBS::RequestParty()
{
	if (m_iCurIndex <= -1)
		return;

	it_PartyBBS it = m_Datas.begin();

	for (int i = 0; i < PARTY_BBS_MAXLINE; i++, it++)
	{
		if (it == m_Datas.end())
			break;
		if (i == m_iCurIndex)
		{
			const __InfoPartyBBS& IPB = (*it);

			// 나 자신에게는 파티 신청을 못하게 한다...
			if (lstrcmpi(IPB.szID.c_str(), CGameBase::s_pPlayer->m_InfoBase.szID.c_str()) != 0)
			{
				std::string szMsg;
				if (CGameProcedure::s_pProcMain->MsgSend_PartyOrForceCreate(IPB.szID))
					szMsg = fmt::format_text_resource(IDS_PARTY_INVITE);        // 파티
				else
					szMsg = fmt::format_text_resource(IDS_PARTY_INVITE_FAILED); // 파티 초대 실패
				CGameProcedure::s_pProcMain->MsgOutput(IPB.szID + szMsg, 0xffffff00);
				break;
			}
		}
	}
}

void CUIPartyBBS::SetVisible(bool bVisible)
{
	CN3UIBase::SetVisible(bVisible);
	if (bVisible)
		CGameProcedure::s_pUIMgr->SetVisibleFocusedUI(this);
	else
		CGameProcedure::s_pUIMgr->ReFocusUI(); //this_ui
}

bool CUIPartyBBS::OnKeyPress(int iKey)
{
	if (iKey == DIK_ESCAPE)
	{
		SetVisible(false);
		return true;
	}

	return CN3UIBase::OnKeyPress(iKey);
}
