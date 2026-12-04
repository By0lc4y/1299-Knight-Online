// PlayerOtherMgr.cpp: implementation of the CPlayerOtherMgr class.
//
//////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "PlayerOtherMgr.h"
#include "PlayerMySelf.h"
#include "GameProcMain.h"
#include "MykoPazar.h"

#include <N3Base/DFont.h>
#include <N3Base/N3ShapeExtra.h>
#include <N3Base/LogWriter.h>

#include <cfloat>
#include <N3Base/N3Texture.h>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

// ---------------------------------------------------------------------------------------------
// Myko: pazar tezgahi modeli. 1299 istemci verisinde tezgah modeli yok; oyuncu kendi modelini
// Blender vb. ile yapip su dosyalari KOVeri\Misc klasorune koyarsa tezgah olarak o cizilir:
//   Misc\myko_tezgah.obj  (Wavefront OBJ, ucgen/dortgen yuzler, v / vt / vn)
//   Misc\myko_tezgah.png  (doku; .bmp / .tga / .dds / .jpg de olur, kenarlari 2'nin kuvveti)
//   Misc\myko_tezgah.ini  (istege bagli: OLCEK=1.0  DONUS=0  ILERI=0.95  YUKSEKLIK=0)
// 1 birim = 1 metre, model zemine (y = 0) oturur, orijin tezgahin alt-ortasi. Dosya yoksa eski
// kutu modeli (itembox.n3shape) kullanilir.
namespace
{
struct MykoTezgahObj
{
	bool bDenendi = false;
	bool bVar     = false;
	std::vector<__VertexT1> Kose;
	CN3Texture* pDoku = nullptr;
	float fOlcek      = 1.0f;
	float fDonus      = 0.0f; // derece
	float fIleri      = 0.95f; // karakterden tezgah ortasina (m)
	float fYukseklik  = 0.0f;
};

MykoTezgahObj& Tezgah()
{
	static MykoTezgahObj s;
	return s;
}

void MykoTezgahYukle()
{
	MykoTezgahObj& t = Tezgah();
	if (t.bDenendi)
		return;
	t.bDenendi              = true;

	const std::string szDir = CN3Base::PathGet() + "Misc\\";
	std::ifstream f(szDir + "myko_tezgah.obj");
	if (!f)
		return;

	std::vector<__Vector3> P, N;
	std::vector<std::pair<float, float>> T;
	std::string line;
	auto indeks = [](int i, size_t n) -> int
	{
		if (i < 0)
			return static_cast<int>(n) + i;
		return i - 1;
	};

	while (std::getline(f, line))
	{
		std::istringstream ss(line);
		std::string tag;
		ss >> tag;
		if (tag == "v")
		{
			float x = 0, y = 0, z = 0;
			ss >> x >> y >> z;
			P.emplace_back(x, y, -z); // OBJ sag el -> D3D sol el
		}
		else if (tag == "vt")
		{
			float u = 0, v = 0;
			ss >> u >> v;
			T.emplace_back(u, 1.0f - v);
		}
		else if (tag == "vn")
		{
			float x = 0, y = 0, z = 0;
			ss >> x >> y >> z;
			N.emplace_back(x, y, -z);
		}
		else if (tag == "f")
		{
			std::vector<__VertexT1> yuz;
			std::string tok;
			while (ss >> tok)
			{
				int iv = 0, it = 0, in = 0;
				const size_t a = tok.find('/');
				iv             = std::atoi(tok.substr(0, a).c_str());
				if (a != std::string::npos)
				{
					const size_t b = tok.find('/', a + 1);
					if (b == std::string::npos)
						it = std::atoi(tok.substr(a + 1).c_str());
					else
					{
						if (b > a + 1)
							it = std::atoi(tok.substr(a + 1, b - a - 1).c_str());
						in = std::atoi(tok.substr(b + 1).c_str());
					}
				}
				const int pv = indeks(iv, P.size());
				if (pv < 0 || pv >= static_cast<int>(P.size()))
					continue;
				__VertexT1 k;
				k.Set(P[pv], __Vector3(0, 1, 0), 0, 0);
				const int pt = it != 0 ? indeks(it, T.size()) : -1;
				if (pt >= 0 && pt < static_cast<int>(T.size()))
				{
					k.tu = T[pt].first;
					k.tv = T[pt].second;
				}
				const int pn = in != 0 ? indeks(in, N.size()) : -1;
				if (pn >= 0 && pn < static_cast<int>(N.size()))
					k.n = N[pn];
				yuz.push_back(k);
			}
			// cokgen -> ucgen yelpazesi; z ters cevrildigi icin sira da ters
			for (size_t i = 2; i < yuz.size(); i++)
			{
				t.Kose.push_back(yuz[0]);
				t.Kose.push_back(yuz[i]);
				t.Kose.push_back(yuz[i - 1]);
			}
		}
	}

	// Myko: model zemine otursun (en alt nokta y = 0); orijini ortada olan modeller yarisi gomulu cikiyordu
	if (!t.Kose.empty())
	{
		float fMinY = FLT_MAX;
		for (const __VertexT1& k : t.Kose)
			fMinY = std::min(fMinY, k.y);
		for (__VertexT1& k : t.Kose)
			k.y -= fMinY;
	}

	if (t.Kose.size() < 3)
	{
		CLogWriter::Write("Myko tezgah: myko_tezgah.obj okundu ama ucgen yok");
		t.Kose.clear();
		return;
	}

	for (const char* szUzanti : { "png", "bmp", "tga", "dds", "jpg" })
	{
		const std::string szDoku = szDir + "myko_tezgah." + szUzanti;
		if (std::ifstream(szDoku).good())
		{
			t.pDoku = new CN3Texture();
			if (!t.pDoku->LoadFromFile(szDoku))
			{
				delete t.pDoku;
				t.pDoku = nullptr;
			}
			break;
		}
	}

	std::ifstream ini(szDir + "myko_tezgah.ini");
	while (ini && std::getline(ini, line))
	{
		const size_t e = line.find('=');
		if (e == std::string::npos)
			continue;
		std::string k = line.substr(0, e);
		k.erase(std::remove_if(k.begin(), k.end(), [](unsigned char c) { return std::isspace(c) != 0; }), k.end());
		for (char& c : k)
			c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		const float v = static_cast<float>(std::atof(line.substr(e + 1).c_str()));
		if (k == "OLCEK" && v > 0.01f)
			t.fOlcek = v;
		else if (k == "DONUS")
			t.fDonus = v;
		else if (k == "ILERI")
			t.fIleri = v;
		else if (k == "YUKSEKLIK")
			t.fYukseklik = v;
	}

	t.bVar = true;
	CLogWriter::Write("Myko tezgah: myko_tezgah.obj yuklendi ({} ucgen, doku {})", t.Kose.size() / 3,
		t.pDoku != nullptr ? "var" : "yok");
}

void MykoTezgahCiz(const __Vector3& vKarakter, float fYaw)
{
	MykoTezgahObj& t           = Tezgah();
	LPDIRECT3DDEVICE9 dev      = CN3Base::s_lpD3DDev;
	if (dev == nullptr)
		return;

	__Vector3 vDir(std::sin(fYaw), 0, std::cos(fYaw));
	__Vector3 vPos = vKarakter + vDir * t.fIleri;
	vPos.y += t.fYukseklik;

	__Matrix44 mScale, mRot, mWorld;
	mScale.Scale(t.fOlcek, t.fOlcek, t.fOlcek);
	mRot.RotationY(fYaw + DegreesToRadians(t.fDonus));
	mWorld = mScale * mRot;
	mWorld.PosSet(vPos);

	DWORD dwLight = 0, dwCull = 0, dwAlpha = 0;
	dev->GetRenderState(D3DRS_LIGHTING, &dwLight);
	dev->GetRenderState(D3DRS_CULLMODE, &dwCull);
	dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlpha);

