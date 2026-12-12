// MagicSkillMng.cpp: implementation of the CMagicSkillMng class.
//
//////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "MagicSkillMng.h"
#include "GameProcMain.h"
#include "APISocket.h"
#include "PacketDef.h"
#include "PlayerMySelf.h"
#include "PlayerOtherMgr.h"
#include "N3FXMgr.h"
#include "N3WorldManager.h"

#include "UIStateBar.h"
#include "UIInventory.h"
#include "UIVarious.h"
#include "UIPartyOrForce.h"
#include "UIHotKeyDlg.h"
#include "MykoPazar.h"

#include <algorithm>

#include "text_resources.h"

#include <N3Base/N3SndObj.h>
#include <N3Base/N3ShapeExtra.h>

CMagicSkillMng::CMagicSkillMng()
{
	m_pGameProcMain               = nullptr;
	m_dwRegionMagicState          = 0;
	m_dwCastingStateNonAction     = 0;
	m_fCastTimeNonAction          = 0.0f;
	m_dwNonActionMagicID          = 0;
	m_iNonActionMagicTarget       = -1;
	//m_fRecastTimeNonAction = 0.0f;

	m_iMyRegionTargetFXID         = 0;
	m_fZonePointerRadius          = -1.0f;
	m_fZonePointerRadiusEffective = 0.0f;
	m_fZonePointerRotRad          = 0.0f;

	Init();
}

CMagicSkillMng::CMagicSkillMng(CGameProcMain* pGameProcMain)
{
	m_pGameProcMain               = pGameProcMain;
	m_dwRegionMagicState          = 0;
	m_dwCastingStateNonAction     = 0;
	m_fCastTimeNonAction          = 0.0f;
	m_dwNonActionMagicID          = 0;
	m_iNonActionMagicTarget       = -1;
	//m_fRecastTimeNonAction = 0.0f;

	m_iMyRegionTargetFXID         = 0;
	m_fZonePointerRadius          = -1.0f;
	m_fZonePointerRadiusEffective = 0.0f;
	m_fZonePointerRotRad          = 0.0f;

	Init();
}

void CMagicSkillMng::Init()
{
	m_pTbl_Type_1 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_1>;
	m_pTbl_Type_1->LoadFromFile("Data\\Skill_Magic_1.tbl");

	m_pTbl_Type_2 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_2>;
	m_pTbl_Type_2->LoadFromFile("Data\\Skill_Magic_2.tbl");

	m_pTbl_Type_3 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_3>;
	m_pTbl_Type_3->LoadFromFile("Data\\Skill_Magic_3.tbl");

	m_pTbl_Type_4 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_4>;
	m_pTbl_Type_4->LoadFromFile("Data\\Skill_Magic_4.tbl");

	//	m_pTbl_Type_6 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_6>;
	//	m_pTbl_Type_6->LoadFromFile("Data\\Skill_Magic_6.tbl");

	m_pTbl_Type_7 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_7>;
	m_pTbl_Type_7->LoadFromFile("Data\\Skill_Magic_7.tbl");

	//	m_pTbl_Type_9 = new CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_9>;
	//	m_pTbl_Type_9->LoadFromFile("Data\\Skill_Magic_9.tbl");

	m_MySelf.clear();

	m_iTarget = -1;
	m_vTargetPos.Set(0, 0, 0);

	//m_fRecastTime = 0.0f;
	m_fDelay             = 0.0f;

	m_dwRegionMagicState = 0;

	InitType4();

	m_iMyRegionTargetFXID = 0;
	/*
	__InfoPlayerBase* pInfoBase = &(s_pPlayer->m_InfoBase);
	if( pInfoBase->eClass==CLASS_KA_ROGUE || pInfoBase->eClass==CLASS_KA_HUNTER || pInfoBase->eClass==CLASS_KA_PENETRATOR )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_KA_ROGUE;
	}
	else if( pInfoBase->eClass==CLASS_KA_WIZARD || pInfoBase->eClass==CLASS_KA_SORCERER || pInfoBase->eClass==CLASS_KA_NECROMANCER )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_KA_WIZARD;
	}
	else if( pInfoBase->eClass==CLASS_KA_PRIEST || pInfoBase->eClass==CLASS_KA_SHAMAN || pInfoBase->eClass==CLASS_KA_DARKPRIEST )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_KA_PRIEST;
	}
	else if( pInfoBase->eClass==CLASS_EL_ROGUE || pInfoBase->eClass==CLASS_EL_RANGER || pInfoBase->eClass==CLASS_EL_ASSASIN )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_EL_ROGUE;
	}
	else if( pInfoBase->eClass==CLASS_EL_WIZARD || pInfoBase->eClass==CLASS_EL_MAGE || pInfoBase->eClass==CLASS_EL_ENCHANTER )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_EL_WIZARD;
	}
	else if( pInfoBase->eClass==CLASS_EL_PRIEST || pInfoBase->eClass==CLASS_EL_CLERIC || pInfoBase->eClass==CLASS_EL_DRUID )
	{
		m_iMyRegionTargetFXID = FXID_REGION_TARGET_EL_PRIEST;
	}
	*/
}

CMagicSkillMng::~CMagicSkillMng()
{
	m_pGameProcMain = nullptr;

	if (m_pTbl_Type_1 != nullptr)
	{
		delete m_pTbl_Type_1;
		m_pTbl_Type_1 = nullptr;
	}
	if (m_pTbl_Type_2 != nullptr)
	{
		delete m_pTbl_Type_2;
		m_pTbl_Type_2 = nullptr;
	}
	if (m_pTbl_Type_3 != nullptr)
	{
		delete m_pTbl_Type_3;
		m_pTbl_Type_3 = nullptr;
	}
	if (m_pTbl_Type_4 != nullptr)
	{
		delete m_pTbl_Type_4;
		m_pTbl_Type_4 = nullptr;
	}
	//	if(m_pTbl_Type_6 != nullptr) { delete m_pTbl_Type_6; m_pTbl_Type_6 = nullptr; }
	if (m_pTbl_Type_7 != nullptr)
	{
		delete m_pTbl_Type_7;
		m_pTbl_Type_7 = nullptr;
	}
	//	if(m_pTbl_Type_9 != nullptr) { delete m_pTbl_Type_9; m_pTbl_Type_9 = nullptr; }
	//	if(m_pTbl_Type_10 != nullptr) { delete m_pTbl_Type_10; m_pTbl_Type_10 = nullptr; }
}

//
//
//
bool CMagicSkillMng::IsCasting()
{
	if (s_pPlayer->m_dwMagicID != 0xffffffff || s_pPlayer->m_bStun == true || m_fDelay > 0.0f)
		return true;

	// myko: skill cikmis, sadece birakma animasyonu oynuyorsa siradaki skill / saldiri beklemesin.
	// (Eskiden animasyon donup kaldiginda karakter saniyelerce PSA_SPELLMAGIC'te kaliyor ve
	// hareket etmeden yeni skill cikmiyordu.)
	if (s_pPlayer->State() == PSA_SPELLMAGIC && m_fMykoReleaseLeft < 0.0f)
		return true;

	return false;
}

// returns true if the player is currently equipping the required item group
bool CMagicSkillMng::HasEquippedRequiredItemGroup(const __TABLE_UPC_SKILL* pSkill) const
{
	int LeftItem       = s_pPlayer->ItemClass_LeftHand();
	int RightItem      = s_pPlayer->ItemClass_RightHand();

	int LeftItemGroup  = LeftItem / 10;
	int RightItemGroup = RightItem / 10;

	if (pSkill->dwNeedItem != 9 && pSkill->dwNeedItem != 0 && pSkill->dwNeedItem != static_cast<uint32_t>(LeftItemGroup)
		&& pSkill->dwNeedItem != static_cast<uint32_t>(RightItemGroup))
		return false;

	return true;
}

// returns true if the player is currently equipping a weapon, if applicable
bool CMagicSkillMng::HasRequiredWeaponEquipped(const __TABLE_UPC_SKILL* pSkill) const
{
	// NOTE: Officially this is explicitly == 0, but only for CheckValidSkillMagic().
	// We'll just keep it consistent with the logic enforced on cast, as that's the real enforcer here.
	if (pSkill->dwNeedItem != 9 && !s_pPlayer->HasWeaponEquipped())
		return false;

	return true;
}

bool CMagicSkillMng::HasRequiredMana(const __TABLE_UPC_SKILL* pSkill) const
{
	return s_pPlayer->m_InfoExt.iMSP >= pSkill->iExhaustMSP;
}

bool CMagicSkillMng::HasRequiredHealth(const __TABLE_UPC_SKILL* pSkill) const
{
	// Ignore HP requirement for Sacrifice skill.
	if (pSkill->iExhaustHP >= 10000)
		return true;

	return s_pPlayer->m_InfoBase.iHP >= pSkill->iExhaustHP;
}

bool CMagicSkillMng::HasRequiredExhaustItem(const __TABLE_UPC_SKILL* pSkill, bool* reportError /*= nullptr*/) const
{
	if (pSkill->dwExhaustItem == 0)
		return true;

	int NumItem = m_pGameProcMain->m_pUIInventory->GetCountInInvByID(pSkill->dwExhaustItem);

	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
	{
		__TABLE_UPC_SKILL_TYPE_2* pType2 = m_pTbl_Type_2->Find(pSkill->dwID);
		if (pType2 == nullptr)
			return false;

		if (NumItem < pType2->iNumArrow)
		{
			if (reportError != nullptr)
				*reportError = true;

			return false;
		}
	}
	else
	{
		if (NumItem < 1)
		{
			if (reportError != nullptr)
				*reportError = true;

			return false;
		}
	}

	// Myko: Absolute Power -> parsomenin yaninda Stone of Mage da olmali (sunucu 1 tas dusurur)
	if (pSkill->dwExhaustItem == 379065000 && m_pGameProcMain->m_pUIInventory->GetCountInInvByID(379061000) < 1)
	{
		if (reportError != nullptr)
		{
			*reportError = true;
			m_pGameProcMain->MsgOutput("Absolute Power: cantada Stone of Mage olmali.", 0xffff8080);
		}
		return false;
	}

	__TABLE_ITEM_BASIC* pItem  = nullptr;
	__TABLE_ITEM_EXT* pItemExt = nullptr;

	pItem                      = s_pTbl_Items_Basic.Find(pSkill->dwExhaustItem / 1000 * 1000);
	if (pItem != nullptr && pItem->byExtIndex >= 0 && pItem->byExtIndex < MAX_ITEM_EXTENSION)
		pItemExt = s_pTbl_Items_Exts[pItem->byExtIndex].Find(pSkill->dwExhaustItem % 1000);
	if (pItem == nullptr || pItemExt == nullptr)
	{
		__ASSERT(0, "NULL Item");
		CLogWriter::Write("MyInfo - Inv - Unknown Item {}, IDNumber", pSkill->dwExhaustItem);
		return false; // 아이템이 없으면..
	}

	if (pItem->byAttachPoint == ITEM_LIMITED_EXHAUST)
	{
		// 종족 체크..
		switch (pItem->byNeedRace)
		{
			case 0:
				break;

			default:
				if (pItem->byNeedRace != s_pPlayer->m_InfoBase.eRace)
					return false;
				break;
		}

		// 직업 체크..
		if (pItem->byNeedClass != 0)
		{
			switch (pItem->byNeedClass)
			{
				case CLASS_KINDOF_WARRIOR:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_WARRIOR:
						case CLASS_KA_BERSERKER:
						case CLASS_KA_GUARDIAN:
						case CLASS_EL_WARRIOR:
						case CLASS_EL_BLADE:
						case CLASS_EL_PROTECTOR:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_ROGUE:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_ROGUE:
						case CLASS_KA_HUNTER:
						case CLASS_KA_PENETRATOR:
						case CLASS_EL_ROGUE:
						case CLASS_EL_RANGER:
						case CLASS_EL_ASSASSIN:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_WIZARD:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_WIZARD:
						case CLASS_KA_SORCERER:
						case CLASS_KA_NECROMANCER:
						case CLASS_EL_WIZARD:
						case CLASS_EL_MAGE:
						case CLASS_EL_ENCHANTER:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_PRIEST:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_PRIEST:
						case CLASS_KA_SHAMAN:
						case CLASS_KA_DARKPRIEST:
						case CLASS_EL_PRIEST:
						case CLASS_EL_CLERIC:
						case CLASS_EL_DRUID:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_ATTACK_WARRIOR:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_BERSERKER:
						case CLASS_EL_BLADE:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_DEFEND_WARRIOR:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_GUARDIAN:
						case CLASS_EL_PROTECTOR:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_ARCHER:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_HUNTER:
						case CLASS_EL_RANGER:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_ASSASSIN:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_PENETRATOR:
						case CLASS_EL_ASSASSIN:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_ATTACK_WIZARD:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_SORCERER:
						case CLASS_EL_MAGE:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_PET_WIZARD:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_NECROMANCER:
						case CLASS_EL_ENCHANTER:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_HEAL_PRIEST:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_SHAMAN:
						case CLASS_EL_CLERIC:
							break;
						default:
							return false;
					}
					break;

				case CLASS_KINDOF_CURSE_PRIEST:
					switch (s_pPlayer->m_InfoBase.eClass)
					{
						case CLASS_KA_DARKPRIEST:
						case CLASS_EL_DRUID:
							break;
						default:
							return false;
					}
					break;

				default:
					if (s_pPlayer->m_InfoBase.eClass != pItem->byNeedClass)
						return false;
					break;
			}
		}

		// 요구레벨 체크..
		if (s_pPlayer->m_InfoBase.iLevel < pItem->cNeedLevel + pItemExt->siNeedLevel)
			return false;

		// 요구 능력치 체크..
		int iNeedValue = pItem->byNeedStrength;
		if (iNeedValue != 0)
			iNeedValue += pItemExt->siNeedStrength;
		if (iNeedValue > 0 && s_pPlayer->m_InfoExt.iStrength < iNeedValue)
			return false;

		iNeedValue = pItem->byNeedStamina;
		if (iNeedValue != 0)
			iNeedValue += pItemExt->siNeedStamina;
		if (iNeedValue > 0 && s_pPlayer->m_InfoExt.iStamina < iNeedValue)
			return false;

		iNeedValue = pItem->byNeedDexterity;
		if (iNeedValue != 0)
			iNeedValue += pItemExt->siNeedDexterity;
		if (iNeedValue > 0 && s_pPlayer->m_InfoExt.iDexterity < iNeedValue)
			return false;

		iNeedValue = pItem->byNeedInteli;
		if (iNeedValue != 0)
			iNeedValue += pItemExt->siNeedInteli;
		if (iNeedValue > 0 && s_pPlayer->m_InfoExt.iIntelligence < iNeedValue)
			return false;

		iNeedValue = pItem->byNeedMagicAttack;
		if (iNeedValue != 0)
			iNeedValue += pItemExt->siNeedMagicAttack;
		if (iNeedValue > 0 && s_pPlayer->m_InfoExt.iAttack < iNeedValue)
			return false;
	}

	return true;
}

// Visually disables skills on the skillbar (CUIHotKeyDlg) and skill tree (CUISkillTreeDlg)
bool CMagicSkillMng::CheckValidSkillMagic(const __TABLE_UPC_SKILL* pSkill) const
{
	if (!HasRequiredMana(pSkill))
		return false;

	if (!HasRequiredHealth(pSkill))
		return false;

	if (!HasEquippedRequiredItemGroup(pSkill))
		return false;

	if (!HasRequiredWeaponEquipped(pSkill))
		return false;

	if (!HasRequiredExhaustItem(pSkill))
		return false;

	return true;
}

