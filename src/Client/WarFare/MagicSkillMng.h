#ifndef CLIENT_WARFARE_MAGICSKILLMNG_H
#define CLIENT_WARFARE_MAGICSKILLMNG_H

#pragma once

#include "GameDef.h"
#include "GameBase.h"
#include <map>
#include <shared/MykoDengeTanim.h>

typedef std::map<int, uint32_t>::value_type stlmapVAL_INT_DWORD;
typedef std::multimap<int, uint32_t>::value_type stlmultimapVAL_INT_DWORD;

class CMagicSkillMng : public CGameBase
{
public:
	class CGameProcMain* m_pGameProcMain;

	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_1>* m_pTbl_Type_1;
	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_2>* m_pTbl_Type_2;
	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_3>* m_pTbl_Type_3;
	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_4>* m_pTbl_Type_4;
	//	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_6>*	m_pTbl_Type_6;
	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_7>* m_pTbl_Type_7;
	//	CN3TableBase<struct __TABLE_UPC_SKILL_TYPE_9>*	m_pTbl_Type_9;

	std::map<int, uint32_t> m_MySelf;

	int m_iTarget;
	__Vector3 m_vTargetPos;

	//나를 타겟으로 잡은 몬스터처리 관련..
	std::map<int, uint32_t> m_MobList; //	int m_iMobID; uint32_t m_dwMobMagicID;

	//related type4.....
	std::multimap<int, uint32_t> m_ListBuffTypeID;

	int m_iBuffType;

	float m_fAttackSpeed;
	float m_fSpeed;

	int m_iAC;
	int m_iAttack;
	int m_iMaxHP;
	int m_iStr;
	int m_iSta;
	int m_iDex;
	int m_iInt;
	int m_iMAP; // Magic Attack Point

	int m_iFireR;
	int m_iColdR;
	int m_iLightningR;
	int m_iMagicR;
	int m_iDeseaseR;
	int m_iPoisonR;

	//recast time...
	//float					m_fRecastTime;
	float m_fDelay;
	float m_fMykoReleaseLeft = -1.0f; // myko: skill cikinca birakma animasyonunun kalan suresi (sn), -1 = yok
	// myko: yakin dovus kombo. R / W / S / yere sol tik animasyonu keser (kombo acik). Kombo acikken bir onceki
	// yakin dovus skilinden kombo suresi (normal 0.8 sn) gecmeden basilirsa animasyon 0.2 sn sonra kesilir, Skill failed.
	bool m_bMykoComboOpen      = false;
	float m_fMykoLastMelee     = -100.0f; // son yakin dovus skili (basarisiz deneme dahil) zamani
	uint32_t m_dwMykoFailSkill = 0;       // okcu ayni-skill kilidi animasyonunun skili
	float m_fMykoFailLeft      = 0.0f;    // basarisiz kombo animasyonunun kesilmesine kalan sure
	float m_fMykoCagirIptal    = 0.0f;    // Summon Friend kendine: 0.5 sn sonra iptal + "Skill failed"
	bool m_bMykoSkillAnim      = false; // myko: skill animasyonu (kombo / birakma) gercekten oynuyor, bitene kadar sonraki skill yok
	float m_fMykoSkillAnimTime = 0.0f;  // o animasyon baslayali gecen sure
	int m_iMykoPrevAniCount    = 1;     // onceki karede siradaki hareket sayisi (son hareketin bittigini anlamak icin)
	float m_fMykoFailMsgTime   = -10.0f;
	float m_fMykoSonSkill      = -100.0f; // son sinif skilinin cikis zamani (meslek / skill kombo suresi icin)
	float m_fMykoKomboMesaj    = -10.0f;  // "Skill failed" yazisi tusa basili tutunca sel olmasin
	static float s_fMykoSonR;             // son duz vurus (R) zamani
	bool m_bMykoGeciciRet      = false; // son MsgSend_MagicProcess sadece bekleme / animasyon yuzunden reddedildi
	bool m_bMykoReleaseGated   = false; // birakma animasyonu gizli beklemeli bir skillin mi (otomatik ok atisi degil)