	D3DMATERIAL9 mtl {};
	mtl.Diffuse = mtl.Ambient = { 1.0f, 1.0f, 1.0f, 1.0f };
	dev->SetMaterial(&mtl);
	dev->SetRenderState(D3DRS_LIGHTING, TRUE);
	dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	dev->SetTransform(D3DTS_WORLD, mWorld.toD3D());
	dev->SetTexture(0, t.pDoku != nullptr ? t.pDoku->Get() : nullptr);
	dev->SetTextureStageState(0, D3DTSS_COLOROP, t.pDoku != nullptr ? D3DTOP_MODULATE : D3DTOP_SELECTARG2);
	dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	dev->SetFVF(FVF_VNT1);

	const size_t nUcgen = t.Kose.size() / 3;
	for (size_t i = 0; i < nUcgen; i += 20000)
	{
		const size_t n = std::min<size_t>(20000, nUcgen - i);
		dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(n), &t.Kose[i * 3], sizeof(__VertexT1));
	}

	dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	dev->SetRenderState(D3DRS_LIGHTING, dwLight);
	dev->SetRenderState(D3DRS_CULLMODE, dwCull);
	dev->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlpha);
}
} // namespace

CPlayerOtherMgr::CPlayerOtherMgr()
{
	m_iChrCountToRender = 0; // 렌더링되는 캐릭 카운트
}

CPlayerOtherMgr::~CPlayerOtherMgr()
{
	ReleaseUPCs();
	ReleaseNPCs();
	ReleaseCorpses();

	delete m_pItemBox;
	m_pItemBox = nullptr;
}

void CPlayerOtherMgr::ReleaseUPCs()
{
	it_UPC it = m_UPCs.begin(), itEnd = m_UPCs.end();
	for (; it != itEnd; it++)
		delete it->second;
	m_UPCs.clear();
}

void CPlayerOtherMgr::ReleaseNPCs()
{
	it_NPC it = m_NPCs.begin(), itEnd = m_NPCs.end();
	for (; it != itEnd; it++)
		delete it->second;
	m_NPCs.clear();
}

void CPlayerOtherMgr::ReleaseCorpses()
{
	it_NPC it = m_Corpses.begin(), itEnd = m_Corpses.end();
	for (; it != itEnd; it++)
		delete it->second;
	m_Corpses.clear();
}
//////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////
void CPlayerOtherMgr::Release()
{
	m_ItemBoxes.clear();
	ReleaseUPCs();
	ReleaseNPCs();
	ReleaseCorpses();
}