bool CMagicSkillMng::CheckValidCondition(int iTargetID, const __TABLE_UPC_SKILL* pSkill) const
{
	e_Class_Represent Class = GetRepresentClass(s_pPlayer->m_InfoBase.eClass);

	if (pSkill->iNeedSkill != 0)
	{
		if (Class == CLASS_REPRESENT_WARRIOR)
		{
			int NeedSkill = pSkill->iNeedSkill / 10;
			if (NeedSkill != CLASS_KA_WARRIOR && NeedSkill != CLASS_KA_BERSERKER && NeedSkill != CLASS_KA_GUARDIAN
				&& NeedSkill != CLASS_EL_WARRIOR && NeedSkill != CLASS_EL_BLADE && NeedSkill != CLASS_EL_PROTECTOR)
			{
				std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_DIFFURENTCLASS);
				m_pGameProcMain->MsgOutput(buff, 0xffffff00);
				return false;
			}
		}
		else if (Class == CLASS_REPRESENT_ROGUE)
		{
			int NeedSkill = pSkill->iNeedSkill / 10;
			if (NeedSkill != CLASS_KA_ROGUE && NeedSkill != CLASS_KA_HUNTER && NeedSkill != CLASS_KA_PENETRATOR
				&& NeedSkill != CLASS_EL_ROGUE && NeedSkill != CLASS_EL_RANGER && NeedSkill != CLASS_EL_ASSASSIN)
			{
				std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_DIFFURENTCLASS);
				m_pGameProcMain->MsgOutput(buff, 0xffffff00);
				return false;
			}
		}
		else if (Class == CLASS_REPRESENT_WIZARD)
		{
			int NeedSkill = pSkill->iNeedSkill / 10;
			if (NeedSkill != CLASS_KA_WIZARD && NeedSkill != CLASS_KA_SORCERER && NeedSkill != CLASS_KA_NECROMANCER
				&& NeedSkill != CLASS_EL_WIZARD && NeedSkill != CLASS_EL_MAGE && NeedSkill != CLASS_EL_ENCHANTER)
			{
				std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_DIFFURENTCLASS);
				m_pGameProcMain->MsgOutput(buff, 0xffffff00);
				return false;
			}
		}
		else if (Class == CLASS_REPRESENT_PRIEST)
		{
			int NeedSkill = pSkill->iNeedSkill / 10;
			if (NeedSkill != CLASS_KA_PRIEST && NeedSkill != CLASS_KA_DARKPRIEST && NeedSkill != CLASS_KA_SHAMAN
				&& NeedSkill != CLASS_EL_PRIEST && NeedSkill != CLASS_EL_CLERIC && NeedSkill != CLASS_EL_DRUID)
			{
				std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_DIFFURENTCLASS);
				m_pGameProcMain->MsgOutput(buff, 0xffffff00);
				return false;
			}
		}
	}

	if (!HasRequiredMana(pSkill))
	{
		std::string buff;

		if (Class == CLASS_REPRESENT_PRIEST || Class == CLASS_REPRESENT_WIZARD)
		{
			buff = fmt::format_text_resource(IDS_MSG_CASTING_FAIL_LACK_MP);
			m_pGameProcMain->MsgOutput(buff, 0xffffff00);
		}
		else if (Class == CLASS_REPRESENT_WARRIOR || Class == CLASS_REPRESENT_ROGUE)
		{
			buff = fmt::format_text_resource(IDS_SKILL_FAIL_LACK_SP);
			m_pGameProcMain->MsgOutput(buff, 0xffffff00);
		}

		return false;
	}

	if (!HasRequiredHealth(pSkill))
	{
		std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_LACK_HP);
		m_pGameProcMain->MsgOutput(buff, 0xffffff00);
		return false;
	}

	if (!HasEquippedRequiredItemGroup(pSkill))
	{
		std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_INVALID_ITEM);
		m_pGameProcMain->MsgOutput(buff, 0xffffff00);
		return false;
	}

	if (!HasRequiredWeaponEquipped(pSkill))
	{
		std::string buff = fmt::format_text_resource(IDS_SKILL_FAIL_PLEASE_EQUIP_YOUR_WEAPON);
		m_pGameProcMain->MsgOutput(buff, 0xffffff00);
		return false;
	}

	bool reportError = false;
	if (!HasRequiredExhaustItem(pSkill, &reportError))
	{
		if (reportError)
		{
			std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_LACK_ITEM);
			m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
		}
		return false;
	}

	if ((pSkill->dw1stTableType == 3 || pSkill->dw2ndTableType == 3) && pSkill->iTarget == SKILLMAGIC_TARGET_SELF)
	{
		__TABLE_UPC_SKILL_TYPE_3* pType3 = m_pTbl_Type_3->Find(pSkill->dwID);
		if (pType3 == nullptr)
			return false;

		int key = 0;
		if (pType3->iStartDamage > 0 || (pType3->iStartDamage == 0 && pType3->iDuraDamage > 0))
			key = DDTYPE_TYPE3_DUR_OUR;
		else
			key = DDTYPE_TYPE3_DUR_ENEMY;

		key += pType3->iDDType;

		if (key == DDTYPE_TYPE3_DUR_OUR)
		{
			if (m_ListBuffTypeID.contains(key))
				return false;
		}
	}

	if ((pSkill->dw1stTableType == 4 || pSkill->dw2ndTableType == 4)
		&& (pSkill->iTarget == SKILLMAGIC_TARGET_SELF || iTargetID == s_pPlayer->IDNumber()))
	{
		__TABLE_UPC_SKILL_TYPE_4* pType4 = m_pTbl_Type_4->Find(pSkill->dwID);
		if (pType4 == nullptr)
			return false;

		switch (pType4->iBuffType)
		{
			case BUFFTYPE_MAXHP:
				if (m_iMaxHP != 0)
					return false;
				break;

			case BUFFTYPE_AC:
				if (m_iAC != 0)
					return false;
				break;

			case BUFFTYPE_ATTACK:
				if (m_iAttack != 0)
					return false;
				break;

			case BUFFTYPE_ATTACKSPEED:
				if (m_fAttackSpeed != 1.0f)
					return false;
				break;

			case BUFFTYPE_SPEED:
				if (m_fSpeed != 1.0f)
					return false;
				break;

			case BUFFTYPE_ABILITY:
				if (m_iStr != 0 || m_iSta != 0 || m_iDex != 0 || m_iInt != 0 || m_iMAP != 0)
					return false;
				break;

			case BUFFTYPE_RESIST:
				if (m_iFireR != 0 || m_iColdR != 0 || m_iLightningR != 0 || m_iMagicR != 0 || m_iDeseaseR != 0 || m_iPoisonR != 0)
					return false;
				break;

			default:
				break;
		}
	}

	/////////////////////////////////////////////////////////////////////////////////////////////////////
	// 스킬 사용시 오브젝트 체크
	CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(iTargetID, false);
	if (pTarget == nullptr)
		return true;

	__Vector3 vNormal, vMyPos, vGap, vDir, vSkillPos;

	vMyPos    = s_pPlayer->Position();
	vMyPos.y += s_pPlayer->Height() / 2;

	vDir      = (pTarget->Position() + pTarget->Height() / 2) - vMyPos;
	vGap      = vDir;
	vDir.Normalize();

	bool bColShape = ACT_WORLD->CheckCollisionWithShape(vMyPos, vDir, vGap.Magnitude(), &vSkillPos, &vNormal);

	switch (pSkill->iTarget)
	{
		case SKILLMAGIC_TARGET_NPC_ONLY:
			if (bColShape)
			{
				std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_OBJECT_BLOCK);
				m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
				return false;
			}
			break;

		case SKILLMAGIC_TARGET_ENEMY_ONLY:
			if (s_pPlayer->IsHostileTarget(pTarget))
			{
				if (bColShape)
				{
					std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_OBJECT_BLOCK);
					m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
					return false;
				}
			}
			break;

		case SKILLMAGIC_TARGET_ALL:
			if (bColShape)
			{
				std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_OBJECT_BLOCK);
				m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
				return false;
			}
			break;

		case SKILLMAGIC_TARGET_DEAD_FRIEND_ONLY:
			if (!s_pPlayer->IsHostileTarget(pTarget) && pTarget->IsDead())
			{
				if (bColShape)
				{
					std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_OBJECT_BLOCK);
					m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
					return false;
				}
			}
			break;

		default:
			break;
	}

	// 스킬 사용시 오브젝트 체크
	/////////////////////////////////////////////////////////////////////////////////////////////////////

	return true;
}

//
///
//
bool CMagicSkillMng::MsgSend_MagicProcess(int iTargetID, __TABLE_UPC_SKILL* pSkill)
{
	//if(m_fRecastTime > 0.0f) return;//recast time이 아직 안되었네..^^
	m_bMykoGeciciRet = false;
	if (s_pPlayer->IsDead())
		return false; // 죽어 있네.. ^^

	///////////////////////////////////////////////////////////////////////////////////
	// 스킬 쓸 조건이 되는지 검사...
	// Existing validity checks
	if (pSkill == nullptr)
		return false;
	// myko: pazari acik satici skill kullanamaz -> "pazar kapansin mi?"
	if (m_pGameProcMain != nullptr && m_pGameProcMain->m_pMykoPazar != nullptr && m_pGameProcMain->m_pMykoPazar->Satiyor())
	{
		m_pGameProcMain->m_pMykoPazar->KapatmaSor();
		return false;
	}
	// myko: dusmana atilan skill (hedefli): hedef secili degilse ya da hedef olu / cani 0 ise skill hic baslamaz
	// (animasyon yok, "Skill failed" yok, sunucuya gitmez).
	if ((pSkill->iTarget == SKILLMAGIC_TARGET_ENEMY_ONLY || pSkill->iTarget == SKILLMAGIC_TARGET_NPC_ONLY)
		&& m_pGameProcMain != nullptr)
	{
		CPlayerBase* pHedef = m_pGameProcMain->CharacterGetByID(iTargetID, false);
		if (pHedef == nullptr || pHedef->IsDead() || (pHedef->m_InfoBase.iHPMax > 0 && pHedef->m_InfoBase.iHP <= 0))
			return false;
	}
	// myko: Multiple Shot (x515) / Arrow Shower (x555): secili hedef saldirilamayan bir karakterse (PvP alani degil)
	// hicbir sey olmaz: skill yok, animasyon yok, iptal yok, "Skill failed" yok.
	if (MykoMeslek(pSkill) == 2 && (pSkill->dwID % 1000 == 515 || pSkill->dwID % 1000 == 555))
	{
		CPlayerOther* pKarakter = s_pOPMgr->UPCGetByID(iTargetID, false);
		if (pKarakter != nullptr && !s_pPlayer->IsHostileTarget(pKarakter))
			return false;
	}
	// myko: okcu ayni-skill kilidinin kisa animasyonu sadece o skile aittir: baska bir skill kullanilinca
	// o animasyon hemen temizlenir, yeni skill kendi animasyonuyla normal calisir.
	if (m_fMykoFailLeft > 0.0f && m_dwMykoFailSkill != 0 && m_dwMykoFailSkill != pSkill->dwID)
	{
		m_fMykoFailLeft   = 0.0f;
		m_dwMykoFailSkill = 0;
		s_pPlayer->m_fMykoSkillAniHiz = 1.0f;
		if (!s_pPlayer->IsDead() && s_pPlayer->m_dwMagicID == 0xffffffff)
		{
			s_pPlayer->AnimationClear();
			s_pPlayer->Action(PSA_BASIC, true);
		}
	}
	// myko: animasyonu olmayan skill (iksir gibi degil, sinif skili; ornek Light Feet)
	const bool bMykoAnimYok = MykoAnimsiz(pSkill);
	// myko: animasyonsuz sureli skill: sag usteki simgesi bitmeden tekrar kullanilamaz. Sadece "Skill failed" yazar.
	if (bMykoAnimYok && MykoIsGatedSkill(pSkill) && m_pGameProcMain != nullptr
		&& m_pGameProcMain->m_pUIStateBarAndMiniMap != nullptr
		&& m_pGameProcMain->m_pUIStateBarAndMiniMap->MykoBuffVar(pSkill->dwID))
	{
		MykoKomboMesaj();
		return false;
	}
	// myko: kosarken skill: karakter durur. (animasyonsuz skiller durmadan, kosarken direkt kullanilir)
	//  - sol tus basili tutularak fareye yuruyorsa: durur, skill hareketi oynar ve iptal olur (sunucuya gitmez),
	//    0.3 sn sonra fare yine takip edilir.
	//  - degilse durur ve skill normal kullanilir.
	//  - sol tus basili durma/iptal kurali SADECE okcu Multiple Shot (x515) / Arrow Shower (x555) icindir.
	//    Diger skiller sol tus basiliyken eski haliyle (dokunulmadan) calisir.
	const bool bMykoOkcuKilit = MykoMeslek(pSkill) == 2 && (pSkill->dwID % 1000 == 515 || pSkill->dwID % 1000 == 555);
	const bool bMykoBasili    = m_pGameProcMain != nullptr && m_pGameProcMain->m_bMykoBasiliYuruyor;
	const bool bMykoDuruyor = bMykoOkcuKilit && m_pGameProcMain != nullptr && CN3Base::TimeGet() < m_pGameProcMain->m_fMykoHareketBekle;
	if (!bMykoAnimYok && MykoIsGatedSkill(pSkill) && m_pGameProcMain != nullptr && (bMykoOkcuKilit || !bMykoBasili)
		&& (s_pPlayer->StateMove() != PSM_STOP || bMykoDuruyor))
	{
		if (bMykoOkcuKilit && bMykoBasili)
		{
			if (bMykoDuruyor)
				return false;
			m_pGameProcMain->CommandMove(MD_STOP, true);
			m_pGameProcMain->m_fMykoHareketBekle = CN3Base::TimeGet() + 0.3f;
			if (!IsCasting() && s_pPlayer->m_dwMagicID == 0xffffffff)
			{
				int iAni = pSkill->iSelfAnimID1;
				if (iAni <= 0)
				{
					__TABLE_UPC_SKILL_TYPE_1* pType1 = m_pTbl_Type_1->Find(pSkill->dwID);
					if (pType1 != nullptr && pType1->iNumCombo > 0)
						iAni = pType1->iAct[0];
				}
				if (iAni > 0)
				{
					s_pPlayer->AnimationClear();
					s_pPlayer->AnimationAdd(static_cast<e_Ani>(iAni), true);
					m_bMykoSkillAnim  = false;
					m_fMykoFailLeft   = 0.3f;
					m_dwMykoFailSkill = pSkill->dwID;
				}
			}
			return false;
		}
		m_pGameProcMain->CommandMove(MD_STOP, true);
	}
	// myko: Cat's Eyes (x715) ile Lupine Eyes (x735) ayni anda kullanilamaz
	if (MykoMeslek(pSkill) == 2 && (pSkill->dwID % 1000 == 715 || pSkill->dwID % 1000 == 735) && m_pGameProcMain != nullptr)
	{
		const int iIstenen = pSkill->dwID % 1000 == 735 ? 4 : 3;
		if (m_pGameProcMain->m_iMykoGoz != 0 && m_pGameProcMain->m_iMykoGoz != iIstenen)
		{
			m_pGameProcMain->MsgOutput(iIstenen == 4 ? "Cat's Eyes acikken Lupine Eyes kullanilamaz."
													 : "Lupine Eyes acikken Cat's Eyes kullanilamaz.",
				0xffff4040);
			return false;
		}
	}
	// myko: okcu Multiple Shot (x515) / Arrow Shower (x555): ayni skill ust uste 1 sn icinde kullanilamaz
	// (Skill failed). Arada baska skill ciktiysa (kombo: A -> B -> A) bekleme yok.
	if (MykoMeslek(pSkill) == 2 && (pSkill->dwID % 1000 == 515 || pSkill->dwID % 1000 == 555)
		&& m_dwMykoSonCikan == pSkill->dwID && CN3Base::TimeGet() - m_fMykoSonCikanZaman < 1.0f)
	{
		// Skill failed: 1 sn kilit her basarisiz denemede bastan baslar. Animasyon yine oynar, 0.3 sn sonra kesilir.
		m_fMykoSonCikanZaman = CN3Base::TimeGet();
		if (s_pPlayer != nullptr && !s_pPlayer->IsDead() && !IsCasting() && s_pPlayer->m_dwMagicID == 0xffffffff
			&& pSkill->iSelfAnimID1 > 0)
		{
			CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(s_pPlayer->m_iIDTarget, true);
			if (pTarget != nullptr)
				s_pPlayer->RotateTo(pTarget);
			s_pPlayer->AnimationClear();
			s_pPlayer->AnimationAdd(static_cast<e_Ani>(pSkill->iSelfAnimID1), true);
			m_bMykoSkillAnim  = false;
			m_fMykoFailLeft   = 0.3f;
			m_dwMykoFailSkill = pSkill->dwID;
		}
		// myko: Skill failed sonrasi baska skiller hic beklemeden kullanilabilir
		m_fMykoBeklemeLeft = 0.0f;
		m_fMykoSonSkill    = -100.0f;
		m_fDelay           = 0.0f;
		m_bMykoReleaseLock = false;
		m_fMykoReleaseLeft = -1.0f;
		m_pGameProcMain->MsgOutput("Skill failed", 0xffff4040);
		return false;
	}
	// myko: yakin dovus kombo kurali
	//  - skill animasyonu bitmeden yeni skill yok (R / W / S / yere sol tik animasyonu keser = kombo)
	//  - kombo ile kesildiyse ve bir onceki yakin dovus skilinden bu skilin kombo suresi (normal 0.8 sn) gecmediyse:
	//    animasyon oynar, 0.2 sn sonra kesilir, "Skill failed"; sure bastan sayilir.
	// myko: duz vurus (R) kombo suresi: R vurusundan sonra bu sure gecmeden skill kullanilamaz (5 numarali satir)
	// myko: animasyon suresi ayarli skilin animasyonu bitmeden yeni skill yok (R / W / S / hareket keser)
	if (MykoIsGatedSkill(pSkill) && m_bMykoReleaseLock && m_fMykoReleaseLeft > 0.0f)
	{
		m_bMykoGeciciRet = true;
		return false;
	}
	// myko: skill editorundeki gorunmez bekleme: bir onceki skilin beklemesi bitmeden yeni skill sessizce bekler
	if (MykoIsGatedSkill(pSkill) && m_fMykoBeklemeLeft > 0.0f)
	{
		m_bMykoGeciciRet = true;
		return false;
	}
	if (MykoIsGatedSkill(pSkill) && MykoMeslek(pSkill) != 2) // myko: rogue (assassin) R vurusundan sonra beklemez
	{
		const int iRMs = MykoOzelMs(5);
		if (iRMs > 0 && CN3Base::TimeGet() - s_fMykoSonR < iRMs / 1000.0f)
		{
			MykoKomboMesaj();
			return false;
		}
	}
	if (MykoIsMeleeSkill(pSkill))
	{
		if (MykoSkillAnimPlaying())
		{
			m_bMykoGeciciRet = true;
			return false;
		}
		if (m_bMykoComboOpen && CN3Base::TimeGet() - m_fMykoLastMelee < MykoComboSec(pSkill))
		{
			MykoComboFail(pSkill);
			return false;
		}
	}
	else if (MykoIsGatedSkill(pSkill) && CN3Base::TimeGet() - m_fMykoSonSkill < MykoComboSec(pSkill))
	{
		// myko: ok / buyu / alan skilleri: bir onceki skilden bu skilin kombo suresi gecmeden kullanilamaz
		// (skill editorunde skille ya da meslege ozel; ayarlanmadiysa sinir yok)
		MykoKomboMesaj();
		return false;
	}
	else if (MykoSkillAnimPlaying() && MykoDengeAl(MykoDenge::C_OTO_OK_SKILL_BEKLER) >= 0.5)
	{
		// R acikken otomatik ok atisi skill animasyonunu kesmesin; R'ye yeniden basmak keser (kombo).
		// Denge editorunde kapali (varsayilan): otomatik ok hic beklemez (29.11 surumunde ok gec cikiyordu).
		m_bMykoGeciciRet = true;
		return false;
	}

	// Check cooldowns first
	auto itRecast    = m_RecastTimes.find(pSkill->dwID);
	auto itNonAction = m_NonActionRecastTimes.find(pSkill->dwID);

	if (pSkill->iSelfAnimID1 > 0) // Casting skill with animation
	{
		if (IsCasting() || (itRecast != m_RecastTimes.end() && itRecast->second > 0))
		{
			m_bMykoGeciciRet = true;
			return false;
		}
	}
	else // Instant/non-action skill
	{
		if (itNonAction != m_NonActionRecastTimes.end() && itNonAction->second > 0)
			return false;
		// myko: bekleme artik skill cikinca basliyor; hazirlanirken ayni skille tekrar basmak hazirligi bastan baslatmasin
		if (m_dwCastingStateNonAction == 1 && m_dwNonActionMagicID == pSkill->dwID)
			return false;
		m_dwCastingStateNonAction = 0;
		m_fCastTimeNonAction      = 0.0f;
		m_dwNonActionMagicID      = 0;
		m_iNonActionMagicTarget   = -1;
	}

	if (!CheckValidCondition(iTargetID, pSkill))
		return false;

	// 스킬 쓸 조건이 되는지 검사 끝...
	///////////////////////////////////////////////////////////////////////////////////
	__InfoPlayerBase* pInfoBase = &s_pPlayer->m_InfoBase;
	CPlayerBase* pTarget        = m_pGameProcMain->CharacterGetByID(iTargetID, false);

	//지역마법타겟 초기화..
	CGameProcedure::s_pFX->Stop(s_pPlayer->IDNumber(), s_pPlayer->IDNumber(), m_iMyRegionTargetFXID, m_iMyRegionTargetFXID, true);

	CancelZonePointer();

	m_dwRegionMagicState = 0;
	if (m_iMyRegionTargetFXID == 0)
	{
		if (pInfoBase->eNation == NATION_KARUS)
			m_iMyRegionTargetFXID = FXID_REGION_TARGET_KA_WIZARD;
		else if (pInfoBase->eNation == NATION_ELMORAD)
			m_iMyRegionTargetFXID = FXID_REGION_TARGET_EL_WIZARD;
	}
	//

	//	if(!pTarget) return false;//임시 일단 죽어 있다면 리턴을 한다.

	float fDist = s_pPlayer->Radius() + 1.0f; // 공격 거리제한..
	if (pTarget != nullptr)
		fDist += pTarget->Radius();

	switch (pSkill->iTarget)
	{
		case SKILLMAGIC_TARGET_SELF:
			StartSkillMagicAtTargetPacket(pSkill, (int16_t) s_pPlayer->IDNumber());
			return true;

		case SKILLMAGIC_TARGET_FRIEND_WITHME:
			if (pTarget == nullptr)
			{
				StartSkillMagicAtTargetPacket(pSkill, (int16_t) s_pPlayer->IDNumber());
				return true;
			}
			else if (!s_pPlayer->IsHostileTarget(pTarget))
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;

		case SKILLMAGIC_TARGET_FRIEND_ONLY:
			if (pTarget != nullptr && !s_pPlayer->IsHostileTarget(pTarget))
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;

		case SKILLMAGIC_TARGET_PARTY:
		{
			__InfoPartyOrForce* pInfo = (__InfoPartyOrForce*) m_pGameProcMain->m_pUIPartyOrForce->MemberInfoGetSelected();

			// Myko: Summon Friend -> parti penceresinde secili uye (ayni haritada nerede olursa olsun, Moradon'da
			// karsi irktan da olsa) cagrilir. Kendini cagirmaya calisirsa 0.5 sn sonra iptal + "Skill failed".
			if (pSkill->dw1stTableType == 8 && (pSkill->dwID % 1000) == 4)
			{
				if (m_fMykoCagirIptal > 0.0f)
					return false;

				int iHedef = pInfo != nullptr ? pInfo->iID : -1;
				int iUye   = -1;
				if (iHedef < 0 && pTarget != nullptr && pTarget->IDNumber() != s_pPlayer->IDNumber()
					&& m_pGameProcMain->m_pUIPartyOrForce->MemberInfoGetByID(pTarget->IDNumber(), iUye))
					iHedef = pTarget->IDNumber();

				if (iHedef < 0 || iHedef == s_pPlayer->IDNumber())
				{
					m_fMykoCagirIptal = 0.5f;
					if (pSkill->iSelfAnimID1 > 0)
						s_pPlayer->AnimationAdd(static_cast<e_Ani>(pSkill->iSelfAnimID1), true);
					return false;
				}

				StartSkillMagicAtTargetPacket(pSkill, static_cast<int16_t>(iHedef));
				return true;
			}
			if (!pInfo && iTargetID == -1)
				pTarget = (CPlayerBase*) s_pPlayer;

			int iMemberIndex = -1;
			if (pTarget != nullptr
				&& (m_pGameProcMain->m_pUIPartyOrForce->MemberInfoGetByID(pTarget->IDNumber(), iMemberIndex)
					|| pTarget->IDNumber() == s_pPlayer->IDNumber()))
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			//거리에 상관없이 파티원들에게 쓸때...
			else if (pInfo != nullptr)
			{
				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pInfo->iID);
				return true;
			}
		}
		break;

		case SKILLMAGIC_TARGET_NPC_ONLY:
			if (pTarget != nullptr && s_pOPMgr->NPCGetByID(pTarget->IDNumber(), true))
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;

		case SKILLMAGIC_TARGET_PARTY_ALL:
			StartSkillMagicAtPosPacket(pSkill, s_pPlayer->Position());
			return true;

		case SKILLMAGIC_TARGET_ENEMY_ONLY:
			if (pTarget != nullptr && s_pPlayer->IsHostileTarget(pTarget))
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;

		case SKILLMAGIC_TARGET_ALL:
			if (pTarget != nullptr)
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;

				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;

		case SKILLMAGIC_TARGET_AREA:
			StartSkillMagicAtPosPacket(pSkill, s_pPlayer->Position());
			return true;

		case SKILLMAGIC_TARGET_AREA_ENEMY:
		case SKILLMAGIC_TARGET_AREA_FRIEND:
		case SKILLMAGIC_TARGET_AREA_ALL:
		{
			m_dwRegionMagicState = 1;
			m_dwRegionSkill      = (*pSkill);
			//			CGameProcedure::s_pFX->TriggerBundle(s_pPlayer->IDNumber(), 0, m_iMyRegionTargetFXID, m_pGameProcMain->m_vMouseLBClickedPos, m_iMyRegionTargetFXID);	//전격무기...
			CGameProcedure::s_pFX->TriggerBundle(
				s_pPlayer->IDNumber(), 0, m_iMyRegionTargetFXID, m_pGameProcMain->m_vMouseSkillPos, m_iMyRegionTargetFXID); //전격무기...

			// Zone pointer circle FX with scaling
			switch (pSkill->dw1stTableType)
			{
				case 3:
				{
					__TABLE_UPC_SKILL_TYPE_3* pType3 = m_pTbl_Type_3->Find(pSkill->dwID);
					if (pType3 != nullptr)
						m_fZonePointerRadius = pType3->iRadius - 1.0f;
				}
				break;

				case 4:
				{
					__TABLE_UPC_SKILL_TYPE_4* pType4 = m_pTbl_Type_4->Find(pSkill->dwID);
					if (pType4 != nullptr)
						m_fZonePointerRadius = pType4->iRadius - 1.0f;
				}
				break;

				case 7:
				{
					__TABLE_UPC_SKILL_TYPE_7* pType7 = m_pTbl_Type_7->Find(pSkill->dwID);
					if (pType7 != nullptr)
						m_fZonePointerRadius = pType7->iRadius - 1.0f;
				}
				break;

				default:
					return true;
			}

			m_fZonePointerRotRad          = 0.0f;
			m_fZonePointerRadiusEffective = 0.0f;

			// Start FX elements
			for (int j = 0; j < 8; j++)
			{
				CGameProcedure::s_pFX->TriggerBundle(s_pPlayer->IDNumber(), 0, FXID_ZONE_POINTER, m_pGameProcMain->m_vMouseSkillPos,
					FXID_ZONE_POINTER + j); // Unique index
			}

			return true;
		}

		case SKILLMAGIC_TARGET_DEAD_FRIEND_ONLY:
		{
			if (pTarget != nullptr && !s_pPlayer->IsHostileTarget(pTarget) && pTarget->IsDead())
			{
				if (!CheckValidDistance(pSkill, pTarget->Position(), fDist))
					return false;
				StartSkillMagicAtTargetPacket(pSkill, (int16_t) pTarget->IDNumber());
				return true;
			}
			break;
		}

		default:
			break;
	}

	return false;
}