	// myko: skill arasi gizli bekleme (ms), sunucudan (WIZ_MYKO_SETTINGS type 4 / 5, skill editorunden)
	static int s_iMykoSkillDelayMs;
	static std::map<uint32_t, int> s_MykoSkillDelayMs;
	// myko: skill animasyon modu (skill editoru): 1 = hazirlama suresi 0 olsa da animasyon oynar
	static std::map<uint32_t, int> s_MykoSkillAnimMode;
	// myko: skill editoru, skille (ya da 1..4 = meslege) ozel skill sonrasi gorunmez bekleme (ms, type 8)
	//       ve animasyon hizi (%, type 9). Satir yoksa eski davranis.
	static std::map<uint32_t, int> s_MykoSkillBeklemeMs;
	static std::map<uint32_t, int> s_MykoSkillAnimHiz;
	static std::map<uint32_t, int> s_MykoSkillAnimSureMs;
	// skille ozel, yoksa meslege ozel deger; ikisi de yoksa -1
	static int MykoSkillOzelDeger(const std::map<uint32_t, int>& liste, const __TABLE_UPC_SKILL* pSkill);
	// toplam animasyon suresi (sn): hazirlamanin basindan animasyon bitene kadar; ayarlanmamissa 0
	static float MykoAnimSure(const __TABLE_UPC_SKILL* pSkill);
	float m_fMykoSonHazirlama = 0.0f; // son cikan skilin gercek hazirlama suresi (sn)
	bool m_bMykoReleaseLock   = false; // animasyon suresi ayarli skill: animasyon bitmeden yeni skill yok (R / W / S keser)
	void MykoAnimSureBirak(__TABLE_UPC_SKILL* pSkill);
	static int MykoBirakmaAni(const __TABLE_UPC_SKILL* pSkill);
	// myko: animasyon suresi ayarli skillin tek zaman cizelgesi (hazirlama suresinden bagimsiz)
	bool m_bMykoTl = false, m_bMykoTlGecti = false;
	float m_fMykoTlGecen = 0.0f, m_fMykoTlGecis = 0.0f, m_fMykoTlSon = 0.0f, m_fMykoTlHiz = 1.0f;
	int m_iMykoTlBirakma = -1;
	void MykoTlBasla(__TABLE_UPC_SKILL* pSkill);
	void MykoTlTick();
	// myko: okcu Multiple Shot (x515) / Arrow Shower (x555): ayni skill 1 sn icinde tekrar = Skill failed
	uint32_t m_dwMykoSonCikan = 0;
	float m_fMykoSonCikanZaman = -100.0f;
	// skill sonrasi gorunmez bekleme (sn), ayarlanmamissa -1
	static float MykoBeklemeSec(const __TABLE_UPC_SKILL* pSkill);
	// animasyon hizi carpani (1 = normal), ayarlanmamissa 0 (hazirlama animasyonu hazirlama suresine yayilir)
	static float MykoAnimHiz(const __TABLE_UPC_SKILL* pSkill);
	float m_fMykoBeklemeLeft = 0.0f; // skill editorundeki gorunmez beklemenin kalani: bitmeden yeni skill cikmaz
	// myko: denge editorunun istemci degerleri (WIZ_MYKO_SETTINGS type 6), gelmezse varsayilan
	static double s_MykoDenge[MykoDenge::ADET];
	static double MykoDengeAl(MykoDenge::Anahtar a);
	static void MykoDengeAyarla(int iSira, double dDeger);
	static bool MykoHazirlikAnimHep(const __TABLE_UPC_SKILL* pSkill);
	// myko: hazirlama suresi 0 olan buyude (animasyon modu 1) birakma / hazirlama animasyonunu oynatir
	void MykoInstantAnim(__TABLE_UPC_SKILL* pSkill);

	//related region magic...
	uint32_t m_dwRegionMagicState;     //0:마침..1:지역선택중..2:지역선택했음.
	__TABLE_UPC_SKILL m_dwRegionSkill; //선택된 지역스킬..

	//related non-casting action magic...
	uint32_t m_dwCastingStateNonAction; //0:아무것도 없는 평온한 상태 1: 캐스팅중
	float m_fCastTimeNonAction;
	uint32_t m_dwNonActionMagicID;
	int m_iNonActionMagicTarget;
	//float					m_fRecastTimeNonAction;

	//지역마법..
	int m_iMyRegionTargetFXID;

private:
	std::map<uint32_t, float> m_RecastTimes;          // Casting skills
	std::map<uint32_t, float> m_NonActionRecastTimes; // Instant skills, don't think this is actually needed

	// myko: alan skillerinde efekt tek sefer oynasin. anahtar = (kaynak id << 32) | skill id, deger = son oynama zamani
	std::map<uint64_t, float> m_MykoAreaFxTime;
#ifdef _DEBUG
	float m_fMsgUpdateTimer = 0.0f;
#endif
	float m_fZonePointerRotRad;
	float m_fZonePointerRadius;
	float m_fZonePointerRadiusEffective;

protected:
	bool CheckValidCondition(int iTargetID, const __TABLE_UPC_SKILL* pSkill) const;
	bool CheckValidDistance(const __TABLE_UPC_SKILL* pSkill, const __Vector3& vTargetPos, float fTargetRadius) const;

	void InitType4();

	void StartSkillMagicAtTargetPacket(__TABLE_UPC_SKILL* pSkill, int16_t TargetID);
	void StartSkillMagicAtPosPacket(__TABLE_UPC_SKILL* pSkill, const __Vector3& vPos);