//////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////
void CPlayerOtherMgr::Tick(const __Vector3& vPosPlayer)
{
	for (auto it = m_ItemBoxes.begin(); it != m_ItemBoxes.end();)
	{
		it->fTimeLeft -= s_fSecPerFrm;
		if (it->fTimeLeft <= 0.0f)
			it = m_ItemBoxes.erase(it);
		else
			++it;
	}

	// 자동 캐릭터 LOD 조절..
	int iLOD      = 0;
	int iLODTotal = 0;

	it_UPC it = m_UPCs.begin(), itEnd = m_UPCs.end();
	CPlayerNPC* pNPC = nullptr;
	for (; it != itEnd;)
	{
		pNPC = it->second;

		pNPC->Tick();
		iLOD = pNPC->LODLevel();
		if (iLOD >= 0 && iLOD < MAX_CHR_LOD)
			iLODTotal += MAX_CHR_LOD - iLOD; // 자동 LOD 계산할때 필요한 값..

		float fDist = pNPC->Distance(vPosPlayer);
		if (fDist < SOUND_RANGE_TO_SET)
			pNPC->SetSoundAndInitFont(); // SOUND_RANGE 안에 있으면.
		else if (fDist > SOUND_RANGE_TO_RELEASE)
			pNPC->ReleaseSoundAndFont();
		it++;
	}

	it_NPC it2 = m_NPCs.begin(), itEnd2 = m_NPCs.end();
	for (; it2 != itEnd2;)
	{
		pNPC = it2->second;

		pNPC->Tick();
		iLOD = pNPC->LODLevel();
		if (iLOD >= 0 && iLOD < MAX_CHR_LOD)
			iLODTotal += MAX_CHR_LOD - iLOD; // 자동 LOD 계산할때 필요한 값..

		if (PSA_DEATH == pNPC->State())
		{
			it2 = m_NPCs.erase(it2);
			this->CorpseAdd(pNPC);
		}
		else if (pNPC->m_InfoBase.eNation == NATION_KARUS || pNPC->m_InfoBase.eNation == NATION_ELMORAD)
		{
			// TODO(srmeier): in 1299 the NPCs seem to have their own distance parameters
			// keeping them the same for now but will probably want to look into this

			// NOTE(srmeier): CPlayerBase::Tick() places a limit to the distance for which the names
			// get displayed

			float fDist = pNPC->Distance(vPosPlayer);
			if (fDist < SOUND_RANGE_TO_SET)
				pNPC->SetSoundAndInitFont(D3DFONT_BOLD); // SOUND_RANGE 안에 있으면.
			else if (fDist > SOUND_RANGE_TO_RELEASE)
				pNPC->ReleaseSoundAndFont();
			it2++;
		}
		else
		{
			float fDist = pNPC->Distance(vPosPlayer);
			if (fDist < SOUND_RANGE_TO_SET)
				pNPC->SetSoundAndInitFont(D3DFONT_BOLD); // SOUND_RANGE 안에 있으면.
			else if (fDist > SOUND_RANGE_TO_RELEASE)
				pNPC->ReleaseSoundAndFont();
			it2++;
		}
	}

	// 죽은놈 처리..
	CPlayerBase* pCorpse = nullptr;
	it_NPC it3 = m_Corpses.begin(), itEnd3 = m_Corpses.end();
	for (; it3 != itEnd3;)
	{
		pCorpse = it3->second;
		pCorpse->ReleaseSoundAndFont();

		pCorpse->Tick();
		iLOD = pCorpse->LODLevel();
		if (iLOD >= 0 && iLOD < MAX_CHR_LOD)
			iLODTotal += MAX_CHR_LOD - iLOD;                  // 자동 LOD 계산할때 필요한 값..

		if (pCorpse->m_fTimeAfterDeath >= TIME_CORPSE_REMAIN) // 죽은지 일정한 시간이 지나면..
		{
			delete pCorpse;
			it3 = m_Corpses.erase(it3);                       // 죽은놈 지우고..
		}
		else
		{
			it3++;
		}
	}

	// 자동 캐릭터 LOD 조절..
	int iLODDelta = 0;
	if (iLODTotal >= 100)
		iLODDelta = 3;
	else if (iLODTotal >= 60)
		iLODDelta = 2;
	else if (iLODTotal >= 30)
		iLODDelta = 1;
	CN3Chr::LODDeltaSet(iLODDelta);
}

void CPlayerOtherMgr::Render(float fSunAngle)
{
	//	CPlayerOther*	pUPC = nullptr;
	//	it_UPC it = m_UPCs.begin(), itEnd = m_UPCs.end();
	//	for(; it != itEnd; it++)
	//	{
	//		pUPC = it->second;
	//
	//		if(pUPC->m_InfoBase.iAuthority == AUTHORITY_MANAGER)
	//			continue;//this_authority
	//
	//		pUPC->Render(true, fSunAngle);
	//	}

	// 카메라 거리순으로 정렬
	int iUPCSize = static_cast<int>(m_UPCs.size());
	if (iUPCSize > 0)
	{
		std::vector<CPlayerOther*> UPCs;
		UPCs.reserve(iUPCSize);

		for (auto& [_, pUPC] : m_UPCs)
			UPCs.push_back(pUPC);

		qsort(&UPCs[0], UPCs.size(), sizeof(CPlayerOther*), SortByCameraDistance);

		for (int i = iUPCSize - 1; i >= 0; i--)
		{
			if (!UPCs[i]->m_bVisible)
				continue;
			/*
			if(UPCs[i]->m_InfoBase.iAuthority == AUTHORITY_MANAGER)
				continue;//this_authority
			*/

			UPCs[i]->Render(fSunAngle);
		}
	}

	//	CPlayerNPC* pNPC = nullptr;
	//	it_NPC it2 = m_NPCs.begin(), itEnd2 = m_NPCs.end();
	//	for(; it2 != itEnd2; it2++)
	//	{
	//		pNPC = it2->second;
	//
	//		pNPC->Render(true, fSunAngle);
	//	}
	// 카메라 거리순으로 정렬
	int iNPCSize = static_cast<int>(m_NPCs.size());
	if (iNPCSize > 0)
	{
		std::vector<CPlayerNPC*> NPCs;
		NPCs.reserve(iNPCSize);

		for (auto& [_, pNpc] : m_NPCs)
			NPCs.push_back(pNpc);

		qsort(&NPCs[0], NPCs.size(), sizeof(CPlayerNPC*), SortByCameraDistance);

		for (int i = iNPCSize - 1; i >= 0; i--)
			NPCs[i]->Render(fSunAngle);
	}

	// 죽은놈도 렌더링..
	//	CPlayerBase* pCorpse = nullptr;
	//	it_NPC it3 = m_Corpses.begin(), itEnd3 = m_Corpses.end();
	//	for(; it3 != itEnd3; it3++)
	//	{
	//		pCorpse = it3->second;
	//		pCorpse->Render(false, fSunAngle);
	//	}
	// 카메라 거리순으로 정렬
	int iCorpseSize = static_cast<int>(m_Corpses.size());
	if (iCorpseSize > 0)
	{
		std::vector<CPlayerNPC*> Corpses;
		Corpses.reserve(iCorpseSize);

		for (auto& [_, pCorpse] : m_Corpses)
			Corpses.push_back(pCorpse);

		qsort(&Corpses[0], iCorpseSize, sizeof(CPlayerNPC*), SortByCameraDistance);

		for (int i = iCorpseSize - 1; i >= 0; i--)
		{
			Corpses[i]->m_InfoBase.bRenderID = false;
			Corpses[i]->Render(fSunAngle);
		}

	}

	RenderItemBoxes();
}