namespace
{
// myko: ok skillerinde karakterden moba giden okun ucus hizi (denge editoru, Myko %85)
float MykoArrowFlyMul()
{
	return static_cast<float>(std::clamp(CMagicSkillMng::MykoDengeAl(MykoDenge::C_OK_UCUS_HIZI), 10.0, 500.0) / 100.0);
}

} // namespace

static float MykoReleaseMax()
{
	return static_cast<float>(std::clamp(CMagicSkillMng::MykoDengeAl(MykoDenge::C_BIRAKMA_ANIM_MAX_MS), 50.0, 10000.0) / 1000.0);
}

namespace
{
struct MykoFxVelocity
{
	explicit MykoFxVelocity(const __TABLE_UPC_SKILL* pSkill)
	{
		if (pSkill != nullptr && (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2))
			CGameProcedure::s_pFX->m_fMykoVelocityMul = MykoArrowFlyMul();
	}
	~MykoFxVelocity()
	{
		CGameProcedure::s_pFX->m_fMykoVelocityMul = 1.0f;
	}
};
} // namespace

// myko: ok skilleri (tablo tipi 2) sunucunun OK_HIZI carpaniyla hizlanir (cast, bekleme, cooldown).
float CMagicSkillMng::MykoSkillSpeed(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr || s_pPlayer == nullptr)
		return 1.0f;

	// myko: Ignition (mage ates 18; 109518 / 110518 / 209518 / 210518) diger skillerden %30 hizli:
	// hazirlama, animasyon, skill sonrasi bekleme ve cooldown 1.3 kat hizli.
	if (pSkill->dwID % 1000 == 518 && ((pSkill->dwID / 1000) % 100 == 9 || (pSkill->dwID / 1000) % 100 == 10))
		return static_cast<float>(std::clamp(MykoDengeAl(MykoDenge::C_IGNITION_HIZ), 25.0, 400.0) / 100.0);

	if (pSkill->dw1stTableType != 2 && pSkill->dw2ndTableType != 2)
		return 1.0f;

	return std::clamp(s_pPlayer->m_fArrowSpeedServer, 0.25f, 4.0f);
}

// myko: hazirlama (cast) suresi carpani, sunucunun CAST_SURESI ayari. Ok skilleri haric (onlar OK_HIZI ile hizli).
float CMagicSkillMng::MykoCastMul(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr || s_pPlayer == nullptr)
		return 1.0f;

	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
		return 1.0f;

	return std::clamp(s_pPlayer->m_fCastTimeServer, 0.25f, 4.0f);
}

int CMagicSkillMng::s_iMykoSkillDelayMs = 800; // yakin dovus kombo suresi (ms)
std::map<uint32_t, int> CMagicSkillMng::s_MykoSkillDelayMs;
std::map<uint32_t, int> CMagicSkillMng::s_MykoSkillAnimMode;
std::map<uint32_t, int> CMagicSkillMng::s_MykoSkillBeklemeMs;
std::map<uint32_t, int> CMagicSkillMng::s_MykoSkillAnimHiz;
std::map<uint32_t, int> CMagicSkillMng::s_MykoSkillAnimSureMs;

// skille ozel deger, yoksa meslege ozel (1 warrior, 2 rogue, 3 mage, 4 priest), o da yoksa -1
int CMagicSkillMng::MykoSkillOzelDeger(const std::map<uint32_t, int>& liste, const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr || !MykoIsGatedSkill(pSkill))
		return -1;
	auto it = liste.find(pSkill->dwID);
	if (it != liste.end() && it->second >= 0)
		return it->second;
	const int iMeslek = MykoMeslek(pSkill);
	if (iMeslek <= 0)
		return -1;
	it = liste.find(static_cast<uint32_t>(iMeslek));
	return it != liste.end() ? it->second : -1;
}

// 0 = gercekten beklemesiz, -1 = ayarlanmamis (eski davranis)
float CMagicSkillMng::MykoBeklemeSec(const __TABLE_UPC_SKILL* pSkill)
{
	const int ms = MykoSkillOzelDeger(s_MykoSkillBeklemeMs, pSkill);
	return ms >= 0 ? std::clamp(ms, 0, 10000) / 1000.0f : -1.0f;
}

float CMagicSkillMng::MykoAnimSure(const __TABLE_UPC_SKILL* pSkill)
{
	const int ms = MykoSkillOzelDeger(s_MykoSkillAnimSureMs, pSkill);
	return ms > 0 ? std::clamp(ms, 50, 10000) / 1000.0f : 0.0f;
}

float CMagicSkillMng::MykoAnimHiz(const __TABLE_UPC_SKILL* pSkill)
{
	const int iYuzde = MykoSkillOzelDeger(s_MykoSkillAnimHiz, pSkill);
	return iYuzde > 0 ? std::clamp(iYuzde, 10, 500) / 100.0f : 0.0f;
}
double CMagicSkillMng::s_MykoDenge[MykoDenge::ADET] = {
#define MYKO_DENGE_ISTEMCI_VARS(ad, kat, baslik, aciklama, vars, enaz, encok, istemci) static_cast<double>(vars),
	MYKO_DENGE_LISTE(MYKO_DENGE_ISTEMCI_VARS)
#undef MYKO_DENGE_ISTEMCI_VARS
};

double CMagicSkillMng::MykoDengeAl(MykoDenge::Anahtar a)
{
	if (a < 0 || a >= MykoDenge::ADET)
		return 0.0;
	return s_MykoDenge[a];
}

void CMagicSkillMng::MykoDengeAyarla(int iSira, double dDeger)
{
	if (iSira < 0 || iSira >= MykoDenge::ADET)
		return;
	const MykoDenge::Tanim& t = MykoDenge::TanimAl(iSira);
	s_MykoDenge[iSira]        = std::clamp(dDeger, t.EnAz, t.EnCok);
}

// myko: skill editorunde "hazirlama suresi 0 olsa da animasyon oynasin" secilmis mi (hazirlama animasyonu olan skill)
bool CMagicSkillMng::MykoHazirlikAnimHep(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr || pSkill->iSelfAnimID1 < 0)
		return false;
	auto it = s_MykoSkillAnimMode.find(pSkill->dwID);
	return it != s_MykoSkillAnimMode.end() && it->second == 1;
}

void CMagicSkillMng::MykoInstantAnim(__TABLE_UPC_SKILL* pSkill)
{
	if (!MykoHazirlikAnimHep(pSkill) || s_pPlayer == nullptr || s_pPlayer->IsDead())
		return;

	// hazirlama suresi 0: hazirlama yapilmadigi icin birakma animasyonu (yoksa hazirlama animasyonu) oynar
	s_pPlayer->m_iMagicAni       = pSkill->iSelfAnimID2 >= 0 ? pSkill->iSelfAnimID2 : pSkill->iSelfAnimID1;
	s_pPlayer->m_fCastFreezeTime = 0.0f;
	s_pPlayer->m_fSpellAniSpeed  = std::max(1.0f, MykoSkillSpeed(pSkill));
	if (MykoAnimHiz(pSkill) > 0.0f)
		s_pPlayer->m_fSpellAniSpeed = std::clamp(MykoSkillSpeed(pSkill) * MykoAnimHiz(pSkill), 0.1f, 9.0f);
	s_pPlayer->Action(PSA_SPELLMAGIC, false);

	const float fLen    = s_pPlayer->CurrentAniLength();
	const float fSpeed  = std::max(0.1f, s_pPlayer->m_fSpellAniSpeed);
	m_fMykoReleaseLeft  = std::clamp(fLen > 0.0f ? fLen / fSpeed : 0.5f, 0.05f, MykoReleaseMax());
	m_bMykoReleaseGated = MykoIsGatedSkill(pSkill);
}

bool CMagicSkillMng::MykoDurmazSkill(const __TABLE_UPC_SKILL* pSkill)
{
	// myko: SADECE rogue Minor Healing (x705), Evade (x710), Light Feet (x725), Safety (x730), Scaled Skin (x760):
	// animasyon yok, karakter asla durmaz (W/S, E, tiklanan yere yurume, sol tus basili). Diger skiller eski haliyle.
	if (pSkill == nullptr || MykoMeslek(pSkill) != 2)
		return false;
	switch (pSkill->dwID % 1000)
	{
		case 705:
		case 710:
		case 725:
		case 730:
		case 760:
			return true;
		default:
			return false;
	}
}

bool CMagicSkillMng::MykoAnimsiz(const __TABLE_UPC_SKILL* pSkill) const
{
	if (pSkill == nullptr)
		return false;
	if (MykoDurmazSkill(pSkill))
		return true;
	if (pSkill->iSelfAnimID1 > 0)
		return false;
	__TABLE_UPC_SKILL_TYPE_1* pT1 = m_pTbl_Type_1->Find(pSkill->dwID);
	return pT1 == nullptr || pT1->iNumCombo <= 0;
}

bool CMagicSkillMng::MykoIsGatedSkill(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr)
		return false;
	const uint32_t id = pSkill->dwID;
	if (id < 100000 || id >= 300000)
		return false; // oyuncu sinif skili degil (iksir, esya, ozel)
	const int iClass = static_cast<int>(id / 1000) % 100;
	if (iClass < 1 || iClass > 12)
		return false;
	const int iNum = static_cast<int>(id % 1000);
	const bool bRogue = iClass == 2 || iClass == 7 || iClass == 8;
	if (bRogue && (iNum == 3 || iNum == 9))
		return false; // R ile otomatik ok / mizrak atisi
	return true;
}

bool CMagicSkillMng::MykoIsMeleeSkill(const __TABLE_UPC_SKILL* pSkill)
{
	if (!MykoIsGatedSkill(pSkill))
		return false;
	if (pSkill->iTarget >= SKILLMAGIC_TARGET_AREA_ENEMY && pSkill->iTarget <= SKILLMAGIC_TARGET_AREA)
		return false; // alan skilleri haric
	return pSkill->dw1stTableType == 1 || pSkill->dw2ndTableType == 1;
}

float CMagicSkillMng::s_fMykoSonR = -100.0f;

int CMagicSkillMng::MykoOzelMs(uint32_t dwKey)
{
	auto it = s_MykoSkillDelayMs.find(dwKey);
	return it != s_MykoSkillDelayMs.end() ? it->second : 0;
}

int CMagicSkillMng::MykoMeslek(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr)
		return 0;
	switch (static_cast<int>(pSkill->dwID / 1000) % 100)
	{
		case 1:
		case 5:
		case 6:
			return 1; // warrior
		case 2:
		case 7:
		case 8:
			return 2; // rogue
		case 3:
		case 9:
		case 10:
			return 3; // mage
		case 4:
		case 11:
		case 12:
			return 4; // priest
		default:
			return 0;
	}
}