	void ProcessCasting();

	void MobCasting(__TABLE_UPC_SKILL* pSkill, int iSourceID);

	void FlyingType2(__TABLE_UPC_SKILL* pSkill, int iSourceID, int iTargetID, int16_t* pData);

	void EffectingType4(uint32_t dwMagicID);
	void EffectingType3(uint32_t dwMagicID);
	bool EffectingType1(uint32_t dwMagicID, int iSourceID, int iTargetID);

	int AddIdx(uint32_t dwMagicID, int iNum = 1); //return value is index...
	void RemoveIdx(int idx);

	void SuccessCast(__TABLE_UPC_SKILL* pSkill, CPlayerBase* pTarget);
	void FailCast(__TABLE_UPC_SKILL* pSkill);

	// returns true if the player is currently equipping the required item group
	bool HasEquippedRequiredItemGroup(const __TABLE_UPC_SKILL* pSkill) const;

	// returns true if the player is currently equipping a weapon, if applicable
	bool HasRequiredWeaponEquipped(const __TABLE_UPC_SKILL* pSkill) const;

	bool HasRequiredMana(const __TABLE_UPC_SKILL* pSkill) const;
	bool HasRequiredHealth(const __TABLE_UPC_SKILL* pSkill) const;
	bool HasRequiredExhaustItem(const __TABLE_UPC_SKILL* pSkill, bool* reportError = nullptr) const;

public:
	bool CheckValidSkillMagic(const __TABLE_UPC_SKILL* pSkill) const;
	void StunMySelf(__TABLE_UPC_SKILL_TYPE_3* pType3);
	void StopCastingByRatio();
	void ClearDurationalMagic();

	bool IsPositiveMagic(uint32_t dwMagicID);
	bool IsCasting();
	uint32_t GetMagicID(int idx);

	bool MsgSend_MagicProcess(int iTargetID, __TABLE_UPC_SKILL* pSkill);
	void SetSkillCooldown(__TABLE_UPC_SKILL* pSkill);
	// myko: skill arasi bekleme. Otomatik ok / mizrak atisi (x003 / x009) ve sinif disi skiller (iksir vb.) haric.
	static bool MykoIsGatedSkill(const __TABLE_UPC_SKILL* pSkill);
	bool MykoAnimsiz(const __TABLE_UPC_SKILL* pSkill) const; // animasyonsuz (kombo da yok) skill
	static bool MykoDurmazSkill(const __TABLE_UPC_SKILL* pSkill); // rogue x705/x710/x725/x730/x760
	// yakin dovus (type 1) sinif skili: animasyon kilidi + kombo kurali bunlarda
	static bool MykoIsMeleeSkill(const __TABLE_UPC_SKILL* pSkill);
	// bu skilin kombo suresi (sn): skill editorunde skille ozel, yoksa 0.8
	static float MykoComboSec(const __TABLE_UPC_SKILL* pSkill);
	// MYKO_SKILL_GECIKME ozel satirlari: 1 warrior, 2 rogue, 3 mage, 4 priest meslek kombo suresi, 5 duz vurus (R)
	static int MykoMeslek(const __TABLE_UPC_SKILL* pSkill);
	static int MykoOzelMs(uint32_t dwKey);
	void MykoKomboMesaj();
	void MykoComboFail(__TABLE_UPC_SKILL* pSkill);
	// myko: R / W / S / yere sol tik: yakin dovus skill animasyonunu keser, kombo acilir.
	void MykoComboCancel();
	bool m_bMykoSkillAnimRogue = false; // oynayan skill animasyonu rogue (assassin) skili: R vurusu araya girebilir
	bool MykoSkillAnimPlaying() const
	{
		return (m_bMykoSkillAnim || m_fMykoFailLeft > 0.0f) && MykoDengeAl(MykoDenge::C_SKILL_ANIM_KILIDI) >= 0.5;
	}
	static float MykoSkillSpeed(const __TABLE_UPC_SKILL* pSkill);
	static float MykoCastMul(const __TABLE_UPC_SKILL* pSkill);
	void MsgRecv_Casting(Packet& pkt);
	void MsgRecv_Flying(Packet& pkt);
	void MsgRecv_Effecting(Packet& pkt);
	void MsgRecv_Fail(Packet& pkt);
	void MsgRecv_BuffType(Packet& pkt);

	void Init();
	void Tick();
	void UpdateZonePointerPositions();
	void CancelZonePointer();
	float GetCooldown(const __TABLE_UPC_SKILL* pSkill) const;

	CMagicSkillMng();
	CMagicSkillMng(CGameProcMain* pGameProcMain);
	~CMagicSkillMng() override;
};

#endif // CLIENT_WARFARE_MAGICSKILLMNG_H