void CPlayerOtherMgr::RenderItemBoxes()
{
	// Myko: pazari acik oyuncularin onune tezgah olarak ayni kutu modeli (biraz buyuk) konur.
	static std::vector<std::pair<__Vector3, float>> s_Tezgahlar;
	s_Tezgahlar.clear();
	if (CGameProcedure::s_pProcMain != nullptr && CGameProcedure::s_pProcMain->m_pMykoPazar != nullptr)
		CGameProcedure::s_pProcMain->m_pMykoPazar->TezgahKonumlari(s_Tezgahlar);

	if (m_ItemBoxes.empty() && s_Tezgahlar.empty())
		return;

	// Myko: oyuncunun yaptigi tezgah modeli (Misc\\myko_tezgah.obj) varsa tezgah olarak o cizilir
	if (!s_Tezgahlar.empty())
	{
		MykoTezgahYukle();
		if (Tezgah().bVar)
		{
			for (const auto& [vPos, fYaw] : s_Tezgahlar)
			{
				const __Vector3 vDir(std::sin(fYaw), 0, std::cos(fYaw));
				MykoTezgahCiz(vPos - vDir * 0.9f, fYaw);
			}
			s_Tezgahlar.clear();
			if (m_ItemBoxes.empty())
				return;
		}
	}

	if (!m_bItemBoxLoadTried)
	{
		m_bItemBoxLoadTried = true;
		m_pItemBox          = new CN3Shape();
		if (!m_pItemBox->LoadFromFile("Misc\\itembox.n3shape"))
		{
			CLogWriter::Write("CPlayerOtherMgr::RenderItemBoxes - Misc\\itembox.n3shape could not be loaded");
			delete m_pItemBox;
			m_pItemBox = nullptr;
		}
	}

	if (m_pItemBox == nullptr)
		return;

	m_pItemBox->ScaleSet(ITEMBOX_SCALE, ITEMBOX_SCALE, ITEMBOX_SCALE);
	for (const __MykoItemBox& box : m_ItemBoxes)
	{
		m_pItemBox->PosSet(box.vPos);
		m_pItemBox->Tick();
		m_pItemBox->Render();
	}

	if (!s_Tezgahlar.empty())
	{
		const float fTezgah = ITEMBOX_SCALE * 1.6f;
		m_pItemBox->ScaleSet(fTezgah, fTezgah, fTezgah);
		for (const auto& [vPos, fYaw] : s_Tezgahlar)
		{
			__Quaternion qRot;
			qRot.RotationYawPitchRoll(fYaw, 0, 0);
			m_pItemBox->RotSet(qRot);
			m_pItemBox->PosSet(vPos);
			m_pItemBox->Tick();
			m_pItemBox->Render();
		}
		__Quaternion qSifir;
		qSifir.RotationYawPitchRoll(0, 0, 0);
		m_pItemBox->RotSet(qSifir);
	}
}

void CPlayerOtherMgr::ItemBoxAdd(int iBundleID, const __Vector3& vPos)
{
	if (iBundleID <= 0)
		return;

	for (__MykoItemBox& box : m_ItemBoxes)
	{
		if (box.iBundleID == iBundleID)
		{
			box.vPos      = vPos;
			box.fTimeLeft = ITEMBOX_LIFE_SEC;
			return;
		}
	}

	m_ItemBoxes.push_back({ iBundleID, vPos, ITEMBOX_LIFE_SEC });
}

void CPlayerOtherMgr::ItemBoxRemove(int iBundleID)
{
	for (auto it = m_ItemBoxes.begin(); it != m_ItemBoxes.end(); ++it)
	{
		if (it->iBundleID == iBundleID)
		{
			m_ItemBoxes.erase(it);
			break;
		}
	}

	// Myko: kutu bitti -> o mobun olusu de hemen kaybolsun.
	auto removeCorpse = [iBundleID](CPlayerNPC* pNPC)
	{
		if (pNPC == nullptr || pNPC->m_iDroppedItemID != iBundleID || !pNPC->IsDead())
			return;

		pNPC->m_iDroppedItemID  = 0;
		pNPC->m_fTimeAfterDeath = TIME_CORPSE_REMAIN; // bir sonraki Tick'te silinir
	};

	for (auto& [_, pCorpse] : m_Corpses)
		removeCorpse(pCorpse);

	for (auto& [_, pNPC] : m_NPCs)
		removeCorpse(pNPC);
}

bool CPlayerOtherMgr::ItemBoxGet(int iBundleID, __Vector3* pvPos) const
{
	for (const __MykoItemBox& box : m_ItemBoxes)
	{
		if (box.iBundleID == iBundleID)
		{
			if (pvPos != nullptr)
				*pvPos = box.vPos;
			return true;
		}
	}

	return false;
}