// Kombo suresi (sn): skille ozel > meslege ozel (skill editoru "Meslek kombo sureleri") > yakin dovusta 0.8, digerlerinde 0
float CMagicSkillMng::MykoComboSec(const __TABLE_UPC_SKILL* pSkill)
{
	int ms = 0;
	if (pSkill != nullptr)
	{
		ms = MykoOzelMs(pSkill->dwID);
		if (ms <= 0)
		{
			const int iMeslek = MykoMeslek(pSkill);
			if (iMeslek > 0)
				ms = MykoOzelMs(static_cast<uint32_t>(iMeslek));
		}
	}
	if (ms <= 0)
		ms = MykoIsMeleeSkill(pSkill) ? s_iMykoSkillDelayMs : 0;
	return std::clamp(ms, 0, 10000) / 1000.0f;
}

void CMagicSkillMng::MykoKomboMesaj()
{
	const float fSimdi = CN3Base::TimeGet();
	if (fSimdi - m_fMykoKomboMesaj < 0.5f)
		return;
	m_fMykoKomboMesaj = fSimdi;
	m_pGameProcMain->MsgOutput("Skill failed", 0xffff4040);
}

// Kombo acikken erken basilan yakin dovus skili: hareket oynar, 0.2 sn sonra kesilir (Tick), sunucuya gitmez.
void CMagicSkillMng::MykoComboFail(__TABLE_UPC_SKILL* pSkill)
{
	m_fMykoLastMelee = CN3Base::TimeGet(); // onceki skill kullanimi sifirlanir
	m_fMykoFailLeft  = 0.2f;
	m_bMykoSkillAnim = false;

	__TABLE_UPC_SKILL_TYPE_1* pType1 = m_pTbl_Type_1->Find(pSkill->dwID);
	if (pType1 != nullptr && s_pPlayer != nullptr && !s_pPlayer->IsDead())
	{
		CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(s_pPlayer->m_iIDTarget, true);
		if (pTarget != nullptr)
			s_pPlayer->RotateTo(pTarget);
		s_pPlayer->m_fMykoSkillAniHiz = MykoAnimHiz(pSkill) > 0.0f ? MykoAnimHiz(pSkill) : 1.0f;
		for (int i = 0; i < pType1->iNumCombo && i < 3; i++)
			s_pPlayer->AnimationAdd((e_Ani) pType1->iAct[i], i == 0);
	}

	m_pGameProcMain->MsgOutput("Skill failed", 0xffff4040);
}

void CMagicSkillMng::MykoComboCancel()
{
	// myko: animasyon suresi ayarli skilin birakma animasyonu R / W / S ile kesilir
	if (m_bMykoTl && s_pPlayer != nullptr && s_pPlayer->m_dwMagicID == 0xffffffff)
		m_bMykoTl = false;
	if (m_bMykoReleaseLock)
	{
		m_bMykoReleaseLock = false;
		if (m_fMykoReleaseLeft > 0.0f)
		{
			m_fMykoReleaseLeft = -1.0f;
			if (s_pPlayer != nullptr && !s_pPlayer->IsDead() && s_pPlayer->State() == PSA_SPELLMAGIC
				&& s_pPlayer->m_dwMagicID == 0xffffffff)
				s_pPlayer->Action(PSA_BASIC, true);
		}
	}
	if (!m_bMykoSkillAnim && m_fMykoFailLeft <= 0.0f)
		return;

	m_bMykoSkillAnim = false;
	m_fMykoFailLeft  = 0.0f;
	m_bMykoComboOpen = true;
	if (s_pPlayer != nullptr)
		s_pPlayer->m_fMykoSkillAniHiz = 1.0f;
	if (s_pPlayer == nullptr || s_pPlayer->IsDead() || s_pPlayer->m_dwMagicID != 0xffffffff)
		return;

	s_pPlayer->AnimationClear(); // sirada bekleyen kombo hareketleri
	s_pPlayer->Action(PSA_BASIC, true);
}

void CMagicSkillMng::SetSkillCooldown(__TABLE_UPC_SKILL* pSkill)
{
	// myko: skill cikti. Sonraki skill icin gizli bekleme ve (yakin dovus skillinde) kombo animasyonu suresi.
	if (MykoIsGatedSkill(pSkill))
	{
		m_fMykoSonSkill       = CN3Base::TimeGet();
		m_dwMykoSonCikan      = pSkill->dwID; // son cikan skill (okcu ayni skill kurali)
		m_fMykoSonCikanZaman  = CN3Base::TimeGet();
	}
	else if (MykoMeslek(pSkill) == 2 && (pSkill->dwID % 1000 == 3 || pSkill->dwID % 1000 == 9))
		s_fMykoSonR = CN3Base::TimeGet(); // R ile otomatik ok / mizrak atisi da duz vurus sayilir
	// myko: skill editorundeki gorunmez bekleme (skille / meslege ozel). Buyulerde eski 0.3 sn beklemenin yerine gecer.
	// R ile otomatik ok / mizrak atisi beklemeye girmez: animasyon biter bitmez tekrar atar
	const float fBekleme = MykoIsGatedSkill(pSkill) || MykoMeslek(pSkill) != 2 ? MykoBeklemeSec(pSkill) : -1.0f;
	if (fBekleme >= 0.0f)
	{
		m_fMykoBeklemeLeft = fBekleme;
		if (pSkill->dw1stTableType != 1 && pSkill->dw2ndTableType != 1)
			m_fDelay = fBekleme;
	}
	if (MykoIsMeleeSkill(pSkill))
	{
		// myko: skill editorundeki animasyon hizi kombo hareketlerine de uygulanir
		if (s_pPlayer != nullptr)
			s_pPlayer->m_fMykoSkillAniHiz = MykoAnimHiz(pSkill) > 0.0f ? MykoAnimHiz(pSkill) : 1.0f;
		// yakin dovus skilli cikti: kombo hareketleri (AnimationAdd) gercekten bitene kadar yeni skill yok (Tick)
		m_bMykoSkillAnimRogue = MykoMeslek(pSkill) == 2;
		m_bMykoSkillAnim     = true;
		m_fMykoSkillAnimTime = 0.0f;
		m_iMykoPrevAniCount  = s_pPlayer->AnimationCountRemain();
		m_fMykoLastMelee     = CN3Base::TimeGet();
		m_fMykoFailLeft      = 0.0f;
		m_bMykoComboOpen     = false;
	}

	// Convert iReCastTime (stored in tenths of seconds) to seconds
	const float fCooldown = static_cast<float>(pSkill->iReCastTime) / 10.0f / MykoSkillSpeed(pSkill);

	if (pSkill->iSelfAnimID1 > 0)
	{
		m_RecastTimes[pSkill->dwID] = fCooldown;
	}
	else
	{
		m_NonActionRecastTimes[pSkill->dwID] = fCooldown;
	}
}

bool CMagicSkillMng::CheckValidDistance(const __TABLE_UPC_SKILL* pSkill, const __Vector3& vTargetPos, float fTargetRadius) const
{
	float fDist = (vTargetPos - s_pPlayer->Position()).Magnitude(); // 공격 거리를 구하고..

	if (pSkill->iValidDist > 0 && fDist <= (pSkill->iValidDist + fTargetRadius + 1.0f))
		return true;

	//type1
	if (pSkill->dw1stTableType == 1 || pSkill->dw2ndTableType == 1)
	{
		__IconItemSkill* pItemIcon = m_pGameProcMain->m_pUIInventory->m_pMySlot[ITEM_SLOT_HAND_RIGHT];
		if (pItemIcon != nullptr)
		{
			float fValidDist = (pItemIcon->pItemBasic->siAttackRange / 10.0f) + fTargetRadius + 1.0f;
			if (fValidDist >= fDist)
				return true;
		}
	}

	//화살쏠때....
	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
	{
		__IconItemSkill* pItemIcon1 = m_pGameProcMain->m_pUIInventory->m_pMySlot[ITEM_SLOT_HAND_LEFT];
		__IconItemSkill* pItemIcon2 = m_pGameProcMain->m_pUIInventory->m_pMySlot[ITEM_SLOT_HAND_RIGHT];
		float ItemDistance          = 0.0f;

		if (pItemIcon2 != nullptr)
			ItemDistance = pItemIcon2->pItemBasic->siAttackRange / 10.0f;
		if (pItemIcon1 != nullptr)
			ItemDistance = pItemIcon1->pItemBasic->siAttackRange / 10.0f;

		float fValidDist                  = ItemDistance + fTargetRadius + 1.0f;
		__TABLE_UPC_SKILL_TYPE_2* pType2  = m_pTbl_Type_2->Find(pSkill->dwID);
		fValidDist                       *= (float) pType2->iAddDist;
		fValidDist                       /= 100.0f;

		if (fValidDist >= fDist)
			return true;
	}

	std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_SOFAR, pSkill->szName);
	m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);

	return false;
}

void CMagicSkillMng::StartSkillMagicAtPosPacket(__TABLE_UPC_SKILL* pSkill, const __Vector3& vPos)
{
	if (pSkill == nullptr)
		return;
	int SourceID = s_pPlayer->IDNumber();

	if (pSkill->iSelfAnimID1 < 0 || MykoDurmazSkill(pSkill))
	{
		m_dwCastingStateNonAction = 1;
		m_fCastTimeNonAction      = (float) pSkill->iCastTime / 10.0f * MykoCastMul(pSkill);
		m_dwNonActionMagicID      = pSkill->dwID;
		m_iNonActionMagicTarget   = -1;
		//m_fRecastTimeNonAction = (float)(pSkill->iReCastTime) / 10.0f;

		int spart1                = pSkill->iSelfPart1 % 1000;
		int spart2                = pSkill->iSelfPart1 / 1000;
		spart2                    = abs(spart2);

		// myko: Light Feet / Evade / Safety / Scaled Skin / Minor: ilk (hazirlama) efekti yok, sadece skill cikinca gelen 2. efekt
		if (!MykoDurmazSkill(pSkill))
		{
			CGameProcedure::s_pFX->TriggerBundle(SourceID, spart1, pSkill->iSelfFX1, SourceID, spart1, -1);
			if (spart2 != 0)
				CGameProcedure::s_pFX->TriggerBundle(SourceID, spart2, pSkill->iSelfFX1, SourceID, spart2, -2);
		}
		// myko: bekleme suresi skill gercekten cikinca (Tick) baslar
		return;
	}
	m_pGameProcMain->CommandSitDown(false, false); // 혹시라도 앉아있음 일으켜 세운다..

	if (pSkill->iCastTime == 0)
	{
		std::string szMsg = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
		m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);

		uint8_t byBuff[32];
		int iOffset = 0;
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
		CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SourceID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) -1);

		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.x);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.y);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.z);

		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
		MykoInstantAnim(pSkill); // myko: animasyon modu 1 ise animasyon oynar
		return;
	}

	///////////////////////////////////////////////////////////////////////////////
	//
	s_pPlayer->m_dwMagicID    = pSkill->dwID;
	s_pPlayer->m_fCastingTime = 0.0f;
	m_iTarget                 = -1;
	m_vTargetPos              = vPos;

	int spart1                = pSkill->iSelfPart1 % 1000;
	int spart2                = pSkill->iSelfPart1 / 1000;
	spart2                    = abs(spart2);

	CGameProcedure::s_pFX->TriggerBundle(SourceID, spart1, pSkill->iSelfFX1, SourceID, spart1, -1);
	if (spart2 != 0)
		CGameProcedure::s_pFX->TriggerBundle(SourceID, spart2, pSkill->iSelfFX1, SourceID, spart2, -2);

	s_pPlayer->m_iIDTarget = -1;
	//s_pPlayer->ActionMove(PSM_STOP);
	m_pGameProcMain->CommandMove(MD_STOP, true);

	s_pPlayer->m_iMagicAni = pSkill->iSelfAnimID1;
	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
	{
		int LeftItem  = s_pPlayer->ItemClass_LeftHand();
		int RightItem = s_pPlayer->ItemClass_RightHand();
		if (RightItem == ITEM_CLASS_BOW_CROSS || LeftItem == ITEM_CLASS_BOW_CROSS)
		{
			s_pPlayer->m_iMagicAni = ANI_SHOOT_QUARREL_A;
		}
	}
	m_fMykoReleaseLeft           = -1.0f; // myko: yeni hazirlama basliyor
	s_pPlayer->m_fCastFreezeTime = 10.0f;
	s_pPlayer->Action(PSA_SPELLMAGIC, false, nullptr);
	MykoTlBasla(pSkill);

	////////////////////////////////////////////////////////////////////////////////////////

	uint8_t byBuff[32];
	int iOffset = 0;
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_CASTING);
	CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SourceID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) -1);

	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.x);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.y);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) vPos.z);

	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
	// myko: bekleme suresi hazirlama bitip skill cikinca (SuccessCast) baslar, basar basmaz degil

	if (pSkill->iTarget == SKILLMAGIC_TARGET_ENEMY_ONLY)
		m_pGameProcMain->PlayBGM_Battle();
}

void CMagicSkillMng::StartSkillMagicAtTargetPacket(__TABLE_UPC_SKILL* pSkill, int16_t TargetID)
{
	if (pSkill == nullptr)
		return;
	int SourceID = s_pPlayer->IDNumber();
	// myko: Light Feet, Evade, Safety, Scaled Skin, Minor Healing (sadece bu 5 skill) karakteri durdurmaz:
	// hareket ederken (WASD ya da sol tus basili) arka planda hazirlanir ve cikar.
	if (pSkill->iSelfAnimID1 < 0 || MykoDurmazSkill(pSkill))
	{
		m_dwCastingStateNonAction = 1;
		m_fCastTimeNonAction      = (float) (pSkill->iCastTime) / 10.0f * MykoCastMul(pSkill);
		m_dwNonActionMagicID      = pSkill->dwID;
		m_iNonActionMagicTarget   = TargetID;
		//m_fRecastTimeNonAction = (float)(pSkill->iReCastTime) / 10.0f;

		int spart1                = pSkill->iSelfPart1 % 1000;
		int spart2                = pSkill->iSelfPart1 / 1000;
		spart2                    = abs(spart2);

		// myko: Light Feet / Evade / Safety / Scaled Skin / Minor: ilk (hazirlama) efekti yok, sadece skill cikinca gelen 2. efekt
		if (!MykoDurmazSkill(pSkill))
		{
			CGameProcedure::s_pFX->TriggerBundle(SourceID, spart1, pSkill->iSelfFX1, SourceID, spart1, -1);
			if (spart2 != 0)
				CGameProcedure::s_pFX->TriggerBundle(SourceID, spart2, pSkill->iSelfFX1, SourceID, spart2, -2);
		}
		// myko: bekleme suresi skill gercekten cikinca (Tick) baslar
		return;
	}

	m_pGameProcMain->CommandSitDown(false, false); // 혹시라도 앉아있음 일으켜 세운다..

	if ((pSkill->dw1stTableType == 1 || pSkill->dw2ndTableType == 1) && pSkill->iCastTime == 0)
	{
		CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(TargetID, true);
		if (pTarget == nullptr)
			return;

		//바로 skill로 들어가..^^
		//casting packet은 보내지 않고..바로 effect packet을 보낸다..

		//기술 애니메이션 드가...=^^=
		//효과있으면 같이 드가..
		__TABLE_UPC_SKILL_TYPE_1* pType1 = m_pTbl_Type_1->Find(pSkill->dwID);
		if (pType1 == nullptr)
			return;

		s_pPlayer->RotateTo(pTarget);

		m_iTarget = TargetID;

		// myko: skill editorunde "hazirlama suresi 0 olsa da animasyon oynasin" (mod 1): hazirlama animasyonu
		// once kendi hizinda oynar, kombo hareketleri arkasindan gelir. Hasar beklemez (hemen gider).
		// Boylece hazirlama suresini 0 yapmak skillin gorunusunu degistirmez.
		const bool bMykoHazirlik = MykoHazirlikAnimHep(pSkill);
		if (bMykoHazirlik)
			s_pPlayer->AnimationAdd((e_Ani) pSkill->iSelfAnimID1, true);

		for (int i = 0; i < pType1->iNumCombo; i++)
		{
			bool bImmediately = ((0 == i && !bMykoHazirlik) ? true : false); // 처음건 바로 넣는다..
			s_pPlayer->AnimationAdd((e_Ani) pType1->iAct[i], bImmediately);
		}

		std::string szMsg = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
		m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);

		uint8_t byBuff[32];
		int iOffset = 0;
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
		CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SourceID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) TargetID);

		CAPISocket::MP_AddShort(byBuff, iOffset, 1);
		CAPISocket::MP_AddShort(byBuff, iOffset, 1);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
		SetSkillCooldown(pSkill);
		return;
	}

	if (pSkill->iCastTime == 0)
	{
		std::string szMsg = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
		m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);

		uint8_t byBuff[32];
		int iOffset = 0;
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
		CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SourceID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) TargetID);

		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
		SetSkillCooldown(pSkill);
		MykoInstantAnim(pSkill); // myko: animasyon modu 1 ise animasyon oynar
		return;
	}

	/////////////////////////////////////////////////////////////
	//내껀 패킷 보내면서 그냥 처리..
	s_pPlayer->m_dwMagicID     = pSkill->dwID;
	s_pPlayer->m_fCastingTime  = 0.0f;
	m_iTarget                  = TargetID;

	CPlayerBase* pTargetPlayer = m_pGameProcMain->CharacterGetByID(TargetID, false);

	int spart1                 = pSkill->iSelfPart1 % 1000;
	int spart2                 = pSkill->iSelfPart1 / 1000;
	spart2                     = abs(spart2);

	CGameProcedure::s_pFX->TriggerBundle(SourceID, spart1, pSkill->iSelfFX1, SourceID, spart1, -1);
	if (spart2 != 0)
		CGameProcedure::s_pFX->TriggerBundle(SourceID, spart2, pSkill->iSelfFX1, SourceID, spart2, -2);

	s_pPlayer->m_iIDTarget = TargetID;

	//s_pPlayer->ActionMove(PSM_STOP);
	m_pGameProcMain->CommandMove(MD_STOP, true);

	s_pPlayer->m_iMagicAni = pSkill->iSelfAnimID1;
	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
	{
		int LeftItem  = s_pPlayer->ItemClass_LeftHand();
		int RightItem = s_pPlayer->ItemClass_RightHand();
		if (RightItem == ITEM_CLASS_BOW_CROSS || LeftItem == ITEM_CLASS_BOW_CROSS)
		{
			s_pPlayer->m_iMagicAni = ANI_SHOOT_QUARREL_A;
		}
	}
	m_fMykoReleaseLeft           = -1.0f; // myko: yeni hazirlama basliyor
	s_pPlayer->m_fCastFreezeTime = 10.0f;
	s_pPlayer->Action(PSA_SPELLMAGIC, false, pTargetPlayer);
	MykoTlBasla(pSkill);

	uint8_t byBuff[32];
	int iOffset = 0;
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_CASTING);
	CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SourceID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) TargetID);

	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..

	if (pSkill->iTarget == SKILLMAGIC_TARGET_ENEMY_ONLY)
		m_pGameProcMain->PlayBGM_Battle();
	//
	/////////////////////////////////////////////////////////////
}

//
//	내가 캐스팅 중이면 케스팅 처리해야되고, flying효과도 처리..
//
void CMagicSkillMng::Tick()
{
#ifdef _DEBUG
	std::string debugMessage;
	m_fMsgUpdateTimer += CN3Base::s_fSecPerFrm;
#endif

	for (auto it = m_RecastTimes.begin(); it != m_RecastTimes.end();)
	{
#ifdef _DEBUG
		if (m_fMsgUpdateTimer >= 0.2f)
		{
			debugMessage = fmt::format("SkillID: {} - {:.2f} seconds", it->first, it->second);
			m_pGameProcMain->MsgOutput(debugMessage, 0xffffff00);
			m_fMsgUpdateTimer = 0.0f;
		}
#endif
		it->second -= CN3Base::s_fSecPerFrm;

		if (it->second < 0)
			it = m_RecastTimes.erase(it);
		else
			++it;
	}

	for (auto it = m_NonActionRecastTimes.begin(); it != m_NonActionRecastTimes.end();)
	{
#ifdef _DEBUG
		if (m_fMsgUpdateTimer >= 0.2f)
		{
			debugMessage = fmt::format("SkillID: {} - skill {:.2f} seconds", it->first, it->second);
			m_pGameProcMain->MsgOutput(debugMessage, 0xffffff00);
			m_fMsgUpdateTimer = 0.0f;
		}
#endif

		it->second -= CN3Base::s_fSecPerFrm;
		if (it->second < 0)
			it = m_NonActionRecastTimes.erase(it);
		else
			++it;
	}

	// myko: Summon Friend kendine -> 0.5 sn sonra iptal
	if (m_fMykoCagirIptal > 0.0f)
	{
		m_fMykoCagirIptal -= CN3Base::s_fSecPerFrm;
		if (m_fMykoCagirIptal <= 0.0f)
		{
			m_fMykoCagirIptal = 0.0f;
			if (!s_pPlayer->IsDead() && s_pPlayer->m_dwMagicID == 0xffffffff)
			{
				s_pPlayer->AnimationClear();
				s_pPlayer->Action(PSA_BASIC, true);
			}
			m_pGameProcMain->MsgOutput("Skill failed", 0xffff4040);
		}
	}

	// myko: skill arasi gizli bekleme / kombo animasyonu
	if (m_fMykoFailLeft > 0.0f)
	{
		// basarisiz kombo: hareket 0.2 sn sonra kesilir, kombo acik kalir (sure dolmadan yine basarisiz)
		m_fMykoFailLeft -= CN3Base::s_fSecPerFrm;
		if (m_fMykoFailLeft <= 0.0f)
		{
			m_fMykoFailLeft = 0.0f;
			m_bMykoComboOpen = true;
			s_pPlayer->m_fMykoSkillAniHiz = 1.0f;
			if (!s_pPlayer->IsDead() && s_pPlayer->m_dwMagicID == 0xffffffff)
			{
				s_pPlayer->AnimationClear();
				s_pPlayer->Action(PSA_BASIC, true);
			}
		}
	}
	if (m_bMykoSkillAnim)
	{
		// Skill animasyonu gercekten bitti mi: sirada hareket kalmadi ve son hareket bitti (karakter normale dondu),
		// ya da birakma animasyonu bitip karakter PSA_SPELLMAGIC'ten cikti. 4 sn emniyet siniri.
		m_fMykoSkillAnimTime += CN3Base::s_fSecPerFrm;
		// son hareket bitti = sirada baska hareket yokken animasyon degisti (bir onceki karede de sira bostu)
		const bool bQueueDone = m_iMykoPrevAniCount <= 1 && s_pPlayer->IsAnimationChange();
		m_iMykoPrevAniCount   = s_pPlayer->AnimationCountRemain();
		if (s_pPlayer->IsDead() || m_fMykoSkillAnimTime >= static_cast<float>(MykoDengeAl(MykoDenge::C_SKILL_ANIM_MAX_MS) / 1000.0) || (m_fMykoSkillAnimTime >= 0.15f && bQueueDone))
		{
			m_bMykoSkillAnim = false; // animasyon kendiliginden bitti: kombo kurali yok, sonraki skill serbest
			m_bMykoComboOpen = false;
			s_pPlayer->m_fMykoSkillAniHiz = 1.0f;
		}
	}
	else if (m_fMykoFailLeft <= 0.0f)
		s_pPlayer->m_fMykoSkillAniHiz = 1.0f;

	if (m_fMykoBeklemeLeft > 0.0f)
	{
		m_fMykoBeklemeLeft -= CN3Base::s_fSecPerFrm;
		if (m_fMykoBeklemeLeft < 0.0f)
			m_fMykoBeklemeLeft = 0.0f;
	}

	// Legacy Existing code for delay and casting
	m_fDelay -= CN3Base::s_fSecPerFrm;
	if (m_fDelay < 0.0f)
		m_fDelay = 0.0f;

	MykoTlTick();

	// myko: birakma animasyonu bitti (ya da son karede donup kaldi): karakteri normal duruma al ki
	// hareket etmeden de normal saldiri / yeni skill yapilabilsin.
	if (m_fMykoReleaseLeft >= 0.0f)
	{
		m_fMykoReleaseLeft -= CN3Base::s_fSecPerFrm;
		if (m_fMykoReleaseLeft < 0.0f)
		{
			m_fMykoReleaseLeft = -1.0f;
			m_bMykoReleaseLock = false;
			if (s_pPlayer->AnimationCountRemain() > 1)
			{
				// sirada kombo animasyonu var (savasci / rogue type1 skilleri): onlar bitsin
				const float fLen   = s_pPlayer->CurrentAniLength();
				m_fMykoReleaseLeft = std::clamp(fLen > 0.0f ? fLen : 0.5f, 0.05f, MykoReleaseMax());
			}
			else if (s_pPlayer->State() == PSA_SPELLMAGIC && s_pPlayer->m_dwMagicID == 0xffffffff && !s_pPlayer->IsDead())
			{
				s_pPlayer->Action(PSA_BASIC, true);
			}
		}
	}

	ProcessCasting();

	if (m_fZonePointerRadius > 0.0f)
	{
		// Initially grow radius per tick as per official.
		if (m_fZonePointerRadiusEffective <= m_fZonePointerRadius)
			m_fZonePointerRadiusEffective += 1.0f;

		// Get REAL-TIME mouse position
		m_fZonePointerRotRad += CN3Base::s_fSecPerFrm * DegreesToRadians(50.0f);

		UpdateZonePointerPositions();
	}

	if (m_dwRegionMagicState == 2)
	{
		m_dwRegionMagicState = 0;
		CGameProcedure::s_pFX->Stop(s_pPlayer->IDNumber(), s_pPlayer->IDNumber(), m_iMyRegionTargetFXID, m_iMyRegionTargetFXID, true);
		CancelZonePointer();
		//		if( !CheckValidDistance(&m_dwRegionSkill, m_pGameProcMain->m_vMouseLBClickedPos, 0) ) return;
		//		StartSkillMagicAtPosPacket(&m_dwRegionSkill, m_pGameProcMain->m_vMouseLBClickedPos);
		if (!CheckValidDistance(&m_dwRegionSkill, m_pGameProcMain->m_vMouseSkillPos, 0))
			return;
		StartSkillMagicAtPosPacket(&m_dwRegionSkill, m_pGameProcMain->m_vMouseSkillPos);
	}

	if (m_dwCastingStateNonAction == 1)
	{
		m_fCastTimeNonAction -= CN3Base::s_fSecPerFrm;
		if (m_fCastTimeNonAction < 0.0f)
		{
			__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(m_dwNonActionMagicID);
			if (!pSkill)
			{
				m_dwCastingStateNonAction = 0;
				m_fCastTimeNonAction      = 0.0f;
				m_dwNonActionMagicID      = 0;
				m_iNonActionMagicTarget   = -1;
				return;
			}

			uint8_t byBuff[32];
			int iOffset = 0;
			CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
			CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
			CAPISocket::MP_AddDword(byBuff, iOffset, (int) m_dwNonActionMagicID);
			CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());
			CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_iNonActionMagicTarget);

			CAPISocket::MP_AddShort(byBuff, iOffset, 0); //targetpos...
			CAPISocket::MP_AddShort(byBuff, iOffset, 0);
			CAPISocket::MP_AddShort(byBuff, iOffset, 0);

			CAPISocket::MP_AddShort(byBuff, iOffset, 0);
			CAPISocket::MP_AddShort(byBuff, iOffset, 0);
			CAPISocket::MP_AddShort(byBuff, iOffset, 0);

			CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
			SetSkillCooldown(pSkill); // myko: skill cikinca bekleme baslar

			m_dwCastingStateNonAction = 0;
			m_fCastTimeNonAction      = 0.0f;
			m_dwNonActionMagicID      = 0;
			m_iNonActionMagicTarget   = -1;

			//m_fRecastTimeNonAction = (float)(pSkill->iReCastTime) / 10.0f;

			std::string szMsg         = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
			m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
		}
	}
	//	if(s_pPlayer->State()==PSA_SPELLMAGIC)
}

void CMagicSkillMng::UpdateZonePointerPositions()
{
	// Update all FX positions
	for (int j = 0; j < 8; j++)
	{
		const float fRadians  = m_fZonePointerRotRad + (DegreesToRadians(45.0f) * j);

		__Vector3 vNewPos     = m_pGameProcMain->m_vMouseSkillPos;
		vNewPos.y             = CGameBase::ACT_WORLD->GetHeightWithTerrain(vNewPos.x, vNewPos.z);

		vNewPos.x            += cosf(fRadians) * m_fZonePointerRadiusEffective;
		vNewPos.z            += sinf(fRadians) * m_fZonePointerRadiusEffective;

		// Update FX position using the index
		CGameProcedure::s_pFX->SetBundlePos(FXID_ZONE_POINTER,
			FXID_ZONE_POINTER + j, // Index
			vNewPos);
	}
}

// When cancelling the skill or changing modes
void CMagicSkillMng::CancelZonePointer()
{
	for (int j = 0; j < 8; j++)
	{
		CGameProcedure::s_pFX->Stop(s_pPlayer->IDNumber(), 0, FXID_ZONE_POINTER, FXID_ZONE_POINTER + j, true);
	}

	m_fZonePointerRadius          = -1.0f;
	m_fZonePointerRadiusEffective = 0.0f;
	m_fZonePointerRotRad          = 0.0f;
}

void CMagicSkillMng::SuccessCast(__TABLE_UPC_SKILL* pSkill, CPlayerBase* pTarget)
{
	s_pPlayer->m_dwMagicID    = 0xffffffff;
	s_pPlayer->m_fCastingTime = 0.0f;

	// myko: hazirlama animasyonu buyu suresine yayilmak icin yavaslatilmisti (ProcessCasting).
	// Bu hiz birakma animasyonunda da kalinca karakter uzun sure PSA_SPELLMAGIC'te kaliyor,
	// IsCasting() true donuyor ve karakter hareket etmeden sonraki saldiri / skill cikmiyordu.
	s_pPlayer->m_fSpellAniSpeed = std::max(1.0f, MykoSkillSpeed(pSkill));
	if (MykoAnimHiz(pSkill) > 0.0f) // myko: skill editorundeki animasyon hizi (birakma animasyonu)
		s_pPlayer->m_fSpellAniSpeed = std::clamp(MykoSkillSpeed(pSkill) * MykoAnimHiz(pSkill), 0.1f, 9.0f);

	uint8_t byBuff[32];
	int iOffset = 0;
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);

	int idx = 0;
	if (pSkill->iFlyingFX == 0)
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
	else
	{
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_FLYING);
		if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2) //화살쏘기..
		{
			int iNumArrow                    = 1;
			__TABLE_UPC_SKILL_TYPE_2* pType2 = m_pTbl_Type_2->Find(pSkill->dwID);
			if (pType2 != nullptr)
				iNumArrow = pType2->iNumArrow;

			idx = AddIdx(pSkill->dwID, iNumArrow);
		}
		else
			idx = AddIdx(pSkill->dwID);
	}

	if (pSkill->dw1stTableType == 1 || pSkill->dw2ndTableType == 1)
	{
		//바로 skill로 들어가..^^
		//casting packet은 보내지 않고..바로 effect packet을 보낸다..

		//기술 애니메이션 드가...=^^=
		//효과있으면 같이 드가..
		__TABLE_UPC_SKILL_TYPE_1* pType1 = m_pTbl_Type_1->Find(pSkill->dwID);
		if (pType1 == nullptr)
			return;

		s_pPlayer->RotateTo(pTarget);

		for (int i = 0; i < pType1->iNumCombo; i++)
		{
			bool bImmediately = ((0 == i) ? true : false); // 처음건 바로 넣는다..
			s_pPlayer->AnimationAdd((const e_Ani) pType1->iAct[i], bImmediately);
		}

		std::string szMsg = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
		m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);

		// myko: paket basligi (WIZ_MAGIC_PROCESS + EFFECTING) eksikti. Hazirlama suresi verilmis yakin dovus
		// skillerinde (or. mage fire blade'e editorde sure yazilinca) sunucuya bozuk paket gidiyor, oyuncu DC oluyordu.
		uint8_t byBuff[32];
		int iOffset = 0;
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
		CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_iTarget);

		CAPISocket::MP_AddShort(byBuff, iOffset, 1);
		CAPISocket::MP_AddShort(byBuff, iOffset, 1);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
		SetSkillCooldown(pSkill);
	}
	else
	{
		std::string szMsg = fmt::format_text_resource(IDS_SKILL_USE, pSkill->szName);
		m_pGameProcMain->MsgOutput(szMsg, 0xffffff00);
		//m_fRecastTime = (float) pSkill->iReCastTime / 10.0f;
		m_fDelay = static_cast<float>(MykoDengeAl(MykoDenge::C_BUYU_SONRASI_MS) / 1000.0) / MykoSkillSpeed(pSkill);

		CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_iTarget);

		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.x);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.y);
		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.z);

		CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) idx); //flying이라면 idx...
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);
		CAPISocket::MP_AddShort(byBuff, iOffset, 0);

		CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
		SetSkillCooldown(pSkill);

		if (pSkill->iFlyingFX != 0)
		{
			////////////////////////////////////////////////////
			//flying처리하기..
			int SourceID           = s_pPlayer->IDNumber();

			if (!m_bMykoTl)
				s_pPlayer->m_iMagicAni = pSkill->iSelfAnimID2;
			if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
			{
				m_fDelay      = MykoBeklemeSec(pSkill) >= 0.0f ? MykoBeklemeSec(pSkill) : 0.1f;
				if (!MykoIsGatedSkill(pSkill) && MykoMeslek(pSkill) == 2)
					m_fDelay = 0.0f; // myko: R otomatik ok beklemeye girmez
				int LeftItem  = s_pPlayer->ItemClass_LeftHand();
				int RightItem = s_pPlayer->ItemClass_RightHand();
				if (!m_bMykoTl && (RightItem == ITEM_CLASS_BOW_CROSS || LeftItem == ITEM_CLASS_BOW_CROSS))
				{
					s_pPlayer->m_iMagicAni = ANI_SHOOT_QUARREL_B;
				}
			}
			if (!m_bMykoTl)
			{
				s_pPlayer->m_fCastFreezeTime = 0.0f;
				s_pPlayer->Action(PSA_SPELLMAGIC, false);
			}
			//s_pPlayer->Action(PSA_BASIC, false);

			CGameProcedure::s_pFX->Stop(SourceID, SourceID, pSkill->iSelfFX1, -1, true);
			CGameProcedure::s_pFX->Stop(SourceID, SourceID, pSkill->iSelfFX1, -2, true);

			if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2) //화살쏘기..
			{
				int16_t Data[6] = { (int16_t) m_vTargetPos.x, (int16_t) m_vTargetPos.y, (int16_t) m_vTargetPos.z, (int16_t) idx, 0, 0 };
				MykoAnimSureBirak(pSkill); // myko: ok cikti, birakma hareketi kalan animasyon suresinde biter
				FlyingType2(pSkill, SourceID, m_iTarget, Data);
				return;
			}

			CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(m_iTarget, false);
			int spart1           = pSkill->iSelfPart1 % 1000;
			MykoFxVelocity mykoFxVel(pSkill);
			if (pTarget == nullptr)
			{
				CGameProcedure::s_pFX->TriggerBundle(
					SourceID, spart1, pSkill->iFlyingFX, m_vTargetPos, idx, FX_BUNDLE_MOVE_DIR_FIXEDTARGET);
			}
			else
			{
				CGameProcedure::s_pFX->TriggerBundle(
					SourceID, spart1, pSkill->iFlyingFX, m_iTarget, 0, idx, FX_BUNDLE_MOVE_DIR_FLEXABLETARGET);
			}
			//
			////////////////////////////////////////////////////
		}
		else
		{
			if (pSkill->iSelfAnimID2 >= 0 && !m_bMykoTl)
			{
				s_pPlayer->m_iMagicAni       = pSkill->iSelfAnimID2;
				s_pPlayer->m_fCastFreezeTime = 0.0f;
				s_pPlayer->Action(PSA_SPELLMAGIC, false);
				//s_pPlayer->Action(PSA_BASIC, false);
			}
		}

		if (pSkill->iSelfFX2 > 0)
			CGameProcedure::s_pFX->TriggerBundle(
				s_pPlayer->IDNumber(), pSkill->iSelfPart2, pSkill->iSelfFX2, s_pPlayer->IDNumber(), pSkill->iSelfPart2, -3);
	}

	if (m_bMykoTl)
	{
		MykoAnimSureBirak(pSkill);
		return; // zaman cizelgesi animasyonu kendisi bitirir
	}

	// myko: birakma animasyonunun normal suresi kadar bekle, sonra karakter normal duruma doner (Tick).
	// Birakma animasyonu yoksa hazirlama animasyonu son karede donmus olur: hemen birak.
	if (s_pPlayer->State() == PSA_SPELLMAGIC)
	{
		float fLeft = 0.05f;
		if (pSkill->iSelfAnimID2 >= 0 || pSkill->iFlyingFX != 0)
		{
			const float fLen   = s_pPlayer->CurrentAniLength();
			const float fSpeed = std::max(0.1f, s_pPlayer->m_fSpellAniSpeed);
			fLeft              = (fLen > 0.0f) ? fLen / fSpeed : 0.5f;
		}
		m_fMykoReleaseLeft = std::clamp(fLeft, 0.05f, MykoReleaseMax()); // myko: uzun birakma animasyonlari da tam oynasin (denge editoru)
		m_bMykoReleaseGated = MykoIsGatedSkill(pSkill);
	}
}