int CPlayerOtherMgr::ItemBoxPick(int ixScreen, int iyScreen, __Vector3* pvPos)
{
	if (m_ItemBoxes.empty())
		return -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);
	vDir.Normalize();

	// Kutuyu kure gibi dusun: isin kutunun ortasina yeterince yakin geciyorsa tiklanmistir.
	const float fRadius = 0.45f * ITEMBOX_SCALE;
	int iBest           = -1;
	float fBestT        = FLT_MAX;
	for (const __MykoItemBox& box : m_ItemBoxes)
	{
		__Vector3 vCenter  = box.vPos;
		vCenter.y         += fRadius * 0.6f;
		__Vector3 vToBox   = vCenter - vPos;
		float t            = vToBox.Dot(vDir);
		if (t < 0.0f)
			continue;
		__Vector3 vClosest = vPos + vDir * t;
		if ((vClosest - vCenter).Magnitude() > fRadius)
			continue;
		if (t < fBestT)
		{
			fBestT = t;
			iBest  = box.iBundleID;
			if (pvPos != nullptr)
				*pvPos = box.vPos;
		}
	}

	return iBest;
}

CPlayerNPC* CPlayerOtherMgr::NPCGetByPos(const __Vector3& vPos)
{
	CPlayerNPC* pNPC = nullptr;
	it_NPC it = m_NPCs.begin(), itEnd = m_NPCs.end();
	for (; it != itEnd; it++)
	{
		pNPC = it->second;

		if (pNPC)
		{
			if (pNPC->m_vPosFromServer.x == vPos.x && pNPC->m_vPosFromServer.z == vPos.z)
				return pNPC;
		}
	}

	return nullptr;
}

CPlayerNPC* CPlayerOtherMgr::Pick(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	CPlayerNPC* pNPC = this->PickNPC(ixScreen, iyScreen, iIDResult, pvPick);
	if (pNPC)
		return pNPC;

	CPlayerOther* pUPC = this->PickUPC(ixScreen, iyScreen, iIDResult, pvPick);
	if (pUPC)
		return pUPC;

	return nullptr;
}

CPlayerOther* CPlayerOtherMgr::PickUPC(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	iIDResult = -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	if (!m_UPCs.empty())
	{
		// 카메라 거리순으로 정렬
		std::vector<CPlayerOther*> UPCs;
		UPCs.reserve(m_UPCs.size());

		for (auto& [_, pUPC] : m_UPCs)
			UPCs.push_back(pUPC);

		qsort(&UPCs[0], UPCs.size(), sizeof(CPlayerOther*), SortByCameraDistance);

		for (CPlayerOther* pUPC : UPCs)
		{
			// Level Of Detail 이 없는건 지나간다.
			if (pUPC->LODLevel() < 0 || pUPC->LODLevel() >= MAX_CHR_LOD || !pUPC->m_bVisible) // Myko: gizli oyuncu secilmez
				continue;

			CN3VMesh* pvMesh = pUPC->m_Chr.CollisionMesh();
			if (nullptr != pvMesh && pvMesh->Pick(pUPC->m_Chr.m_Matrix, vPos, vDir, pvPick))
			{
				iIDResult = pUPC->IDNumber();
				return pUPC;
			}
		}
	}

	return nullptr;
}

CPlayerNPC* CPlayerOtherMgr::PickNPC(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	iIDResult = -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	if (!m_NPCs.empty())
	{
		// 카메라 거리순으로 정렬
		std::vector<CPlayerNPC*> NPCs;
		NPCs.reserve(m_NPCs.size());

		for (auto& [_, pNPC] : m_NPCs)
			NPCs.push_back(pNPC);

		qsort(&NPCs[0], NPCs.size(), sizeof(CPlayerNPC*), SortByCameraDistance);

		for (auto itr = NPCs.begin(); itr != NPCs.end(); ++itr)
		{
			auto pNPC = *itr;
			if (pNPC->LODLevel() < 0 || pNPC->LODLevel() >= MAX_CHR_LOD || !pNPC->m_bVisible) // Myko: gizli oyuncu secilmez
				continue; // Level Of Detail 이 없는건 지나간다.

			CN3VMesh* pvMesh = nullptr;
			__Matrix44* pMtx = nullptr;
			if (pNPC->m_pShapeExtraRef && pNPC->m_pShapeExtraRef->m_bVisible)
			{
				pvMesh = pNPC->m_pShapeExtraRef->CollisionMesh();
				pMtx   = &(pNPC->m_pShapeExtraRef->m_Matrix);
			}
			if (nullptr == pvMesh)
			{
				pvMesh = pNPC->m_Chr.CollisionMesh();
				pMtx   = &(pNPC->m_Chr.m_Matrix);
			}

			if (nullptr == pvMesh)
				continue;

			bool bPick = pvMesh->Pick(*pMtx, vPos, vDir, pvPick);
			if (bPick)
			{
				iIDResult = pNPC->IDNumber();
				return pNPC;
			}
		}
	}

	return nullptr;
}

CPlayerNPC* CPlayerOtherMgr::PickCorpse(int ixScreen, int iyScreen, int& iIDResult)
{
	iIDResult = -1;
	if (m_Corpses.empty())
		return nullptr;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	// 카메라 거리순으로 정렬
	std::vector<CPlayerNPC*> Corpses;
	Corpses.reserve(m_Corpses.size());

	for (auto& [_, pCorpse] : m_Corpses)
		Corpses.push_back(pCorpse);

	qsort(&Corpses[0], m_Corpses.size(), sizeof(CPlayerNPC*), SortByCameraDistance);

	for (CPlayerNPC* pCorpse : Corpses)
	{
		// Level Of Detail 이 없는건 지나간다.
		if (pCorpse->LODLevel() < 0 || pCorpse->LODLevel() >= MAX_CHR_LOD)
			continue;

		CN3VMesh* pvMesh = pCorpse->m_Chr.CollisionMesh();
		if (pvMesh != nullptr && pvMesh->Pick(pCorpse->m_Chr.m_Matrix, vPos, vDir))
		{
			iIDResult = pCorpse->IDNumber();
			return pCorpse;
		}
	}

	return nullptr;
}