// myko: animasyon suresi ayarli skill: hazirlama + birakma hareketi tek cizelgede, sabit hizda,
// toplam "Animasyon suresi" kadar oynar. Hazirlama suresi sadece skillin (okun) ne zaman cikacagini belirler.
void CMagicSkillMng::MykoTlBasla(__TABLE_UPC_SKILL* pSkill)
{
	m_bMykoTl            = false;
	const float fAnimSure = MykoAnimSure(pSkill);
	if (fAnimSure <= 0.0f || s_pPlayer == nullptr)
		return;
	const float fHaz = s_pPlayer->AniLengthOf(s_pPlayer->m_iMagicAni);
	m_iMykoTlBirakma = MykoBirakmaAni(pSkill);
	// hazirlama ve birakma ayni animasyonsa (okcu skillerinde oyle) tek animasyon tum sureye yayilir:
	// oyun ayni animasyona gecisi yok saydigi icin eskiden animasyon yarisinda bitip donup kaliyordu
	// 0 = birakma animasyonu yok (oyun verisinde bos deger; 0 numara duz durus animasyonu, eskiden sureye
	// eklenip hareketi 2-3 kat hizlandiriyordu)
	if (m_iMykoTlBirakma == s_pPlayer->m_iMagicAni || m_iMykoTlBirakma <= 0)
		m_iMykoTlBirakma = -1;
	const float fBir = m_iMykoTlBirakma >= 0 ? s_pPlayer->AniLengthOf(m_iMykoTlBirakma) : 0.0f;
	if (fHaz + fBir <= 0.0f)
		return;
	m_fMykoTlHiz   = std::clamp((fHaz + fBir) / fAnimSure, 0.1f, 9.0f);
	m_fMykoTlGecis = fBir > 0.0f ? fHaz / m_fMykoTlHiz : 1000.0f;
	m_fMykoTlSon   = fAnimSure;
	m_fMykoTlGecen = 0.0f;
	m_bMykoTlGecti = false;
	m_bMykoTl      = true;
	s_pPlayer->m_fSpellAniSpeed = m_fMykoTlHiz;
	m_pGameProcMain->MsgOutput(fmt::format("[anim] hazirlama {:.2f} sn, animasyon {:.2f} sn (germe #{} {:.2f} + atis #{} {:.2f} sn, hiz {:.2f})",
								   pSkill->iCastTime / 10.0f, fAnimSure, s_pPlayer->m_iMagicAni, fHaz, m_iMykoTlBirakma, fBir, m_fMykoTlHiz),
		0xffa0a0a0);
}

void CMagicSkillMng::MykoTlTick()
{
	if (!m_bMykoTl || s_pPlayer == nullptr)
		return;
	if (s_pPlayer->IsDead() || s_pPlayer->State() != PSA_SPELLMAGIC)
	{
		m_bMykoTl = false;
		return;
	}
	m_fMykoTlGecen += CN3Base::s_fSecPerFrm;
	s_pPlayer->m_fSpellAniSpeed = m_fMykoTlHiz;
	if (!m_bMykoTlGecti && m_fMykoTlGecen >= m_fMykoTlGecis)
	{
		// germe bitti: atis hareketi ayni hizla baslar (ok henuz cikmamis olabilir, fark etmez)
		m_bMykoTlGecti               = true;
		s_pPlayer->m_iMagicAni       = m_iMykoTlBirakma;
		s_pPlayer->m_fCastFreezeTime = 0.0f;
		s_pPlayer->Action(PSA_SPELLMAGIC, false);
		s_pPlayer->m_fSpellAniSpeed = m_fMykoTlHiz;
	}
	if (m_fMykoTlGecen >= m_fMykoTlSon && s_pPlayer->m_dwMagicID == 0xffffffff)
	{
		m_bMykoTl          = false;
		m_bMykoReleaseLock = false;
		m_fMykoReleaseLeft = -1.0f;
		s_pPlayer->Action(PSA_BASIC, true);
	}
}

// myko: skillin birakma (atis) animasyonu (SuccessCast ile ayni secim)
int CMagicSkillMng::MykoBirakmaAni(const __TABLE_UPC_SKILL* pSkill)
{
	if (pSkill == nullptr || s_pPlayer == nullptr)
		return -1;
	if ((pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
		&& (s_pPlayer->ItemClass_RightHand() == ITEM_CLASS_BOW_CROSS || s_pPlayer->ItemClass_LeftHand() == ITEM_CLASS_BOW_CROSS))
		return ANI_SHOOT_QUARREL_B;
	return pSkill->iSelfAnimID2;
}

// myko: toplam animasyon suresi ayarli skill: birakma hareketi kalan surede (sure - hazirlama) biter,
// bitene kadar yeni skill cikmaz (R / W / S keser)
void CMagicSkillMng::MykoAnimSureBirak(__TABLE_UPC_SKILL* pSkill)
{
	m_bMykoReleaseLock      = false;
	const float fAnimSure   = MykoAnimSure(pSkill);
	if (fAnimSure <= 0.0f || s_pPlayer == nullptr || s_pPlayer->State() != PSA_SPELLMAGIC)
		return;

	if (!m_bMykoTl)
		return;
	// skill (ok) cikti; animasyon kendi cizelgesinde devam eder, bitene kadar yeni skill yok
	const float fKalan = std::max(0.02f, m_fMykoTlSon - m_fMykoTlGecen);
	m_fMykoReleaseLeft = fKalan;
	m_bMykoReleaseGated          = MykoIsGatedSkill(pSkill);
	m_bMykoReleaseLock           = true;
}

void CMagicSkillMng::FailCast(__TABLE_UPC_SKILL* pSkill)
{
	m_bMykoTl = false;
	s_pPlayer->m_dwMagicID    = 0xffffffff;
	s_pPlayer->m_fCastingTime = 0.0f;

	// myko: hazirlama animasyonu buyu suresine yayilmak icin yavaslatilmisti (ProcessCasting).
	// Bu hiz birakma animasyonunda da kalinca karakter uzun sure PSA_SPELLMAGIC'te kaliyor,
	// IsCasting() true donuyor ve karakter hareket etmeden sonraki saldiri / skill cikmiyordu.
	s_pPlayer->m_fSpellAniSpeed = std::max(1.0f, MykoSkillSpeed(pSkill));

	uint8_t byBuff[32];
	int iOffset = 0;
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_FAIL);
	CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());

	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) SKILLMAGIC_FAIL_CASTING);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
}

void CMagicSkillMng::ProcessCasting()
{
	//캐스팅 처리..
	if (s_pPlayer->m_dwMagicID != 0xffffffff)
	{
		__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(s_pPlayer->m_dwMagicID);

		CPlayerBase* pTarget      = m_pGameProcMain->CharacterGetByID(m_iTarget, true);
		if (pTarget != nullptr)
			s_pPlayer->RotateTo(pTarget); // 일단 타겟을 향해 방향을 돌린다..

		if (pSkill != nullptr)
		{
			//캐스팅 성공적으로 완료...
			const float fAnimSure      = MykoAnimSure(pSkill);
			// myko: animasyon suresi ayarli skillde hazirlama suresi aynen kullanilir (OK_HIZI / Ignition carpmaz)
			const float fSpeed         = fAnimSure > 0.0f ? 1.0f : MykoSkillSpeed(pSkill);
			// myko: animasyon suresi ayarli skillde hazirlama suresi editordeki deger (eski carpanlar yok)
			float fCastingTime          = fAnimSure > 0.0f ? ((float) pSkill->iCastTime) / 10.0f
															: ((float) pSkill->iCastTime) / 10.0f * s_pPlayer->m_fAttackDelta / fSpeed * MykoCastMul(pSkill);
			s_pPlayer->m_fSpellAniSpeed = fSpeed;
			const float fAnimHiz        = MykoAnimHiz(pSkill);
			m_fMykoSonHazirlama         = fCastingTime;
			// myko: skill editorunde animasyon hizi ayarliysa hazirlama animasyonu o hizda oynar (hazirlama suresinden
			// bagimsiz): animasyon erken biterse skill cikana kadar son karede bekler, gec biterse skill yine zamaninda cikar.
			if (fAnimSure > 0.0f)
			{
				// toplam animasyon suresi ayarli: animasyon hizi SADECE animasyon suresinden gelir, hazirlama suresinden
				// bagimsiz. Hiz = (hazirlama hareketi + birakma hareketi) / animasyon suresi. Hazirlama suresi sadece
				// skillin (okun) ne zaman cikacagini belirler; hazirlama hareketi erken biterse son karede bekler.
				s_pPlayer->m_fSpellAniSpeed = m_bMykoTl ? m_fMykoTlHiz : 1.0f;
			}
			else if (fAnimHiz > 0.0f)
				s_pPlayer->m_fSpellAniSpeed = std::clamp(fSpeed * fAnimHiz, 0.1f, 9.0f);
			// myko: hazirlama animasyonu, buyunun cikacagi ana kadar surer (animasyon bitip donup beklemesin).
			// Ok skilleri haric (onlar OK_HIZI ile ayarli).
			else if (fCastingTime > 0.05f && pSkill->dw1stTableType != 2 && pSkill->dw2ndTableType != 2)
			{
				const float fAniLen = s_pPlayer->CurrentAniLength();
				if (fAniLen > 0.0f)
					s_pPlayer->m_fSpellAniSpeed = std::clamp(fAniLen / fCastingTime, 0.2f, 4.0f);
			}

			bool bSuccess = false;
			if (s_pPlayer->m_fCastingTime >= fCastingTime && s_pPlayer->State() == PSA_SPELLMAGIC && s_pPlayer->StateMove() == PSM_STOP)
			{
				SuccessCast(pSkill, pTarget);
				bSuccess = true;
			}

			//캐스팅 실패...
			if (bSuccess == false && (s_pPlayer->State() != PSA_SPELLMAGIC || s_pPlayer->StateMove() != PSM_STOP))
				FailCast(pSkill);
		}
		else
			s_pPlayer->m_dwMagicID = 0xffffffff;
	}
}

void CMagicSkillMng::MobCasting(__TABLE_UPC_SKILL* pSkill, int iSourceID)
{
	if (pSkill == nullptr)
		return;

	//캐스팅 성공적으로 완료...
	uint8_t byBuff[32];
	int iOffset = 0;
	CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) WIZ_MAGIC_PROCESS);

	int idx = 0;
	if (pSkill->iFlyingFX == 0)
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_EFFECTING);
	else
	{
		CAPISocket::MP_AddByte(byBuff, iOffset, (uint8_t) N3_SP_MAGIC_FLYING);
		if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2) //화살쏘기..
		{
			int iNumArrow                    = 1;
			__TABLE_UPC_SKILL_TYPE_2* pType2 = m_pTbl_Type_2->Find(pSkill->dwID);
			if (pType2 != nullptr)
				iNumArrow = pType2->iNumArrow;

			idx = AddIdx(pSkill->dwID, iNumArrow);
		}
		else
			idx = AddIdx(pSkill->dwID);
	}

	CAPISocket::MP_AddDword(byBuff, iOffset, (int) pSkill->dwID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) iSourceID);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) s_pPlayer->IDNumber());

	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.x);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.y);
	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) m_vTargetPos.z);

	CAPISocket::MP_AddShort(byBuff, iOffset, (int16_t) idx); //flying이라면 idx...
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);
	CAPISocket::MP_AddShort(byBuff, iOffset, 0);

	CGameProcedure::s_pSocket->Send(byBuff, iOffset); // 보낸다..
}

void CMagicSkillMng::MsgRecv_Casting(Packet& pkt)
{
	////common.....//////////////////////////////////////////////////////////////
	//
	uint32_t dwMagicID = pkt.read<uint32_t>();
	int iSourceID      = pkt.read<int16_t>();
	int iTargetID      = pkt.read<int16_t>();

	int16_t Data[6];
	for (int i = 0; i < 6; i++)
	{
		Data[i] = pkt.read<int16_t>();
	}

	//if(iSourceID<0) return;
	if (iSourceID < 0 || iSourceID == s_pPlayer->IDNumber())
		return;
	//
	////common.....//////////////////////////////////////////////////////////////

	__Vector3 vTargetPos {};
	if (iTargetID == -1)
		vTargetPos.Set((float) Data[0], (float) Data[1], (float) Data[2]);

	CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, true);
	if (pPlayer == nullptr)
		return;

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	if (pSkill == nullptr)
		return;

	//내가 쓸때...
	if (iSourceID == s_pPlayer->IDNumber())
	{
		m_pGameProcMain->CommandSitDown(false, false); // 혹시라도 앉아있음 일으켜 세운다..

		s_pPlayer->m_dwMagicID    = dwMagicID;
		s_pPlayer->m_fCastingTime = 0.0f;
		m_iTarget                 = iTargetID;
		m_vTargetPos              = vTargetPos;
	}

	//몬스터가 나를 향해 쏠때...
	if (s_pOPMgr->NPCGetByID(iSourceID, true))
	{
		pPlayer->RotateTo((CPlayerBase*) s_pPlayer); // 이넘을 바라본다.
		pPlayer->m_iIDTarget = iTargetID;
		pPlayer->ActionMove(PSM_STOP);
		pPlayer->m_iMagicAni = pSkill->iSelfAnimID1;
		pPlayer->Action(PSA_ATTACK, false, (CPlayerBase*) s_pPlayer);

		if (iTargetID == s_pPlayer->IDNumber())
			MobCasting(pSkill, iSourceID);
		return;
	}

	CPlayerBase* pTargetPlayer = m_pGameProcMain->CharacterGetByID(iTargetID, false);

	int spart1                 = pSkill->iSelfPart1 % 1000;
	int spart2                 = pSkill->iSelfPart1 / 1000;
	spart2                     = abs(spart2);

	CGameProcedure::s_pFX->TriggerBundle(iSourceID, spart1, pSkill->iSelfFX1, iSourceID, spart1, -1);
	if (spart2 != 0)
		CGameProcedure::s_pFX->TriggerBundle(iSourceID, spart2, pSkill->iSelfFX1, iSourceID, spart2, -2);

	pPlayer->m_iIDTarget = iTargetID;

	pPlayer->ActionMove(PSM_STOP);
	pPlayer->m_iMagicAni = pSkill->iSelfAnimID1;
	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
	{
		int LeftItem  = pPlayer->ItemClass_LeftHand();
		int RightItem = pPlayer->ItemClass_RightHand();
		if (RightItem == ITEM_CLASS_BOW_CROSS || LeftItem == ITEM_CLASS_BOW_CROSS)
		{
			pPlayer->m_iMagicAni = ANI_SHOOT_QUARREL_A;
		}
	}
	pPlayer->m_fCastFreezeTime = 10.0f;
	pPlayer->Action(PSA_SPELLMAGIC, false, pTargetPlayer);

	if (pSkill->iTarget == SKILLMAGIC_TARGET_ENEMY_ONLY)
		m_pGameProcMain->PlayBGM_Battle();
}

void CMagicSkillMng::MsgRecv_Flying(Packet& pkt)
{
	////common.....//////////////////////////////////////////////////////////////
	//
	uint32_t dwMagicID = pkt.read<uint32_t>();
	int iSourceID      = pkt.read<int16_t>();
	int iTargetID      = pkt.read<int16_t>();

	int16_t Data[6];
	for (int i = 0; i < 6; i++)
	{
		Data[i] = pkt.read<int16_t>();
	}

	//if(iSourceID<0) return;
	if (iSourceID < 0 || iSourceID == s_pPlayer->IDNumber())
		return;

	CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, true);
	if (pPlayer == nullptr)
		return;

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	if (pSkill == nullptr)
		return;
	//
	////common.....//////////////////////////////////////////////////////////////

	if (pPlayer != nullptr && pPlayer->State() == PSA_SPELLMAGIC)
	{
		pPlayer->m_iMagicAni = pSkill->iSelfAnimID2;
		if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
		{
			int LeftItem  = pPlayer->ItemClass_LeftHand();
			int RightItem = pPlayer->ItemClass_RightHand();
			if (RightItem == ITEM_CLASS_BOW_CROSS || LeftItem == ITEM_CLASS_BOW_CROSS)
			{
				pPlayer->m_iMagicAni = ANI_SHOOT_QUARREL_B;
			}
		}
		pPlayer->m_fCastFreezeTime = 0.0f;
		pPlayer->Action(PSA_SPELLMAGIC, false);
	}

	CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
	CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);

	if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2) //화살쏘기..
	{
		FlyingType2(pSkill, iSourceID, iTargetID, Data);
		return;
	}

	CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(iTargetID, false);

	int spart1           = pSkill->iSelfPart1 % 1000;

	MykoFxVelocity mykoFxVel(pSkill);
	if (pTarget == nullptr)
	{
		if (pPlayer != nullptr)
		{
			__Vector3 vTargetPos = pPlayer->Position() + pPlayer->Direction();
			CGameProcedure::s_pFX->TriggerBundle(iSourceID, spart1, pSkill->iFlyingFX, vTargetPos, Data[3], FX_BUNDLE_MOVE_DIR_FIXEDTARGET);
		}
	}
	else
	{
		CGameProcedure::s_pFX->TriggerBundle(
			iSourceID, spart1, pSkill->iFlyingFX, iTargetID, 0 /*pSkill->iTargetPart*/, Data[3], FX_BUNDLE_MOVE_DIR_FLEXABLETARGET);
	}
}

void CMagicSkillMng::MsgRecv_Effecting(Packet& pkt)
{
	////common.....//////////////////////////////////////////////////////////////
	//
	uint32_t dwMagicID = pkt.read<uint32_t>();
	int iSourceID      = pkt.read<int16_t>();
	int iTargetID      = pkt.read<int16_t>();

	int16_t Data[6];
	for (int i = 0; i < 6; i++)
	{
		Data[i] = pkt.read<int16_t>();
	}

	CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, false);
	if (pPlayer == nullptr)
		return;

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	if (pSkill == nullptr)
		return;
	//
	////common.....//////////////////////////////////////////////////////////////

	if (pPlayer != nullptr && iSourceID != s_pPlayer->IDNumber() && pPlayer->State() == PSA_SPELLMAGIC)
	{
		pPlayer->m_iMagicAni       = pSkill->iSelfAnimID2; //화살놓는 동작...
		pPlayer->m_fCastFreezeTime = 0.0f;
		pPlayer->Action(PSA_SPELLMAGIC, false);
	}

	CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
	CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);

	if (pSkill->dw1stTableType == 1 || pSkill->dw2ndTableType == 1) //	타입1인경우 걍 스킬이야..콤보도 껴있어..좀 특별하게 관리해야돼..
	{
		if (!EffectingType1(dwMagicID, iSourceID, iTargetID))
			return;
	}

	if (pSkill->dw1stTableType == 4 || pSkill->dw2ndTableType == 4)
	{
		if (iTargetID == s_pPlayer->IDNumber())
			EffectingType4(dwMagicID);
	}

	if (pSkill->dw1stTableType == 3 || pSkill->dw2ndTableType == 3)
	{
		if (iTargetID == s_pPlayer->IDNumber())
			EffectingType3(dwMagicID);
	}

	if (pSkill->iFlyingFX != 0 && (pSkill->iTarget < SKILLMAGIC_TARGET_AREA_ENEMY || pSkill->iTarget > SKILLMAGIC_TARGET_AREA))
		return; //플라잉이 있는 마법의 경우는 효과를 fail에서 처리한다..

	// myko: alan skilleri (Inferno, Supernova, Meteor Fall, Blizzard...) sunucudan alandaki her mob icin
	// ayri bir EFFECTING paketi olarak gelir. Eskiden her mobun ustunde ayri alan efekti oynuyordu.
	// Artik ayni atis icin efekt yalnizca bir kez, alanin ortasinda oynar.
	if (pSkill->iTarget >= SKILLMAGIC_TARGET_AREA_ENEMY && pSkill->iTarget <= SKILLMAGIC_TARGET_AREA)
	{
		const uint64_t key = (static_cast<uint64_t>(static_cast<uint16_t>(iSourceID)) << 32) | dwMagicID;
		const float fNow   = CN3Base::TimeGet();
		auto it            = m_MykoAreaFxTime.find(key);
		if (it != m_MykoAreaFxTime.end() && fNow - it->second < 1.0f)
			return;

		for (auto jt = m_MykoAreaFxTime.begin(); jt != m_MykoAreaFxTime.end();)
		{
			if (fNow - jt->second > 5.0f)
				jt = m_MykoAreaFxTime.erase(jt);
			else
				++jt;
		}
		m_MykoAreaFxTime[key] = fNow;

		// Paketin ilk 3 degeri atisin hedef noktasi (x, y, z). Mob paketinde y yerine sonuc gelir,
		// o yuzden yuksekligi zeminden aliyoruz. Nokta yoksa (0,0) skili atanin ayaginin dibini kullan.
		__Vector3 vCenter((float) Data[0], 0.0f, (float) Data[2]);
		if ((Data[0] == 0 && Data[2] == 0) || pSkill->iTarget == SKILLMAGIC_TARGET_AREA)
			vCenter = pPlayer->Position();
		vCenter.y = ACT_WORLD->GetHeightWithTerrain(vCenter.x, vCenter.z);
		CGameProcedure::s_pFX->TriggerBundle(iSourceID, 0, pSkill->iTargetFX, vCenter);
		return;
	}

	if (iTargetID == -1)
	{
		__Vector3 vTargetPos(Data[0], Data[1], Data[2]);
		CGameProcedure::s_pFX->TriggerBundle(iSourceID, 0, pSkill->iTargetFX, vTargetPos);
	}
	else
		CGameProcedure::s_pFX->TriggerBundle(iSourceID, 0, pSkill->iTargetFX, iTargetID, pSkill->iTargetPart);
}

void CMagicSkillMng::MsgRecv_Fail(Packet& pkt)
{
	////common.....//////////////////////////////////////////////////////////////
	//
	uint32_t dwMagicID = pkt.read<uint32_t>();
	int iSourceID      = pkt.read<int16_t>();
	int iTargetID      = pkt.read<int16_t>();

	int16_t Data[6];
	for (int i = 0; i < 6; i++)
	{
		Data[i] = pkt.read<int16_t>();
	}
	CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, false);
	if (pPlayer == nullptr)
		return;

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	if (pSkill == nullptr)
		return;
	//
	////common.....//////////////////////////////////////////////////////////////

	if (pPlayer != nullptr && iSourceID != s_pPlayer->IDNumber() && pPlayer->State() == PSA_SPELLMAGIC)
	{
		pPlayer->m_iMagicAni       = pSkill->iSelfAnimID2;
		pPlayer->m_fCastFreezeTime = 0.0f;
		pPlayer->Action(PSA_SPELLMAGIC, false);

		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);
	}

	if (Data[3] == SKILLMAGIC_FAIL_ATTACKZERO)
	{
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);

		if (iSourceID == s_pPlayer->IDNumber())
		{
			s_pPlayer->m_dwMagicID = 0xffffffff;
			m_pGameProcMain->CommandSitDown(false, false);

			std::string szMsg = fmt::format_text_resource(IDS_MSG_FMT_TARGET_ATTACK_FAILED, pSkill->szName);
			m_pGameProcMain->MsgOutput(szMsg, 0xffff3b3b);
		}
		return;
	}

	if (Data[3] == SKILLMAGIC_FAIL_NOEFFECT)
	{
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);

		if (pPlayer != nullptr)
			pPlayer->Action(PSA_BASIC, true);

		if (iSourceID == s_pPlayer->IDNumber())
		{
			s_pPlayer->m_dwMagicID = 0xffffffff;
			m_pGameProcMain->CommandSitDown(false, false); // 혹시라도 앉아있음 일으켜 세운다..

			std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_EFFECTING, pSkill->szName);
			m_pGameProcMain->MsgOutput(szMsg, 0xffff3b3b);
		}
		return;
	}

	if (Data[3] == SKILLMAGIC_FAIL_CASTING) //	캐스팅 실패인 것이다..
	{
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -1, true);
		CGameProcedure::s_pFX->Stop(iSourceID, iSourceID, pSkill->iSelfFX1, -2, true);

		if (pPlayer != nullptr)
			pPlayer->Action(PSA_BASIC, true);

		if (iSourceID == s_pPlayer->IDNumber())
		{
			s_pPlayer->m_dwMagicID = 0xffffffff;
			m_pGameProcMain->CommandSitDown(false, false); // 혹시라도 앉아있음 일으켜 세운다..

			std::string szMsg = fmt::format_text_resource(IDS_SKILL_FAIL_CASTING);
			m_pGameProcMain->MsgOutput(szMsg, 0xffff3b3b);
		}
		return;
	}

	if (Data[3] == SKILLMAGIC_FAIL_KILLFLYING) //flying효과 죽이고..그자리에 타겟효과 해라..
	{
		if (iSourceID == s_pPlayer->IDNumber()
			|| ((iTargetID == s_pPlayer->IDNumber() && s_pOPMgr->NPCGetByID(iSourceID, false) != nullptr)))
		{
			RemoveIdx(Data[4]);
		}
		else
			CGameProcedure::s_pFX->Stop(iSourceID, iTargetID, pSkill->iFlyingFX, Data[4]);

		if (iTargetID == s_pPlayer->IDNumber())
		{
			if (pSkill->dw1stTableType == 2 || pSkill->dw2ndTableType == 2)
			{
				StopCastingByRatio();
			}
			else if (pSkill->dw1stTableType == 3 || pSkill->dw2ndTableType == 3)
			{
				__TABLE_UPC_SKILL_TYPE_3* pType3 = m_pTbl_Type_3->Find(dwMagicID);

				if (pType3->iAttribute == 3)
				{
					StopCastingByRatio();
					StunMySelf(pType3);
				}
			}
		}

		CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(iTargetID, false);
		if (pTarget != nullptr)
		{
			CGameProcedure::s_pFX->TriggerBundle(iSourceID, pSkill->iTargetPart, pSkill->iTargetFX, iTargetID, pSkill->iTargetPart);
		}
		else
		{
			__Vector3 TargetPos(Data[0], Data[1], Data[2]);
			CGameProcedure::s_pFX->TriggerBundle(iSourceID, 0, pSkill->iTargetFX, TargetPos);
		}
		return;
	}

	//그외 stop이 필요한게 있을꺼야..
	//그땐...
	//CGameProcedure::s_pFX->Stop(iSourceID, iTargetID, pSkill->iSelfFX, 0);
}