bool CPlayerOtherMgr::IsValidCharacter(CPlayerBase* pCharacter)
{
	CPlayerOther* pUPC = nullptr;
	it_UPC it = m_UPCs.begin(), itEnd = m_UPCs.end();
	for (; it != itEnd; it++)
	{
		pUPC = it->second;
		if (pCharacter == pUPC)
			return true;
	}

	CPlayerNPC* pNPC = nullptr;
	it_NPC it2 = m_NPCs.begin(), itEnd2 = m_NPCs.end();
	for (; it2 != itEnd2; it2++)
	{
		pNPC = it2->second;
		if (pCharacter == pNPC)
			return true;
	}

	CPlayerBase* pCorpse = nullptr;
	it_NPC it3 = m_Corpses.begin(), itEnd3 = m_Corpses.end();
	for (; it3 != itEnd3; it3++)
	{
		pCorpse = it3->second;
		if (pCharacter == pCorpse)
			return true;
	}

	return false;
}

void CPlayerOtherMgr::CorpseRemove(CPlayerNPC* pCorpse, bool bRemoveImmediately)
{
	if (nullptr == pCorpse)
		return;
	if (pCorpse->m_fTimeAfterDeath >= TIME_CORPSE_REMAIN - TIME_CORPSE_REMOVE)
		return;

	if (bRemoveImmediately)
		pCorpse->m_fTimeAfterDeath = TIME_CORPSE_REMAIN;                      // 죽은 시간을 늘려서 바로 없애준다..
	else
		pCorpse->m_fTimeAfterDeath = TIME_CORPSE_REMAIN - TIME_CORPSE_REMOVE; // 자 이제 없어질 시간이다.. 나머지는 Tick 에서 한다..
}

void CPlayerOtherMgr::CorpseAdd(CPlayerNPC* pNPC)
{
	if (nullptr == pNPC)
		return;
	std::pair<it_NPC, bool> result = m_Corpses.insert(val_NPC(pNPC->IDNumber(), pNPC));
	if (false == result.second)      // 중복되었으면..
	{
		delete result.first->second; // 전의걸 지워주고..
		result.first->second = pNPC; // 새로 포인터 넣는다...
	}
}

CPlayerNPC* CPlayerOtherMgr::CorpseGetNearstNPC(
	bool bMustHaveItem, e_Nation eNation, const __Vector3& vPosPlayer) // 가장 가까운 적 시체 가져오기..
{
	CPlayerNPC* pTarget = nullptr;
	float fDistMin = FLT_MAX, fDistTmp = 0;

	it_NPC it2 = m_NPCs.begin(), itEnd2 = m_NPCs.end();
	for (; it2 != itEnd2; it2++)
	{
		CPlayerNPC* pNPC = it2->second;
		if (eNation == pNPC->m_InfoBase.eNation)
			continue;
		if (bMustHaveItem && pNPC->m_iDroppedItemID <= 0)
			continue;

		fDistTmp = pNPC->Distance(vPosPlayer);
		if (fDistTmp < fDistMin)
		{
			pTarget  = pNPC;
			fDistMin = fDistTmp;
		}
	}

	return pTarget;
}

void CPlayerOtherMgr::MoveToCorpsesForcely(CPlayerNPC* pNPC, bool bErase)
{
	if (nullptr == pNPC)
		return;

	int iID = pNPC->IDNumber();
	pNPC->Action(PSA_DEATH, false, nullptr, true);            // 강제로 죽인다..
	if (bErase)
		pNPC->m_fTimeAfterDeath = TIME_CORPSE_REMAIN - 10.0f; // 죽은 시간을 세팅...
	else
		pNPC->m_fTimeAfterDeath = 0.1f;

	it_UPC it = m_UPCs.find(iID);  // User를 찾아보고...
	if (it != m_UPCs.end())
	{
		if (bErase)                //삭제일때는 시체로 만든다
		{                          //중복으로 인해서 캐릭터를 시체로 만든다.
			CPlayerOther* pUPC = it->second;
			this->CorpseAdd(pUPC); // 시체로 만들고..
			m_UPCs.erase(it);      // 맵에서 지운다.
		}

								   //		CPlayerOther* pUPC = it->second;
		//		this->CorpseAdd(pUPC); // 시체로 만들고..
		//		m_UPCs.erase(it); // 맵에서 지운다.
	}
	else
	{
		it_NPC it2 = m_NPCs.find(iID);
		if (it2 != m_NPCs.end())
		{
			CPlayerNPC* pNPC = it2->second;
			this->CorpseAdd(pNPC); // 시체로 만들고..
			m_NPCs.erase(it2);     // 맵에서 지운다.
		}
	}
}