//type4 해제..
void CMagicSkillMng::MsgRecv_BuffType(Packet& pkt)
{
	int iBuffType                             = pkt.read<uint8_t>();
	__InfoPlayerBase* pInfoBase               = &(s_pPlayer->m_InfoBase);
	__InfoPlayerMySelf* pInfoExt              = &(s_pPlayer->m_InfoExt);

	std::multimap<int, uint32_t>::iterator it = m_ListBuffTypeID.find(iBuffType);
	if (it != m_ListBuffTypeID.end())
	{
		__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(it->second);
		m_pGameProcMain->m_pUIStateBarAndMiniMap->DelMagic(pSkill);
		m_ListBuffTypeID.erase(it);
	}

	switch (iBuffType)
	{
		case BUFFTYPE_MAXHP:
			if (pInfoBase->iHP < pInfoBase->iHPMax)
			{
				pInfoBase->iHPMax -= m_iMaxHP;
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateHP(pInfoBase->iHP, pInfoBase->iHPMax);
			}
			m_iMaxHP = 0;
			break;
		case BUFFTYPE_AC:
			pInfoExt->iGuard_Delta -= m_iAC;
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateGuardPoint(pInfoExt->iGuard, pInfoExt->iGuard_Delta);
			m_iAC = 0;
			break;
		case BUFFTYPE_ATTACK:
			if (m_iAttack)
				pInfoExt->iAttack_Delta -= m_iAttack;
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateAttackPoint(pInfoExt->iAttack, pInfoExt->iAttack_Delta);
			m_iAttack = 0;
			break;
		case BUFFTYPE_ATTACKSPEED:
			s_pPlayer->m_fAttackDelta /= m_fAttackSpeed;
			m_fAttackSpeed             = 1.0f;
			break;
		case BUFFTYPE_SPEED:
			s_pPlayer->m_fMoveDelta /= m_fSpeed;
			m_fSpeed                 = 1.0f;
			break;
		case BUFFTYPE_ABILITY:
			pInfoExt->iStrength_Delta     -= m_iStr;
			pInfoExt->iStamina_Delta      -= m_iSta;
			pInfoExt->iDexterity_Delta    -= m_iDex;
			pInfoExt->iIntelligence_Delta -= m_iInt;
			pInfoExt->iMagicAttak_Delta   -= m_iMAP;

			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStrength(pInfoExt->iStrength, pInfoExt->iStrength_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStamina(pInfoExt->iStamina, pInfoExt->iStamina_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateDexterity(pInfoExt->iDexterity, pInfoExt->iDexterity_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateIntelligence(pInfoExt->iIntelligence, pInfoExt->iIntelligence_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateMagicAttak(pInfoExt->iMagicAttak, pInfoExt->iMagicAttak_Delta);

			m_iStr = 0;
			m_iSta = 0;
			m_iDex = 0;
			m_iInt = 0;
			m_iMAP = 0;
			break;
		case BUFFTYPE_RESIST:
			pInfoExt->iRegistFire_Delta   -= m_iFireR;
			pInfoExt->iRegistCold_Delta   -= m_iColdR;
			pInfoExt->iRegistLight_Delta  -= m_iLightningR;
			pInfoExt->iRegistMagic_Delta  -= m_iMagicR;
			pInfoExt->iRegistCurse_Delta  -= m_iDeseaseR;
			pInfoExt->iRegistPoison_Delta -= m_iPoisonR;

			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistFire(pInfoExt->iRegistFire, pInfoExt->iRegistFire_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCold(pInfoExt->iRegistCold, pInfoExt->iRegistCold_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistLight(pInfoExt->iRegistLight, pInfoExt->iRegistLight_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistMagic(pInfoExt->iRegistMagic, pInfoExt->iRegistMagic_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCurse(pInfoExt->iRegistCurse, pInfoExt->iRegistCurse_Delta);
			m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistPoison(pInfoExt->iRegistPoison, pInfoExt->iRegistPoison_Delta);

			m_iFireR      = 0;
			m_iColdR      = 0;
			m_iLightningR = 0;
			m_iMagicR     = 0;
			m_iDeseaseR   = 0;
			m_iPoisonR    = 0;
			break;

		default:
			break;
	}
}

//
//
//
void CMagicSkillMng::FlyingType2(__TABLE_UPC_SKILL* pSkill, int iSourceID, int iTargetID, int16_t* pData)
{
	CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, true);
	if (pPlayer == nullptr)
		return;
	__TABLE_UPC_SKILL_TYPE_2* pType2 = m_pTbl_Type_2->Find(pSkill->dwID);
	if (pType2 == nullptr)
		return;

	int LeftItem  = pPlayer->ItemClass_LeftHand() / 10;
	int RightItem = pPlayer->ItemClass_RightHand() / 10;

	if (LeftItem == (ITEM_CLASS_BOW / 10)) //활이닷..
	{
		CN3Base::s_SndMgr.PlayOnceAndRelease(ID_SOUND_SKILL_THROW_ARROW, &(pPlayer->Position()));
	}
	else if (RightItem == (ITEM_CLASS_JAVELIN / 10)) //투창이닷...pla
	{
	}

	int spart1 = pSkill->iSelfPart1 % 1000;

	__Vector3 vTargetPos(0, 0, 0);

	CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(iTargetID, false);
	MykoFxVelocity mykoFxVel(pSkill);
	if (pTarget == nullptr)
	{
		vTargetPos = pPlayer->Position() + pPlayer->Direction();
		CGameProcedure::s_pFX->TriggerBundle(
			iSourceID, spart1, pSkill->iFlyingFX, vTargetPos + pPlayer->Position(), pData[3], pType2->iSuccessType);

		int NumArrow          = (pType2->iNumArrow - 1) >> 1;
		int idx               = pData[3];

		__Vector3 vTargetPos2 = vTargetPos - pPlayer->Position();
		__Vector3 vTargetPos3;
		__Matrix44 mtx;
		for (int i = 1; i <= NumArrow; i++)
		{
			float fAng = (__PI * (float) i) / 12.0f; // 15도 씩 나눠서...

			mtx.Identity();
			mtx.RotationY(-fAng);
			vTargetPos3 = vTargetPos2 * mtx;
			CGameProcedure::s_pFX->TriggerBundle(
				iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, pType2->iSuccessType);

			mtx.Identity();
			mtx.RotationY(fAng);
			vTargetPos3 = vTargetPos2 * mtx;
			CGameProcedure::s_pFX->TriggerBundle(
				iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, pType2->iSuccessType);
		}
	}
	else
	{
		vTargetPos = pTarget->Center();

		if (pType2->iSuccessType == FX_BUNDLE_MOVE_DIR_FIXEDTARGET)
		{
			CGameProcedure::s_pFX->TriggerBundle(
				iSourceID, spart1, pSkill->iFlyingFX, vTargetPos, pData[3], FX_BUNDLE_MOVE_DIR_FIXEDTARGET);

			int NumArrow          = (pType2->iNumArrow - 1) >> 1;

			int idx               = pData[3];

			__Vector3 vTargetPos2 = vTargetPos - pPlayer->Position();
			__Vector3 vTargetPos3;
			__Matrix44 mtx;
			for (int i = 1; i <= NumArrow; i++)
			{
				float fAng = (__PI * (float) i) / 12.0f; // 15도 씩 나눠서...

				mtx.Identity();
				mtx.RotationY(-fAng);
				vTargetPos3 = vTargetPos2 * mtx;
				CGameProcedure::s_pFX->TriggerBundle(
					iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, FX_BUNDLE_MOVE_DIR_FIXEDTARGET);

				mtx.Identity();
				mtx.RotationY(fAng);
				vTargetPos3 = vTargetPos2 * mtx;
				CGameProcedure::s_pFX->TriggerBundle(
					iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, FX_BUNDLE_MOVE_DIR_FIXEDTARGET);
			}
		}

		else
		{
			CGameProcedure::s_pFX->TriggerBundle(
				iSourceID, spart1, pSkill->iFlyingFX, iTargetID, pSkill->iTargetPart, pData[3], pType2->iSuccessType);

			int NumArrow          = (pType2->iNumArrow - 1) >> 1;

			int idx               = pData[3];

			__Vector3 vTargetPos2 = vTargetPos - pPlayer->Position();
			__Vector3 vTargetPos3;
			__Matrix44 mtx;
			for (int i = 1; i <= NumArrow; i++)
			{
				float fAng = (__PI * (float) i) / 12.0f; // 15도 씩 나눠서...

				mtx.Identity();
				mtx.RotationY(-fAng);
				vTargetPos3 = vTargetPos2 * mtx;
				CGameProcedure::s_pFX->TriggerBundle(
					iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, pType2->iSuccessType);

				mtx.Identity();
				mtx.RotationY(fAng);
				vTargetPos3 = vTargetPos2 * mtx;
				CGameProcedure::s_pFX->TriggerBundle(
					iSourceID, spart1, pSkill->iFlyingFX, vTargetPos3 + pPlayer->Position(), idx++, pType2->iSuccessType);
			}
		}
	}

	//__TABLE_UPC_SKILL_TYPE_2* pType2 = m_pTbl_Type_2->Find(pSkill->dwID);
	//if(pType2 != nullptr)	CGameProcedure::s_pFX->Trigger(iSourceID, spart1, pSkill->iFlyingFX, iTargetID, 	pSkill->iTargetPart, pData[3], pType2->iSuccessType);
}

//
//
//

bool CMagicSkillMng::EffectingType1(uint32_t dwMagicID, int iSourceID, int iTargetID)
{
	CPlayerBase* pTarget = m_pGameProcMain->CharacterGetByID(iTargetID, false);
	if (pTarget != nullptr)
	{
		if (iSourceID != s_pPlayer->IDNumber()) // 내가 스킬을 쓸때..
		{
			__TABLE_UPC_SKILL_TYPE_1* pType1 = m_pTbl_Type_1->Find(dwMagicID);
			if (pType1 != nullptr)
			{
				CPlayerBase* pPlayer = m_pGameProcMain->CharacterGetByID(iSourceID, true);
				__ASSERT(pPlayer, "NULL Player Pointer!!");
				if (pPlayer != nullptr)
				{
					pPlayer->RotateTo(pTarget);

					// TODO: Update this. It's intended to apply based on the equipped weapon type,
					// and rather than manually queue, this behaviour will be passed through Action().
					e_Ani eAni = (e_Ani) pType1->iAct[0];
					pPlayer->Action(PSA_SPELLMAGIC, false, pTarget, false);
					pPlayer->AnimationAdd(eAni, true);
				}
			}
		}
	}
	return true;
}

void CMagicSkillMng::EffectingType3(uint32_t dwMagicID)
{
	__TABLE_UPC_SKILL_TYPE_3* pType3 = m_pTbl_Type_3->Find(dwMagicID);
	__ASSERT(pType3, "NULL type3 Pointer!!");
	if (pType3 == nullptr)
		return;

	StunMySelf(pType3);

	int key = 0;
	if (pType3->iStartDamage > 0 || (pType3->iStartDamage == 0 && pType3->iDuraDamage > 0))
		key = DDTYPE_TYPE3_DUR_OUR;
	else
		key = DDTYPE_TYPE3_DUR_ENEMY;

	if (key == DDTYPE_TYPE3_DUR_ENEMY && pType3->iAttribute == 3)
		StopCastingByRatio();

	if (pType3->iDurationTime == 0)
		return;

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	m_pGameProcMain->m_pUIStateBarAndMiniMap->AddMagic(pSkill, (float) pType3->iDurationTime);
	m_ListBuffTypeID.insert(stlmultimapVAL_INT_DWORD(key, dwMagicID));
}

//
//
//
void CMagicSkillMng::EffectingType4(uint32_t dwMagicID)
{
	__TABLE_UPC_SKILL_TYPE_4* pType4 = m_pTbl_Type_4->Find(dwMagicID);
	__ASSERT(pType4, "NULL type4 Pointer!!");
	if (pType4 == nullptr)
		return;

	__InfoPlayerBase* pInfoBase               = &(s_pPlayer->m_InfoBase);
	__InfoPlayerMySelf* pInfoExt              = &(s_pPlayer->m_InfoExt);

	std::multimap<int, uint32_t>::iterator it = m_ListBuffTypeID.find(pType4->iBuffType);
	if (it != m_ListBuffTypeID.end())
	{
		__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(it->second);
		m_pGameProcMain->m_pUIStateBarAndMiniMap->DelMagic(pSkill);
		m_ListBuffTypeID.erase(it);
	}

	__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(dwMagicID);
	m_pGameProcMain->m_pUIStateBarAndMiniMap->AddMagic(pSkill, (float) pType4->iDuration);
	m_ListBuffTypeID.insert(stlmultimapVAL_INT_DWORD(pType4->iBuffType, dwMagicID));

	//같은 버프타입의 마법은 중복사용할 수 없다...먼저 사용된 것만 유효..
	if (pType4 != nullptr)
	{
		switch (pType4->iBuffType)
		{
			case BUFFTYPE_MAXHP:
				pInfoBase->iHPMax -= m_iMaxHP;

				m_iMaxHP           = pType4->iMaxHP;
				pInfoBase->iHPMax += m_iMaxHP;
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateHP(pInfoBase->iHP, pInfoBase->iHPMax);
				break;

			case BUFFTYPE_AC:
				pInfoExt->iGuard_Delta -= m_iAC;

				m_iAC                   = pType4->iAC;
				pInfoExt->iGuard_Delta += m_iAC;
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateGuardPoint(pInfoExt->iGuard, pInfoExt->iGuard_Delta);
				break;

			case BUFFTYPE_ATTACK:
				pInfoExt->iAttack_Delta -= m_iAttack;

				m_iAttack                = (pInfoExt->iAttack * pType4->iAttack / 100) - pInfoExt->iAttack;
				pInfoExt->iAttack_Delta += m_iAttack;
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateAttackPoint(pInfoExt->iAttack, pInfoExt->iAttack_Delta);
				break;

			case BUFFTYPE_ATTACKSPEED:
				s_pPlayer->m_fAttackDelta /= m_fAttackSpeed;

				m_fAttackSpeed             = (float) pType4->iAttackSpeed / 100.0f;
				s_pPlayer->m_fAttackDelta *= m_fAttackSpeed;
				break;

			case BUFFTYPE_SPEED:
				s_pPlayer->m_fMoveDelta /= m_fSpeed;

				m_fSpeed                 = (float) pType4->iMoveSpeed / 100.0f;
				s_pPlayer->m_fMoveDelta *= m_fSpeed;
				break;

			case BUFFTYPE_ABILITY:
				pInfoExt->iStrength_Delta     -= m_iStr;
				pInfoExt->iStamina_Delta      -= m_iSta;
				pInfoExt->iDexterity_Delta    -= m_iDex;
				pInfoExt->iIntelligence_Delta -= m_iInt;
				pInfoExt->iMagicAttak_Delta   -= m_iMAP;

				m_iStr                         = pType4->iStr;
				m_iSta                         = pType4->iSta;
				m_iDex                         = pType4->iDex;
				m_iInt                         = pType4->iInt;
				m_iMAP                         = pType4->iMAP;

				pInfoExt->iStrength_Delta     += m_iStr;
				pInfoExt->iStamina_Delta      += m_iSta;
				pInfoExt->iDexterity_Delta    += m_iDex;
				pInfoExt->iIntelligence_Delta += m_iInt;
				pInfoExt->iMagicAttak_Delta   += m_iMAP;

				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStrength(pInfoExt->iStrength, pInfoExt->iStrength_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStamina(pInfoExt->iStamina, pInfoExt->iStamina_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateDexterity(pInfoExt->iDexterity, pInfoExt->iDexterity_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateIntelligence(pInfoExt->iIntelligence, pInfoExt->iIntelligence_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateMagicAttak(pInfoExt->iMagicAttak, pInfoExt->iMagicAttak_Delta);
				break;

			case BUFFTYPE_RESIST:
				pInfoExt->iRegistFire_Delta   -= m_iFireR;
				pInfoExt->iRegistCold_Delta   -= m_iColdR;
				pInfoExt->iRegistLight_Delta  -= m_iLightningR;
				pInfoExt->iRegistMagic_Delta  -= m_iMagicR;
				pInfoExt->iRegistCurse_Delta  -= m_iDeseaseR;
				pInfoExt->iRegistPoison_Delta -= m_iPoisonR;

				m_iFireR                       = pType4->iFireResist;
				m_iColdR                       = pType4->iColdResist;
				m_iLightningR                  = pType4->iLightningResist;
				m_iMagicR                      = pType4->iMagicResist;
				m_iDeseaseR                    = pType4->iDeseaseResist;
				m_iPoisonR                     = pType4->iPoisonResist;

				pInfoExt->iRegistFire_Delta   += m_iFireR;
				pInfoExt->iRegistCold_Delta   += m_iColdR;
				pInfoExt->iRegistLight_Delta  += m_iLightningR;
				pInfoExt->iRegistMagic_Delta  += m_iMagicR;
				pInfoExt->iRegistCurse_Delta  += m_iDeseaseR;
				pInfoExt->iRegistPoison_Delta += m_iPoisonR;

				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistFire(pInfoExt->iRegistFire, pInfoExt->iRegistFire_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCold(pInfoExt->iRegistCold, pInfoExt->iRegistCold_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistLight(pInfoExt->iRegistLight, pInfoExt->iRegistLight_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistMagic(pInfoExt->iRegistMagic, pInfoExt->iRegistMagic_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCurse(pInfoExt->iRegistCurse, pInfoExt->iRegistCurse_Delta);
				m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistPoison(pInfoExt->iRegistPoison, pInfoExt->iRegistPoison_Delta);
				break;

			default:
				break;
		}
	}
}

//
//	내가 쓰는 스킬이나 마법은 내가 인덱스를 넣어서 관리한다..
//	이건 인덱스 넣는 함수..
//
int CMagicSkillMng::AddIdx(uint32_t MagicID, int iNum)
{
	int idx = 0;
	std::map<int, uint32_t>::iterator it;

	//연결되는 index를 여러개 한꺼번에 만드는 경우..
	if (iNum > 1)
	{
		if (m_MySelf.size() != 0)
		{
			it = m_MySelf.end();
			it--;
			idx = it->first + 1;
		}
		else
			idx = 1;

		for (int i = 0; i < iNum; i++)
		{
			m_MySelf.insert(stlmapVAL_INT_DWORD(idx + i, MagicID));
		}
		return idx;
	}

	//그냥 하나의 인덱스만 만드는 경우..
	for (it = m_MySelf.begin(); it != m_MySelf.end(); it++)
	{
		if (it->first == idx)
		{
			idx++;
			continue;
		}
		else
		{
			m_MySelf.insert(stlmapVAL_INT_DWORD(idx, MagicID));
			break;
		}
	}
	if (it == m_MySelf.end())
	{
		m_MySelf.insert(stlmapVAL_INT_DWORD(idx, MagicID));
	}

	return idx;
}

//
//
//
void CMagicSkillMng::InitType4()
{
	m_iBuffType    = 0;

	m_fAttackSpeed = 1.0f;
	m_fSpeed       = 1.0f;

	m_iAC          = 0;
	m_iAttack      = 0;
	m_iMaxHP       = 0;
	m_iStr         = 0;
	m_iSta         = 0;
	m_iDex         = 0;
	m_iInt         = 0;
	m_iMAP         = 0;
	m_iFireR       = 0;
	m_iColdR       = 0;
	m_iLightningR  = 0;
	m_iMagicR      = 0;
	m_iDeseaseR    = 0;
	m_iPoisonR     = 0;

	std::multimap<int, uint32_t>::iterator its, ite;
	its = m_ListBuffTypeID.begin();
	ite = m_ListBuffTypeID.end();

	for (; its != ite; its++)
	{
		__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find((*its).second);
		m_pGameProcMain->m_pUIStateBarAndMiniMap->DelMagic(pSkill);
	}
	m_ListBuffTypeID.clear();
}

//
//	이건 인덱스 제거하는 함수..
//
void CMagicSkillMng::RemoveIdx(int idx)
{
	m_MySelf.erase(idx);
}

uint32_t CMagicSkillMng::GetMagicID(int idx)
{
	std::map<int, uint32_t>::iterator it = m_MySelf.find(idx);
	return it->second;
}

bool CMagicSkillMng::IsPositiveMagic(uint32_t dwMagicID)
{
	__TABLE_UPC_SKILL* pSkill = CGameBase::s_pTbl_Skill.Find(dwMagicID);
	if (pSkill == nullptr)
		return true;

	if (pSkill->dw1stTableType == 3 || pSkill->dw2ndTableType == 3)
	{
		__TABLE_UPC_SKILL_TYPE_3* pType3 = m_pTbl_Type_3->Find(dwMagicID);
		if (pType3 == nullptr)
			return true;

		int key = 0;
		if (pType3->iStartDamage > 0 || (pType3->iStartDamage == 0 && pType3->iDuraDamage > 0))
			key = DDTYPE_TYPE3_DUR_OUR;
		else
			key = DDTYPE_TYPE3_DUR_ENEMY;

		key += pType3->iDDType;
		if (key == DDTYPE_TYPE3_DUR_OUR)
			return true;
		return false;
	}
	if (pSkill->dw1stTableType == 4 || pSkill->dw2ndTableType == 4)
	{
		__TABLE_UPC_SKILL_TYPE_4* pType4 = m_pTbl_Type_4->Find(dwMagicID);
		if (pType4 == nullptr)
			return true;

		switch (pType4->iBuffType)
		{
			case BUFFTYPE_MAXHP:
				if (pType4->iMaxHP > 0)
					return true;
				break;

			case BUFFTYPE_AC:
				if (pType4->iAC > 0)
					return true;
				break;

			case BUFFTYPE_RESIZE:
				return true;

			case BUFFTYPE_ATTACK:
				if (pType4->iAttack > 100)
					return true;
				break;

			case BUFFTYPE_ATTACKSPEED:
				if (pType4->iAttackSpeed > 100)
					return true;
				break;

			case BUFFTYPE_SPEED:
				if (pType4->iMoveSpeed > 100)
					return true;
				break;

			case BUFFTYPE_ABILITY:
				if (pType4->iStr > 0 || pType4->iSta > 0 || pType4->iDex > 0 || pType4->iInt > 0 || pType4->iMAP > 0)
					return true;
				break;

			case BUFFTYPE_RESIST:
				if (pType4->iFireResist > 0 || pType4->iColdResist > 0 || pType4->iLightningResist > 0 || pType4->iMagicResist > 0
					|| pType4->iDeseaseResist > 0 || pType4->iPoisonResist > 0)
					return true;
				break;

			default:
				break;
		}
	}
	return false;
}

void CMagicSkillMng::ClearDurationalMagic()
{
	__InfoPlayerBase* pInfoBase  = &(s_pPlayer->m_InfoBase);
	__InfoPlayerMySelf* pInfoExt = &(s_pPlayer->m_InfoExt);

	if (pInfoBase->iHP < pInfoBase->iHPMax)
	{
		pInfoBase->iHPMax -= m_iMaxHP;
		m_pGameProcMain->m_pUIVar->m_pPageState->UpdateHP(pInfoBase->iHP, pInfoBase->iHPMax);
	}
	m_iMaxHP                = 0;

	pInfoExt->iGuard_Delta -= m_iAC;
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateGuardPoint(pInfoExt->iGuard, pInfoExt->iGuard_Delta);
	m_iAC = 0;

	if (m_iAttack)
		pInfoExt->iAttack_Delta -= m_iAttack;
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateAttackPoint(pInfoExt->iAttack, pInfoExt->iAttack_Delta);
	m_iAttack                      = 0;

	s_pPlayer->m_fAttackDelta     /= m_fAttackSpeed;
	m_fAttackSpeed                 = 1.0f;

	s_pPlayer->m_fMoveDelta       /= m_fSpeed;
	m_fSpeed                       = 1.0f;

	pInfoExt->iStrength_Delta     -= m_iStr;
	pInfoExt->iStamina_Delta      -= m_iSta;
	pInfoExt->iDexterity_Delta    -= m_iDex;
	pInfoExt->iIntelligence_Delta -= m_iInt;
	pInfoExt->iMagicAttak_Delta   -= m_iMAP;
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStrength(pInfoExt->iStrength, pInfoExt->iStrength_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateStamina(pInfoExt->iStamina, pInfoExt->iStamina_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateDexterity(pInfoExt->iDexterity, pInfoExt->iDexterity_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateIntelligence(pInfoExt->iIntelligence, pInfoExt->iIntelligence_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateMagicAttak(pInfoExt->iMagicAttak, pInfoExt->iMagicAttak_Delta);
	m_iStr                         = 0;
	m_iSta                         = 0;
	m_iDex                         = 0;
	m_iInt                         = 0;
	m_iMAP                         = 0;

	pInfoExt->iRegistFire_Delta   -= m_iFireR;
	pInfoExt->iRegistCold_Delta   -= m_iColdR;
	pInfoExt->iRegistLight_Delta  -= m_iLightningR;
	pInfoExt->iRegistMagic_Delta  -= m_iMagicR;
	pInfoExt->iRegistCurse_Delta  -= m_iDeseaseR;
	pInfoExt->iRegistPoison_Delta -= m_iPoisonR;
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistFire(pInfoExt->iRegistFire, pInfoExt->iRegistFire_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCold(pInfoExt->iRegistCold, pInfoExt->iRegistCold_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistLight(pInfoExt->iRegistLight, pInfoExt->iRegistLight_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistMagic(pInfoExt->iRegistMagic, pInfoExt->iRegistMagic_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistCurse(pInfoExt->iRegistCurse, pInfoExt->iRegistCurse_Delta);
	m_pGameProcMain->m_pUIVar->m_pPageState->UpdateRegistPoison(pInfoExt->iRegistPoison, pInfoExt->iRegistPoison_Delta);
	m_iFireR      = 0;
	m_iColdR      = 0;
	m_iLightningR = 0;
	m_iMagicR     = 0;
	m_iDeseaseR   = 0;
	m_iPoisonR    = 0;

	InitType4();
}

void CMagicSkillMng::StopCastingByRatio()
{
	m_pGameProcMain->CommandSitDown(false, false); // 일으켜 세운다.
	if (IsCasting())
	{
		__TABLE_UPC_SKILL* pSkill = s_pTbl_Skill.Find(s_pPlayer->m_dwMagicID);
		if (pSkill != nullptr)
		{
			int SuccessValue = rand() % 100;
			if (SuccessValue >= pSkill->iPercentSuccess) // 스킬 테이블에 있는 확률대로 실패한다..
			{
				FailCast(pSkill);
				//if(	s_pPlayer->Action(PSA_BASIC, false, nullptr, true); // 캐스팅 취소, 기본동작으로 강제 세팅..
			}
		}
	}
}

void CMagicSkillMng::StunMySelf(__TABLE_UPC_SKILL_TYPE_3* pType3)
{
	if (pType3->iAttribute != 3)
		return;

	int sample                   = rand() % 101;

	__InfoPlayerMySelf* pInfoExt = &(s_pPlayer->m_InfoExt);

	float Regist                 = (float) (pInfoExt->iRegistLight + pInfoExt->iRegistLight_Delta);
	if (Regist > 80.0f)
		Regist = 80.0f;

	float Prob = (30.0f + (40.0f - (40.0f * (Regist / 80.0f))));

	if (sample < (int) Prob)                           //얼어라...
	{
		m_pGameProcMain->CommandSitDown(false, false); // 일으켜 세운다.
		s_pPlayer->Stun(STUN_TIME);
	}
}

float CMagicSkillMng::GetCooldown(const __TABLE_UPC_SKILL* pSkill) const
{
	if (pSkill->iSelfAnimID1 > 0)
	{
		auto it = m_RecastTimes.find(pSkill->dwID);
		if (it == m_RecastTimes.end())
			return -1;

		return it->second;
	}
	else
	{
		auto it = m_NonActionRecastTimes.find(pSkill->dwID);
		if (it == m_NonActionRecastTimes.end())
			return -1;

		return it->second;
	}
}