CPlayerNPC* CPlayerOtherMgr::CharacterGetByNearestEnemy(const __Vector3& vPosPlayer) // 가장 가까운 적 가져오기..
{
	CPlayerNPC* pTarget = nullptr;
	float fDistMin = FLT_MAX, fDistTmp = 0;

	it_UPC it = m_UPCs.begin(), itEnd = m_UPCs.end();
	CPlayerNPC* pNPC = nullptr;
	for (; it != itEnd; it++)
	{
		pNPC = it->second;
		if (!s_pPlayer->IsHostileTarget(pNPC) || !pNPC->m_bVisible) // Myko: gizli oyuncu secilmez
			continue;

		// Myko: olmekte olan (cani 0, olum animasyonu suren) hedefleri Z ile secme.
		if (pNPC->IsDead() || (pNPC->m_InfoBase.iHPMax > 0 && pNPC->m_InfoBase.iHP <= 0))
			continue;

		fDistTmp = pNPC->Distance(vPosPlayer);
		if (fDistTmp < fDistMin)
		{
			pTarget  = pNPC;
			fDistMin = fDistTmp;
		}
	}

	it_NPC it2 = m_NPCs.begin(), itEnd2 = m_NPCs.end();
	for (; it2 != itEnd2; it2++)
	{
		pNPC = it2->second;
		if (!s_pPlayer->IsHostileTarget(pNPC))
			continue;

		// Myko: olmekte olan (cani 0, olum animasyonu suren) hedefleri Z ile secme.
		if (pNPC->IsDead() || (pNPC->m_InfoBase.iHPMax > 0 && pNPC->m_InfoBase.iHP <= 0))
			continue;

		fDistTmp = pNPC->Distance(vPosPlayer);
		if (fDistTmp < fDistMin)
		{
			pTarget  = pNPC;
			fDistMin = fDistTmp;
		}
	}

	return pTarget;
}

bool CPlayerOtherMgr::CharacterDelete(int iID) // User, NPC 안 가리고 지운다..
{
	it_UPC it = m_UPCs.find(iID);              // User를 찾아보고...
	if (it != m_UPCs.end())
	{
		CPlayerOther* pUPC = it->second;
		delete pUPC;
		m_UPCs.erase(it); // 맵에서 지운다.
		return true;
	}

	it_NPC it2 = m_NPCs.find(iID);
	if (it2 != m_NPCs.end())
	{
		CPlayerNPC* pNPC = it2->second;
		delete pNPC;
		m_NPCs.erase(it2); // 맵에서 지운다.
		return true;
	}

	return false;
}

CPlayerNPC* CPlayerOtherMgr::CharacterGetByNearestNPC(const __Vector3& vPosPlayer)
{
	CPlayerNPC* pTarget          = nullptr;

	const float fMaxViewDistance = static_cast<float>(s_Options.iViewDist);
	float fDistMin               = FLT_MAX;

	for (const auto& [_, pNPC] : m_NPCs)
	{
		float fDist = pNPC->Distance(vPosPlayer);

		// filter out NPCs that are further away than max view distance
		if (fDist > fMaxViewDistance)
			continue;

		if (fDist < fDistMin)
		{
			fDistMin = fDist;
			pTarget  = pNPC;
		}
	}

	return pTarget;
}

int CPlayerOtherMgr::SortByCameraDistance(const void* pArg1, const void* pArg2)
{
	CPlayerBase* pPlayer1 = *((CPlayerBase**) pArg1);
	CPlayerBase* pPlayer2 = *((CPlayerBase**) pArg2);

	float fDist1 = 0.0f, fDist2 = 0.0f;

	if (pPlayer1)
		fDist1 = (CN3Base::s_CameraData.vEye - pPlayer1->Position()).Magnitude();
	if (pPlayer2)
		fDist2 = (CN3Base::s_CameraData.vEye - pPlayer2->Position()).Magnitude();

	if (fDist1 < fDist2)
		return -1; // 가까우면 true;
	else if (fDist1 > fDist2)
		return 1;
	else
		return 0;
}

void CPlayerOtherMgr::CorpseAdd(int iID)
{
	it_UPC it = m_UPCs.find(iID); // User를 찾아보고...
	if (it != m_UPCs.end())
	{
		CPlayerOther* pUPC = it->second;

		pUPC->Action(PSA_DEATH, false, nullptr, true);        // 강제로 죽인다..
		pUPC->m_fTimeAfterDeath = TIME_CORPSE_REMAIN - 10.0f; // 죽은 시간을 세팅...

		this->CorpseAdd(pUPC);                                // 시체로 만들고..
		m_UPCs.erase(it);                                     // 맵에서 지운다.
	}
}

CPlayerNPC* CPlayerOtherMgr::PickAllPrecisely(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	iIDResult = -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	CPlayerNPC* pNPC = nullptr; // NPC라기 보다는 캐릭터 포인터

	// 카메라 거리순으로 정렬
	std::vector<CPlayerNPC*> NPCs;
	std::vector<CPlayerNPC*> NUPCBufs;
	if (m_NPCs.empty() && m_UPCs.empty())
		return nullptr;

	NPCs.reserve(m_NPCs.size() + m_UPCs.size());

	for (auto& [_, pNPC] : m_NPCs)
		NPCs.push_back(pNPC);

	for (auto& [_, pUPC] : m_UPCs)
		NPCs.push_back(pUPC);

	qsort(&NPCs[0], NPCs.size(), sizeof(CPlayerNPC*), SortByCameraDistance);

	for (CPlayerNPC* pNPC : NPCs)
	{
		if (pNPC == nullptr)
			continue;

		// Level Of Detail 이 없는건 지나간다.
		if (pNPC->LODLevel() < 0 || pNPC->LODLevel() >= MAX_CHR_LOD || !pNPC->m_bVisible) // Myko: gizli oyuncu secilmez
			continue;

		CN3VMesh* pvMesh = nullptr;
		__Matrix44* pMtx = nullptr;
		if (pNPC->m_pShapeExtraRef && pNPC->m_pShapeExtraRef->m_bVisible)
		{
			pvMesh = pNPC->m_pShapeExtraRef->CollisionMesh();
			pMtx   = &(pNPC->m_pShapeExtraRef->m_Matrix);
			if (nullptr == pvMesh)
			{
				pvMesh = pNPC->m_Chr.CollisionMesh();
				pMtx   = &(pNPC->m_Chr.m_Matrix);
			}

			if (nullptr == pvMesh)
				continue;
			bool bPick = pvMesh->Pick(*pMtx, vPos, vDir, pvPick);
			if (bPick)
			{
				NUPCBufs.push_back(pNPC);
			}
			continue;
		}
		else
		{
			pvMesh = pNPC->m_Chr.CollisionMesh();
			pMtx   = &(pNPC->m_Chr.m_Matrix);

			if (nullptr == pvMesh)
				continue;
			bool bPick = pvMesh->Pick(*pMtx, vPos, vDir, pvPick);
			if (bPick)
			{
				NUPCBufs.push_back(pNPC);
			}
			continue;
		}
	}

	////////////////////////////////////////////////////////////////////////////
	//	NPC와 UPC를 따로 충돌체크를 하게 되면 UPC가 나와 가까이 있어도
	//	뒤에 있는 NPC를 먼저 찾아내기 때문에 UPC와 NPC를 동시에 카메라에 정렬하여
	//	충돌 체크를 해줘야 정확한 캐릭터를 찾아 낼수가 있다.
	////////////////////////////////////////////////////////////////////////////

	if (NUPCBufs.size() == 1)
	{
		pNPC = NUPCBufs[0];
		if (pNPC)
		{
			iIDResult = pNPC->IDNumber();
			return pNPC;
		}
	}

	for (auto itr = NUPCBufs.begin(); itr != NUPCBufs.end(); ++itr)
	{
		pNPC = *itr;
		if (pNPC->LODLevel() < 0 || pNPC->LODLevel() >= MAX_CHR_LOD || !pNPC->m_bVisible) // Myko: gizli oyuncu secilmez
			continue; // Level Of Detail 이 없는건 지나간다.

		if (pNPC->m_pShapeExtraRef != nullptr && pNPC->m_pShapeExtraRef->m_bVisible)
		{
			iIDResult = pNPC->IDNumber();
			return pNPC;
		}

		if (pNPC->m_Chr.CheckCollisionPrecisely(ixScreen, iyScreen, pvPick) != -1)
		{
			iIDResult = pNPC->IDNumber();
			return pNPC;
		}
	}

	return nullptr;
}

CPlayerNPC* CPlayerOtherMgr::PickNPCPrecisely(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	iIDResult = -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	if (!m_NPCs.empty())
	{
		// 카메라 거리순으로 정렬
		std::vector<CPlayerNPC*> NPCs;
		NPCs.reserve(m_NPCs.size());

		for (auto& [_, pNPC] : m_NPCs)
			NPCs.push_back(pNPC);

		qsort(&NPCs[0], NPCs.size(), sizeof(CPlayerNPC*), SortByCameraDistance);

		// NPC 를 먼저 찍어본다...
		for (CPlayerNPC* pNPC : NPCs)
		{
			// Level Of Detail 이 없는건 지나간다.
			if (pNPC->LODLevel() < 0 || pNPC->LODLevel() >= MAX_CHR_LOD || !pNPC->m_bVisible) // Myko: gizli oyuncu secilmez
				continue;

			CN3VMesh* pvMesh = nullptr;
			__Matrix44* pMtx = nullptr;
			if (pNPC->m_pShapeExtraRef && pNPC->m_pShapeExtraRef->m_bVisible)
			{
				pvMesh = pNPC->m_pShapeExtraRef->CollisionMesh();
				pMtx   = &(pNPC->m_pShapeExtraRef->m_Matrix);
				if (nullptr == pvMesh)
				{
					pvMesh = pNPC->m_Chr.CollisionMesh();
					pMtx   = &(pNPC->m_Chr.m_Matrix);
				}

				if (nullptr == pvMesh)
					continue;
				bool bPick = pvMesh->Pick(*pMtx, vPos, vDir, pvPick);
				if (bPick)
				{
					iIDResult = pNPC->IDNumber();
					return pNPC;
				}
				continue;
			}

			if (pNPC->m_Chr.CheckCollisionPrecisely(ixScreen, iyScreen, pvPick) != -1)
			{
				iIDResult = pNPC->IDNumber();
				return pNPC;
			}
		}
	}

	return nullptr;
}

CPlayerOther* CPlayerOtherMgr::PickUPCPrecisely(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	iIDResult = -1;

	__Vector3 vPos, vDir;
	::_Convert2D_To_3DCoordinate(
		ixScreen, iyScreen, s_CameraData.mtxView, s_CameraData.mtxProjection, s_CameraData.vp.Width, s_CameraData.vp.Height, vPos, vDir);

	if (!m_UPCs.empty())
	{
		// 카메라 거리순으로 정렬
		std::vector<CPlayerOther*> UPCs;
		UPCs.reserve(m_UPCs.size());

		for (auto& [_, pUPC] : m_UPCs)
			UPCs.push_back(pUPC);

		qsort(&UPCs[0], UPCs.size(), sizeof(CPlayerOther*), SortByCameraDistance);

		CPlayerOther* pUPC = nullptr;
		for (auto itr = UPCs.begin(); itr != UPCs.end(); ++itr)
		{
			pUPC = *itr;
			if (pUPC->LODLevel() < 0 || pUPC->LODLevel() >= MAX_CHR_LOD || !pUPC->m_bVisible) // Myko: gizli oyuncu secilmez
				continue; // Level Of Detail 이 없는건 지나간다.

			if (pUPC->m_Chr.CheckCollisionPrecisely(ixScreen, iyScreen, pvPick) != -1)
			{
				iIDResult = pUPC->IDNumber();
				return pUPC;
			}
		}
	}

	return nullptr;
}

CPlayerNPC* CPlayerOtherMgr::PickPrecisely(int ixScreen, int iyScreen, int& iIDResult, __Vector3* pvPick)
{
	CPlayerNPC* pNPC = this->PickAllPrecisely(ixScreen, iyScreen, iIDResult, pvPick);
	if (pNPC)
		return pNPC;

	return nullptr;
}
