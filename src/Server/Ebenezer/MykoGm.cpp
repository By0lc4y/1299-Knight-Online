#include "pch.h"
#include "MykoGm.h"
#include "Define.h"
#include "EbenezerApp.h"
#include "Map.h"
#include "Npc.h"
#include "User.h"

#include <shared-server/MykoDenge.h>
#include <db-library/ConnectionManager.h>
#include <db-library/PoolConnection.h>
#include <db-library/utils.h>
#include <nanodbc/nanodbc.h>

#include <shared/DateTime.h>
#include <shared/packets.h>
#include <shared/StringUtils.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <climits>
#include <cstdint>
#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <vector>

namespace Ebenezer
{

extern bool g_serverdown_flag;

namespace MykoGm
{

namespace
{

// ---------------------------------------------------------------------------
// Ortak yardimcilar
// ---------------------------------------------------------------------------

constexpr long DB_TIMEOUT      = 10;

// Ceza turleri (MYKO_CEZA.strTur)
constexpr const char* TUR_KARAKTER = "KARAKTER"; // +ban / +unban
constexpr const char* TUR_HESAP    = "HESAP";    // +permaban / +hdban
constexpr const char* TUR_IP       = "IP";       // +permaban / +hdban / +ipban
constexpr const char* TUR_SUSTUR   = "SUSTUR";   // +mute / +unmute

struct Ceza
{
	std::string Tur;
	std::string Hedef; // kucuk harf
	int64_t Bitis = 0; // unix zamani, 0 = sonsuz
};

std::mutex s_cezaLock;
std::vector<Ceza> s_cezalar;
bool s_dbHazir = false;

std::mutex s_gorunmezLock;
std::set<std::string> s_gorunmezGm; // kucuk harf karakter adlari

bool s_havaKilit = false;

int64_t Simdi()
{
	return static_cast<int64_t>(std::time(nullptr));
}

// Turkce yerel ayardan etkilenmesin diye sadece ASCII kucuk harfe cevirir (I -> i).
std::string Kucuk(std::string_view s)
{
	std::string out(s);
	for (char& c : out)
	{
		if (c >= 'A' && c <= 'Z')
			c = static_cast<char>(c - 'A' + 'a');
	}
	return out;
}

std::string KalanYazi(int64_t saniye)
{
	if (saniye <= 0)
		return "suresiz";

	int64_t gun  = saniye / 86400;
	int64_t saat = (saniye % 86400) / 3600;
	int64_t dk   = (saniye % 3600) / 60;
	if (gun > 0)
		return fmt::format("{} gun {} saat", gun, saat);
	if (saat > 0)
		return fmt::format("{} saat {} dakika", saat, dk);
	return fmt::format("{} dakika", dk > 0 ? dk : 1);
}

void Mesaj(CUser* user, const std::string_view text)
{
	if (user != nullptr)
		user->SendGmFeedback(text);
}

// Sari sohbet satiri olarak herkese duyuru.
void HerkeseYaz(EbenezerApp* main, const std::string_view text)
{
	char sendBuffer[1024] {};
	int sendIndex = 0;
	std::string msg(text.substr(0, 500));
	SetByte(sendBuffer, WIZ_CHAT, sendIndex);
	SetByte(sendBuffer, PUBLIC_CHAT, sendIndex);
	SetByte(sendBuffer, 0, sendIndex);
	SetShort(sendBuffer, -1, sendIndex);
	SetString1(sendBuffer, "", sendIndex);
	SetString2(sendBuffer, msg, sendIndex);
	main->Send_All(sendBuffer, sendIndex);
}

bool IsLoopback(const std::string& ip)
{
	return ip.empty() || ip.rfind("127.", 0) == 0 || ip == "::1" || ip == "localhost"
		   || ip.rfind("::ffff:127.", 0) == 0;
}

// Komut satirini parcalara ayirir. "tirnakli metin" tek parca sayilir, tirnaklar atilir.
std::vector<std::string> Parcala(std::string_view text)
{
	std::vector<std::string> parts;
	std::string cur;
	bool inQuote = false, has = false;
	for (char c : text)
	{
		if (c == '"')
		{
			inQuote = !inQuote;
			has     = true;
			continue;
		}

		if (!inQuote && (c == ' ' || c == '\t' || c == '\r' || c == '\n'))
		{
			if (has)
			{
				parts.push_back(cur);
				cur.clear();
				has = false;
			}
			continue;
		}

		cur.push_back(c);
		has = true;
	}

	if (has)
		parts.push_back(cur);

	return parts;
}

bool SayiMi(const std::string& s, long long& out)
{
	if (s.empty())
		return false;

	size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
	if (i >= s.size())
		return false;

	for (size_t j = i; j < s.size(); j++)
	{
		if (s[j] < '0' || s[j] > '9')
			return false;
	}

	try
	{
		out = std::stoll(s);
	}
	catch (...)
	{
		return false;
	}

	return true;
}

bool OndalikMi(const std::string& s, float& out)
{
	if (s.empty())
		return false;

	try
	{
		size_t used = 0;
		std::string t(s);
		std::replace(t.begin(), t.end(), ',', '.');
		out = std::stof(t, &used);
		return used == t.size();
	}
	catch (...)
	{
		return false;
	}
}

std::shared_ptr<CUser> OyundakiKarakter(EbenezerApp* main, const std::string& name)
{
	if (name.empty() || name.size() > MAX_ID_SIZE)
		return nullptr;

	auto pUser = main->GetUserPtr(name.c_str(), NameType::Character);
	if (pUser == nullptr || pUser->GetState() != CONNECTION_STATE_GAMESTART)
		return nullptr;

	return pUser;
}

// ---------------------------------------------------------------------------
// Veritabani
// ---------------------------------------------------------------------------

std::shared_ptr<db::PoolConnection> Baglanti()
{
	return db::ConnectionManager::CreatePoolConnection(modelUtil::DbType::GAME, DB_TIMEOUT);
}

// Parametreli SQL calistirir. Hata olursa loglar ve false doner.
bool DbCalistir(const std::string& sql, const std::vector<std::string>& params,
	long long* affected = nullptr)
{
	try
	{
		auto conn = Baglanti();
		if (conn == nullptr)
			return false;

		nanodbc::statement stmt = conn->CreateStatement(sql);
		for (size_t i = 0; i < params.size(); i++)
			stmt.bind(static_cast<short>(i), params[i].c_str());

		nanodbc::result res = stmt.execute();
		if (affected != nullptr)
			*affected = res.affected_rows();
		return true;
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::DbCalistir");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoGm::DbCalistir: {}", ex.what());
	}

	return false;
}

// Tek sutunlu sorgu: ilk sutunun tum satirlarini dondurur.
std::vector<std::string> DbListe(const std::string& sql, const std::vector<std::string>& params)
{
	std::vector<std::string> rows;
	try
	{
		auto conn = Baglanti();
		if (conn == nullptr)
			return rows;

		nanodbc::statement stmt = conn->CreateStatement(sql);
		for (size_t i = 0; i < params.size(); i++)
			stmt.bind(static_cast<short>(i), params[i].c_str());

		nanodbc::result res = stmt.execute();
		while (res.next())
		{
			std::string v = res.get<std::string>(0, std::string());
			rtrim(v);
			if (!v.empty())
				rows.push_back(v);
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::DbListe");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoGm::DbListe: {}", ex.what());
	}

	return rows;
}

void CezaEkle(const std::string& tur, const std::string& hedef, int64_t bitis,
	const std::string& gm, const std::string& not_)
{
	std::string h = Kucuk(hedef);
	{
		std::lock_guard<std::mutex> lock(s_cezaLock);
		// ayni tur+hedef varsa yenisiyle degistir
		std::erase_if(s_cezalar, [&](const Ceza& c) { return c.Tur == tur && c.Hedef == h; });
		s_cezalar.push_back({ tur, h, bitis });
	}

	DbCalistir("DELETE FROM MYKO_CEZA WHERE strTur = ? AND strHedef = ?", { tur, h });
	DbCalistir("INSERT INTO MYKO_CEZA (strTur, strHedef, nBitis, strGm, strNot) VALUES (?, ?, "
			   "CAST(? AS bigint), ?, ?)",
		{ tur, h, std::to_string(bitis), gm, not_.substr(0, 100) });
}

bool CezaSil(const std::string& tur, const std::string& hedef)
{
	std::string h = Kucuk(hedef);
	bool vardi    = false;
	{
		std::lock_guard<std::mutex> lock(s_cezaLock);
		vardi = std::erase_if(s_cezalar, [&](const Ceza& c) { return c.Tur == tur && c.Hedef == h; })
				> 0;
	}

	DbCalistir("DELETE FROM MYKO_CEZA WHERE strTur = ? AND strHedef = ?", { tur, h });
	return vardi;
}

// Aktif ceza varsa kalan saniye (sonsuz icin -1), yoksa 0.
int64_t CezaKalan(const char* tur, std::string_view hedef)
{
	std::string h = Kucuk(hedef);
	int64_t now   = Simdi();
	std::lock_guard<std::mutex> lock(s_cezaLock);
	for (const Ceza& c : s_cezalar)
	{
		if (c.Tur != tur || c.Hedef != h)
			continue;

		if (c.Bitis == 0)
			return -1;

		if (c.Bitis > now)
			return c.Bitis - now;
	}

	return 0;
}

bool KarakterVarMi(const std::string& name)
{
	return !DbListe("SELECT strUserId FROM USERDATA WHERE strUserId = ?", { name }).empty();
}

std::string KarakterinHesabi(EbenezerApp* main, const std::string& name)
{
	if (auto pUser = OyundakiKarakter(main, name))
		return pUser->m_strAccountID;

	auto rows = DbListe("SELECT strAccountID FROM ACCOUNT_CHAR WHERE strCharID1 = ? OR strCharID2 "
						"= ? OR strCharID3 = ?",
		{ name, name, name });
	return rows.empty() ? std::string() : rows.front();
}

// Hesapta GM (Authority = 0) karakter var mi? GM'ler yanlislikla kilitlenmesin.
bool HesaptaGmVar(const std::string& account)
{
	auto rows = DbListe(
		"SELECT u.strUserId FROM USERDATA u JOIN ACCOUNT_CHAR a ON u.strUserId IN (a.strCharID1, "
		"a.strCharID2, a.strCharID3) WHERE a.strAccountID = ? AND u.Authority = 0",
		{ account });
	return !rows.empty();
}

// ---------------------------------------------------------------------------
// Komutlar
// ---------------------------------------------------------------------------

struct Ctx
{
	EbenezerApp* Main = nullptr;
	CUser* Gm         = nullptr;
	std::string Komut;
	std::vector<std::string> Args;

	size_t Say() const
	{
		return Args.size();
	}

	const std::string& Arg(size_t i) const
	{
		static const std::string bos;
		return i < Args.size() ? Args[i] : bos;
	}

	std::string GmAdi() const
	{
		return Gm != nullptr ? std::string(Gm->m_pUserData->m_id) : std::string("SUNUCU");
	}
};

// ---- Isinlanma ----------------------------------------------------------------

int BolgeKodu(const std::string& yazi)
{
	struct Ad
	{
		const char* ad;
		int zone;
	};
	static constexpr Ad Adlar[] = {
		{ "l", ZONE_KARUS },
		{ "luferson", ZONE_KARUS },
		{ "karus", ZONE_KARUS },
		{ "e", ZONE_ELMORAD },
		{ "elmorad", ZONE_ELMORAD },
		{ "el", ZONE_ELMORAD },
		{ "m", ZONE_MORADON },
		{ "moradon", ZONE_MORADON },
		{ "ke", ZONE_ESLANT_KARUS },
		{ "keslant", ZONE_ESLANT_KARUS },
		{ "ee", ZONE_ESLANT_ELMORAD },
		{ "eeslant", ZONE_ESLANT_ELMORAD },
		{ "d", ZONE_DELOS },
		{ "delos", ZONE_DELOS },
		{ "arena", ZONE_ARENA },
		{ "war", ZONE_BATTLE },
		{ "savas", ZONE_BATTLE },
		{ "snow", ZONE_SNOW_BATTLE },
		{ "cz", ZONE_FRONTIER },
		{ "colony", ZONE_FRONTIER },
		{ "ms", MYKO_ZONE_MONSTER_STONE },
		{ "monsterstone", MYKO_ZONE_MONSTER_STONE },
		{ "bdw", MYKO_ZONE_BDW },
	};

	std::string k = Kucuk(yazi);
	for (const Ad& a : Adlar)
	{
		if (k == a.ad)
			return a.zone;
	}

	long long n = 0;
	if (SayiMi(k, n) && n > 0 && n < 256)
		return static_cast<int>(n);

	return -1;
}

// Bolgede yurunebilir rastgele bir nokta: bolgedeki rastgele bir mob/NPC'nin yani.
// (Sunucudaki harita karo bilgisi guvenilir degil; moblarin durdugu yer ise kesin yurunebilir.)
bool RastgeleNokta(EbenezerApp* main, CUser* gm, int zone, float& x, float& z)
{
	std::vector<std::pair<float, float>> noktalar;
	if (main->m_bPointCheckFlag)
	{
		for (const auto& [_, pNpc] : main->m_NpcMap)
		{
			if (pNpc == nullptr || pNpc->m_sCurZone != zone || pNpc->m_NpcState != NPC_LIVE)
				continue;

			if (pNpc->m_fCurX <= 1.0f || pNpc->m_fCurZ <= 1.0f)
				continue;

			noktalar.emplace_back(pNpc->m_fCurX, pNpc->m_fCurZ);
		}
	}

	if (!noktalar.empty())
	{
		const auto& p = noktalar[myrand(0, static_cast<int>(noktalar.size()) - 1)];
		x             = p.first + static_cast<float>(myrand(-5, 5));
		z             = p.second + static_cast<float>(myrand(-5, 5));
		if (x < 1.0f)
			x = 1.0f;
		if (z < 1.0f)
			z = 1.0f;
		return true;
	}

	int16_t sx = 0, sz = 0;
	if (gm != nullptr && gm->GetStartPosition(&sx, &sz, zone))
	{
		x = static_cast<float>(sx);
		z = static_cast<float>(sz);
		return true;
	}

	C3DMap* pMap = main->GetMapByID(zone);
	if (pMap != nullptr && pMap->m_fInitX > 0.0f)
	{
		x = pMap->m_fInitX;
		z = pMap->m_fInitZ;
		return true;
	}

	return false;
}

// GM'i (ya da baska bir oyuncuyu) bolge + koordinata gonderir.
void Gonder(Ctx& c, CUser* kim, int zone, float x, float z)
{
	if (zone == kim->m_pUserData->m_bZone)
	{
		kim->Warp(x, z);
		return;
	}

	kim->ZoneChange(zone, x, z);

	if (kim->m_pUserData->m_bZone != zone)
		Mesaj(c.Gm, fmt::format("Bolge {} gecisi oyun kurallarina takildi (savas / ulus / seviye "
								"siniri). Savas aciksa karsi ulusa gecis kapali olabilir.",
						zone));
}

// +zone L            -> Luferson'da rastgele bir yer
// +zone L 100 230    -> Luferson X=100 Z=230
void CmdZone(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +zone L  ya da  +zone L 100 230  (L=Luferson, E=El Morad, "
					"M=Moradon, D=Delos, KE/EE=Eslant, MS=Monster Stone, BDW, ya da bolge numarasi)");
		return;
	}

	int zone = BolgeKodu(c.Arg(0));
	if (zone < 0 || c.Main->GetZoneIndex(zone) < 0)
	{
		Mesaj(c.Gm, fmt::format("Bu bolge sunucuda yok: {}", c.Arg(0)));
		return;
	}

	float x = 0.0f, z = 0.0f;
	if (c.Say() >= 3)
	{
		if (!OndalikMi(c.Arg(1), x) || !OndalikMi(c.Arg(2), z) || x < 0.0f || z < 0.0f)
		{
			Mesaj(c.Gm, "Koordinat sayi olmali. Ornek: +zone L 100 230");
			return;
		}

		C3DMap* pMap = c.Main->GetMapByID(zone);
		if (pMap != nullptr && !pMap->IsValidPosition(x, z))
		{
			Mesaj(c.Gm, "Bu koordinat haritanin disinda.");
			return;
		}
	}
	else if (!RastgeleNokta(c.Main, c.Gm, zone, x, z))
	{
		Mesaj(c.Gm, "Bu bolgede rastgele yer bulunamadi, koordinat yazarak dene.");
		return;
	}

	Mesaj(c.Gm, fmt::format("Isinlaniyorsun: bolge {}  X {}  Z {}", zone, (int) x, (int) z));
	Gonder(c, c.Gm, zone, x, z);
}

// +goto 100 230 -> ayni bolgede koordinata
void CmdGoto(Ctx& c)
{
	float x = 0.0f, z = 0.0f;
	if (c.Say() < 2 || !OndalikMi(c.Arg(0), x) || !OndalikMi(c.Arg(1), z))
	{
		Mesaj(c.Gm, "Kullanim: +goto X Z   (ornek: +goto 100 230)");
		return;
	}

	C3DMap* pMap = c.Main->GetMapByID(c.Gm->m_pUserData->m_bZone);
	if (x < 0.0f || z < 0.0f || (pMap != nullptr && !pMap->IsValidPosition(x, z)))
	{
		Mesaj(c.Gm, "Bu koordinat haritanin disinda.");
		return;
	}

	c.Gm->Warp(x, z);
	Mesaj(c.Gm, fmt::format("Isinlandin: X {}  Z {}", (int) x, (int) z));
}

// +tp "nick" -> oyuncunun yanina git
void CmdTp(Ctx& c)
{
	auto pUser = OyundakiKarakter(c.Main, c.Arg(0));
	if (pUser == nullptr)
	{
		Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(0)));
		return;
	}

	Gonder(c, c.Gm, pUser->m_pUserData->m_bZone, pUser->m_pUserData->m_curx,
		pUser->m_pUserData->m_curz);
	Mesaj(c.Gm, fmt::format("{} oyuncusunun yanina gidiyorsun.", pUser->m_pUserData->m_id));
}

// +summon "nick" -> oyuncuyu yanina cek
void CmdSummon(Ctx& c)
{
	auto pUser = OyundakiKarakter(c.Main, c.Arg(0));
	if (pUser == nullptr)
	{
		Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(0)));
		return;
	}

	Gonder(c, pUser.get(), c.Gm->m_pUserData->m_bZone, c.Gm->m_pUserData->m_curx,
		c.Gm->m_pUserData->m_curz);
	Mesaj(c.Gm, fmt::format("{} yanina cekildi.", pUser->m_pUserData->m_id));
	Mesaj(pUser.get(), "Bir GM seni yanina cagirdi.");
}

// ---- Mob ----------------------------------------------------------------------

// +mr 750 [adet] -> durdugun yere mob
void CmdMr(Ctx& c)
{
	long long id = 0, adet = 1;
	if (c.Say() < 1 || !SayiMi(c.Arg(0), id) || id <= 0 || id > 32767)
	{
		Mesaj(c.Gm, "Kullanim: +mr MOBKODU [adet]   (ornek: +mr 750  ya da  +mr 750 5)");
		return;
	}

	if (c.Say() >= 2 && (!SayiMi(c.Arg(1), adet) || adet < 1))
		adet = 1;
	if (adet > 20)
		adet = 20;

	char sendBuffer[64] {};
	int sendIndex = 0;
	SetByte(sendBuffer, AG_MYKO_SUMMON, sendIndex);
	SetShort(sendBuffer, c.Gm->GetSocketID(), sendIndex);
	SetShort(sendBuffer, static_cast<int16_t>(id), sendIndex);
	SetShort(sendBuffer, c.Gm->m_pUserData->m_bZone, sendIndex);
	SetFloat(sendBuffer, c.Gm->m_pUserData->m_curx, sendIndex);
	SetFloat(sendBuffer, c.Gm->m_pUserData->m_curz, sendIndex);
	SetByte(sendBuffer, static_cast<uint8_t>(adet), sendIndex);
	c.Main->Send_AIServer(c.Gm->m_pUserData->m_bZone, sendBuffer, sendIndex);

	Mesaj(c.Gm, fmt::format("Mob istendi: {} x{} (AI sunucusundan cevap bekleniyor)", id, adet));
}

CNpc* EnYakinMob(EbenezerApp* main, CUser* gm, float maxMesafe)
{
	if (!main->m_bPointCheckFlag)
		return nullptr;

	CNpc* best    = nullptr;
	float bestMes = maxMesafe * maxMesafe;
	for (const auto& [_, pNpc] : main->m_NpcMap)
	{
		if (pNpc == nullptr || pNpc->m_sCurZone != gm->m_pUserData->m_bZone)
			continue;

		if (pNpc->m_NpcState != NPC_LIVE || pNpc->m_tNpcType != NPCTYPE_MONSTER)
			continue;

		float dx = pNpc->m_fCurX - gm->m_pUserData->m_curx;
		float dz = pNpc->m_fCurZ - gm->m_pUserData->m_curz;
		float d  = dx * dx + dz * dz;
		if (d < bestMes)
		{
			bestMes = d;
			best    = pNpc;
		}
	}

	return best;
}

// +death 5 -> en yakin mobun drop listesinden 5 kez zar atilir, cikanlar cantana
void CmdDeath(Ctx& c)
{
	long long adet = 1;
	if (c.Say() >= 1 && (!SayiMi(c.Arg(0), adet) || adet < 1))
	{
		Mesaj(c.Gm, "Kullanim: +death SAYI   (en yakindaki mobun dropundan SAYI kez)");
		return;
	}

	if (adet > 100)
		adet = 100;

	CNpc* pNpc = EnYakinMob(c.Main, c.Gm, 60.0f);
	if (pNpc == nullptr)
	{
		Mesaj(c.Gm, "Yakininda (60 metre) canli mob yok.");
		return;
	}

	char sendBuffer[64] {};
	int sendIndex = 0;
	SetByte(sendBuffer, AG_MYKO_DROP_ROLL, sendIndex);
	SetShort(sendBuffer, c.Gm->GetSocketID(), sendIndex);
	SetShort(sendBuffer, pNpc->m_sNid, sendIndex);
	SetShort(sendBuffer, static_cast<int16_t>(adet), sendIndex);
	c.Main->Send_AIServer(c.Gm->m_pUserData->m_bZone, sendBuffer, sendIndex);

	Mesaj(c.Gm, fmt::format("{} icin {} kez drop zari atiliyor...", pNpc->m_strName, adet));
}

// +dd 1000 -> secili mob oldurulur, dropundan 1000 kez zar atilir, cikanlar cantana
void CmdDd(Ctx& c)
{
	long long adet = 1;
	if (c.Say() >= 1 && (!SayiMi(c.Arg(0), adet) || adet < 1))
	{
		Mesaj(c.Gm, "Kullanim: +dd SAYI   (once bir mob sec; ornek +dd 1000)");
		return;
	}

	if (adet > 1000)
		adet = 1000;

	CNpc* pNpc = nullptr;
	int tid    = c.Gm->m_iMykoTargetId;
	if (tid >= NPC_BAND && c.Main->m_bPointCheckFlag)
		pNpc = c.Main->m_NpcMap.GetData(tid);

	if (pNpc == nullptr || pNpc->m_sCurZone != c.Gm->m_pUserData->m_bZone)
	{
		Mesaj(c.Gm, "Once bir mob sec (tikla ya da Z), sonra +dd SAYI yaz.");
		return;
	}

	// Myko: her mob / NPC turunde calisir (durumu "duruyor / yuruyor / saldiriyor" olanlar da canlidir).
	if (pNpc->m_NpcState == NPC_DEAD || pNpc->m_iHP <= 0)
	{
		Mesaj(c.Gm, "Secili mob zaten olu, yeniden dogmasini bekle.");
		return;
	}

	char sendBuffer[64] {};
	int sendIndex = 0;
	SetByte(sendBuffer, AG_MYKO_DROP_ROLL, sendIndex);
	SetShort(sendBuffer, c.Gm->GetSocketID(), sendIndex);
	SetShort(sendBuffer, pNpc->m_sNid, sendIndex);
	// 0x4000 biti: mobu da oldur
	SetShort(sendBuffer, static_cast<int16_t>(adet | MYKO_DROP_ROLL_KILL), sendIndex);
	c.Main->Send_AIServer(c.Gm->m_pUserData->m_bZone, sendBuffer, sendIndex);

	Mesaj(c.Gm, fmt::format("{} olduruluyor, dropundan {} kez zar atiliyor...", pNpc->m_strName, adet));
}

// ---- Savas --------------------------------------------------------------------

void CmdOpenWar(Ctx& c, bool kar)
{
	if (c.Main->m_byBattleOpen != NO_BATTLE)
	{
		Mesaj(c.Gm, "Savas zaten acik. Kapatmak icin +closewar");
		return;
	}

	if (c.Main->m_byBanishFlag != 0)
	{
		Mesaj(c.Gm, "Onceki savas hala kapaniyor, biraz bekle.");
		return;
	}

	int zone = kar ? ZONE_SNOW_BATTLE : ZONE_BATTLE;
	if (c.Main->GetZoneIndex(zone) < 0)
	{
		Mesaj(c.Gm, fmt::format("Savas haritasi (bolge {}) sunucuda yuklu degil.", zone));
		return;
	}

	c.Main->BattleZoneOpen(kar ? SNOW_BATTLEZONE_OPEN : BATTLEZONE_OPEN);
	Mesaj(c.Gm, fmt::format("{} acildi. Oyuncular kendi ulke kapisindan savas bolgesine ({}) "
							"gecebilir. GM olarak: +zone {}",
					kar ? "Kar savasi" : "Ulusal savas", zone, zone));
}

void CmdCloseWar(Ctx& c)
{
	if (c.Main->m_byBattleOpen == NO_BATTLE)
	{
		Mesaj(c.Gm, "Acik bir savas yok.");
		return;
	}

	if (c.Main->m_byBanishFlag != 0)
	{
		Mesaj(c.Gm, "Savas zaten kapaniyor.");
		return;
	}

	// Sunucunun kendi kapatma sirasi: kazanan ilani -> duyuru -> herkes ulkesine -> sifirlama.
	c.Main->m_byBanishFlag = 1;
	Mesaj(c.Gm, "Savas kapatiliyor. Kazanan ilan edilecek, birkac dakika icinde herkes ulkesine "
				"donecek.");
}

// ---- Ceza: ban / mute / kick ------------------------------------------------------

bool HedefGmMi(Ctx& c, const std::string& nick)
{
	if (Kucuk(nick) == Kucuk(c.GmAdi()))
	{
		Mesaj(c.Gm, "Kendine bunu yapamazsin.");
		return true;
	}

	if (auto pUser = OyundakiKarakter(c.Main, nick))
	{
		if (pUser->m_pUserData->m_bAuthority == AUTHORITY_MANAGER)
		{
			Mesaj(c.Gm, "Hedef bir GM. Once GM yetkisini al (+gmal).");
			return true;
		}
	}
	else if (!DbListe("SELECT strUserId FROM USERDATA WHERE strUserId = ? AND Authority = 0",
				 { nick })
				  .empty())
	{
		Mesaj(c.Gm, "Hedef bir GM karakteri. Once GM yetkisini al (+gmal).");
		return true;
	}

	return false;
}

int64_t GunleriBitiseCevir(long long gun)
{
	if (gun <= 0)
		return 0; // sonsuz

	if (gun > 36500)
		gun = 36500;

	return Simdi() + static_cast<int64_t>(gun) * 86400;
}

// +ban "nick" "gun" -> karakter banlanir (0 ya da bos = suresiz)
void CmdBan(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +ban \"nick\" \"gun\"   (gun 0 ya da bos = suresiz)");
		return;
	}

	const std::string nick = c.Arg(0);
	long long gun          = 0;
	if (c.Say() >= 2 && !SayiMi(c.Arg(1), gun))
	{
		Mesaj(c.Gm, "Gun sayi olmali. Ornek: +ban \"nick\" \"7\"");
		return;
	}

	if (HedefGmMi(c, nick))
		return;

	auto pUser = OyundakiKarakter(c.Main, nick);
	if (pUser == nullptr && !KarakterVarMi(nick))
	{
		Mesaj(c.Gm, fmt::format("Boyle bir karakter yok: {}", nick));
		return;
	}

	int64_t bitis = GunleriBitiseCevir(gun);
	CezaEkle(TUR_KARAKTER, nick, bitis, c.GmAdi(), "+ban");

	if (pUser != nullptr)
		pUser->Close();

	Mesaj(c.Gm, fmt::format("{} banlandi ({}). Kaldirmak: +unban \"{}\"", nick,
					bitis == 0 ? std::string("suresiz") : KalanYazi(bitis - Simdi()), nick));
}

// +unban "nick" -> karakter + hesap + o hesabin IP banlari kalkar
void CmdUnban(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +unban \"nick\"");
		return;
	}

	const std::string nick = c.Arg(0);
	int kalkan             = CezaSil(TUR_KARAKTER, nick) ? 1 : 0;

	std::string hesap      = KarakterinHesabi(c.Main, nick);
	if (!hesap.empty())
	{
		if (CezaSil(TUR_HESAP, hesap))
			kalkan++;

		for (const std::string& ip :
			DbListe("SELECT DISTINCT strIP FROM MYKO_GIRIS WHERE strAccountID = ?", { hesap }))
		{
			if (CezaSil(TUR_IP, ip))
				kalkan++;
		}
	}

	if (kalkan == 0)
		Mesaj(c.Gm, fmt::format("{} icin aktif ban bulunamadi.", nick));
	else
		Mesaj(c.Gm, fmt::format("{} bani kaldirildi ({} kayit). Artik girebilir.", nick, kalkan));
}

// +mute "nick" "gun"
void CmdMute(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +mute \"nick\" \"gun\"");
		return;
	}

	const std::string nick = c.Arg(0);
	long long gun          = 1;
	if (c.Say() >= 2 && (!SayiMi(c.Arg(1), gun) || gun < 1))
	{
		Mesaj(c.Gm, "Gun 1 ya da daha buyuk bir sayi olmali. Ornek: +mute \"nick\" \"1\"");
		return;
	}

	if (HedefGmMi(c, nick))
		return;

	auto pUser = OyundakiKarakter(c.Main, nick);
	if (pUser == nullptr && !KarakterVarMi(nick))
	{
		Mesaj(c.Gm, fmt::format("Boyle bir karakter yok: {}", nick));
		return;
	}

	int64_t bitis = GunleriBitiseCevir(gun);
	CezaEkle(TUR_SUSTUR, nick, bitis, c.GmAdi(), "+mute");

	if (pUser != nullptr)
		Mesaj(pUser.get(), fmt::format("Bir GM tarafindan {} gun susturuldun.", gun));

	Mesaj(c.Gm, fmt::format("{} {} gun susturuldu. Kaldirmak: +unmute \"{}\"", nick, gun, nick));
}

void CmdUnmute(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +unmute \"nick\"");
		return;
	}

	const std::string nick = c.Arg(0);
	if (!CezaSil(TUR_SUSTUR, nick))
	{
		Mesaj(c.Gm, fmt::format("{} susturulmus degil.", nick));
		return;
	}

	if (auto pUser = OyundakiKarakter(c.Main, nick))
		Mesaj(pUser.get(), "Susturman kaldirildi, tekrar yazabilirsin.");

	Mesaj(c.Gm, fmt::format("{} artik yazabilir.", nick));
}

void CmdKick(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +kick \"nick\"");
		return;
	}

	auto pUser = OyundakiKarakter(c.Main, c.Arg(0));
	if (pUser == nullptr)
	{
		Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(0)));
		return;
	}

	if (pUser.get() == c.Gm)
	{
		Mesaj(c.Gm, "Kendini atamazsin.");
		return;
	}

	std::string ad = pUser->m_pUserData->m_id;
	pUser->Close();
	Mesaj(c.Gm, fmt::format("{} oyundan atildi.", ad));
}

// Kilitlenen hesap/IP'lerdeki oyundakileri atar (GM'ler haric).
int OyundakileriAt(EbenezerApp* main, const std::set<std::string>& hesaplar,
	const std::set<std::string>& ipler)
{
	int atilan      = 0;
	int socketCount = main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto pUser = main->GetUserPtrUnchecked(i);
		if (pUser == nullptr || pUser->GetState() == CONNECTION_STATE_DISCONNECTED)
			continue;

		if (pUser->m_pUserData->m_bAuthority == AUTHORITY_MANAGER)
			continue;

		bool hit = hesaplar.contains(Kucuk(pUser->m_strAccountID))
				   || ipler.contains(Kucuk(pUser->GetRemoteIP()));
		if (!hit)
			continue;

		pUser->Close();
		++atilan;
	}

	return atilan;
}

// permaban: hesap + o hesabin girdigi tum IP'ler suresiz.
// hdban: ustune, o IP'lerden giren TUM hesaplar da suresiz.
void CmdKaliciBan(Ctx& c, bool hd)
{
	const char* ad = hd ? "+hdban" : "+permaban";
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, fmt::format("Kullanim: {} \"nick\"", ad));
		return;
	}

	const std::string nick = c.Arg(0);
	if (HedefGmMi(c, nick))
		return;

	auto pUser        = OyundakiKarakter(c.Main, nick);
	std::string hesap = KarakterinHesabi(c.Main, nick);
	if (hesap.empty())
	{
		Mesaj(c.Gm, fmt::format("Karakterin hesabi bulunamadi: {}", nick));
		return;
	}

	// Korunacaklar: GM'in kendi IP'si, oyundaki tum GM'lerin IP'leri, 127.x (ayni PC).
	std::set<std::string> korunanIp;
	korunanIp.insert(Kucuk(c.Gm->GetRemoteIP()));
	int socketCount = c.Main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto p = c.Main->GetUserPtrUnchecked(i);
		if (p != nullptr && p->m_pUserData->m_bAuthority == AUTHORITY_MANAGER)
			korunanIp.insert(Kucuk(p->GetRemoteIP()));
	}

	std::set<std::string> ipler;
	for (const std::string& ip :
		DbListe("SELECT DISTINCT strIP FROM MYKO_GIRIS WHERE strAccountID = ?", { hesap }))
		ipler.insert(Kucuk(ip));
	if (pUser != nullptr)
		ipler.insert(Kucuk(pUser->GetRemoteIP()));

	int atlanan = 0;
	for (auto it = ipler.begin(); it != ipler.end();)
	{
		if (IsLoopback(*it) || korunanIp.contains(*it))
		{
			++atlanan;
			it = ipler.erase(it);
		}
		else
		{
			++it;
		}
	}

	std::set<std::string> hesaplar;
	hesaplar.insert(Kucuk(hesap));
	if (hd)
	{
		for (const std::string& ip : ipler)
		{
			for (const std::string& h :
				DbListe("SELECT DISTINCT strAccountID FROM MYKO_GIRIS WHERE strIP = ?", { ip }))
				hesaplar.insert(Kucuk(h));
		}
	}

	int korunanHesap = 0;
	for (auto it = hesaplar.begin(); it != hesaplar.end();)
	{
		if (*it == Kucuk(c.Gm->m_strAccountID) || HesaptaGmVar(*it))
		{
			++korunanHesap;
			it = hesaplar.erase(it);
		}
		else
		{
			++it;
		}
	}

	for (const std::string& h : hesaplar)
		CezaEkle(TUR_HESAP, h, 0, c.GmAdi(), fmt::format("{} {}", ad, nick));
	for (const std::string& ip : ipler)
		CezaEkle(TUR_IP, ip, 0, c.GmAdi(), fmt::format("{} {}", ad, nick));
	CezaEkle(TUR_KARAKTER, nick, 0, c.GmAdi(), ad);

	int atilan = OyundakileriAt(c.Main, hesaplar, ipler);
	if (pUser != nullptr && pUser->GetState() != CONNECTION_STATE_DISCONNECTED)
		pUser->Close();

	Mesaj(c.Gm, fmt::format("{}: {} hesap ve {} IP suresiz kapatildi, {} kisi oyundan atildi.", ad,
					hesaplar.size(), ipler.size(), atilan));
	if (atlanan > 0)
		Mesaj(c.Gm, fmt::format("{} IP atlandi (127.0.0.1 / senin ya da bir GM'in IP'si). Ayni "
								"bilgisayarda test ediyorsan IP ban uygulanmaz, hesap ban yeter.",
						atlanan));
	if (korunanHesap > 0)
		Mesaj(c.Gm, fmt::format("{} hesap atlandi (icinde GM karakter var).", korunanHesap));
	if (hd)
		Mesaj(c.Gm, "Not: Bu sunucu bilgisayarin donanim kimligini goremez; hdban IP ve hesap "
					"uzerinden calisir. Kaldirmak: +unban \"nick\" / +ipunban IP");
}

void CmdIpBan(Ctx& c, bool kaldir)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, kaldir ? "Kullanim: +ipunban 1.2.3.4" : "Kullanim: +ipban 1.2.3.4");
		return;
	}

	const std::string ip = Kucuk(c.Arg(0));
	if (kaldir)
	{
		Mesaj(c.Gm, CezaSil(TUR_IP, ip) ? fmt::format("IP acildi: {}", ip)
										: fmt::format("Bu IP kapali degil: {}", ip));
		return;
	}

	if (IsLoopback(ip) || ip == Kucuk(c.Gm->GetRemoteIP()))
	{
		Mesaj(c.Gm, "Bu IP kapatilamaz (127.0.0.1 ya da senin IP'n).");
		return;
	}

	CezaEkle(TUR_IP, ip, 0, c.GmAdi(), "+ipban");
	int atilan = OyundakileriAt(c.Main, {}, { ip });
	Mesaj(c.Gm, fmt::format("IP suresiz kapatildi: {}  ({} kisi atildi)", ip, atilan));
}

void CmdBanList(Ctx& c)
{
	std::vector<Ceza> liste;
	{
		std::lock_guard<std::mutex> lock(s_cezaLock);
		liste = s_cezalar;
	}

	int64_t now = Simdi();
	int n       = 0;
	for (const Ceza& z : liste)
	{
		if (z.Bitis != 0 && z.Bitis <= now)
			continue;

		if (++n > 20)
			break;

		Mesaj(c.Gm, fmt::format("{} {}  ({})", z.Tur, z.Hedef,
						z.Bitis == 0 ? std::string("suresiz") : KalanYazi(z.Bitis - now)));
	}

	if (n == 0)
		Mesaj(c.Gm, "Aktif ceza yok.");
	else if (n > 20)
		Mesaj(c.Gm, "(ilk 20 gosterildi)");
}

// ---- Gorunmezlik --------------------------------------------------------------

void GorunurlukPaketi(CUser* gm, bool gorunmez, char* buf, int& idx)
{
	SetByte(buf, WIZ_STATE_CHANGE, idx);
	SetShort(buf, gm->GetSocketID(), idx);
	SetByte(buf, 5, idx); // N3_SP_STATE_CHANGE_VISIBLE
	SetDWORD(buf, gorunmez ? 255 : 0, idx);
}

bool GorunmezMi(CUser* user)
{
	if (user == nullptr || user->m_pUserData->m_bAuthority != AUTHORITY_MANAGER)
		return false;

	std::lock_guard<std::mutex> lock(s_gorunmezLock);
	return s_gorunmezGm.contains(Kucuk(user->m_pUserData->m_id));
}

void GorunurlukBolgeye(EbenezerApp* main, CUser* gm, bool gorunmez)
{
	char buf[32] {};
	int idx = 0;
	GorunurlukPaketi(gm, gorunmez, buf, idx);
	main->Send_Region(buf, idx, gm->m_pUserData->m_bZone, gm->m_RegionX, gm->m_RegionZ);
}

// +vis -> gorunmez ol (kullanicinin istedigi sekilde)
// +ivis -> gorunur ol
void CmdVis(Ctx& c, bool gorunmez)
{
	{
		std::lock_guard<std::mutex> lock(s_gorunmezLock);
		if (gorunmez)
			s_gorunmezGm.insert(Kucuk(c.Gm->m_pUserData->m_id));
		else
			s_gorunmezGm.erase(Kucuk(c.Gm->m_pUserData->m_id));
	}

	GorunurlukBolgeye(c.Main, c.Gm, gorunmez);
	Mesaj(c.Gm, gorunmez ? "Artik gorunmezsin (oyuncular seni gormez; moblar yine gorur). "
						   "Gorunur olmak: +ivis"
						 : "Artik gorunursun.");
}

// ---- Envanter / esya / para -------------------------------------------------------

void CmdEClear(Ctx& c)
{
	char sendBuffer[1024] {};
	int sendIndex = 0;
	SetByte(sendBuffer, WIZ_ITEM_COUNT_CHANGE, sendIndex);
	int countIndex = sendIndex;
	SetShort(sendBuffer, 0, sendIndex);

	int silinen = 0;
	for (int i = SLOT_MAX; i < SLOT_MAX + HAVE_MAX; i++)
	{
		auto& item = c.Gm->m_pUserData->m_sItemArray[i];
		if (item.nNum == 0)
			continue;

		int itemId     = item.nNum;
		item.nNum      = 0;
		item.sCount    = 0;
		item.sDuration = 0;
		item.nSerialNum = 0;

		SetByte(sendBuffer, 1, sendIndex); // envanter
		SetByte(sendBuffer, static_cast<uint8_t>(i - SLOT_MAX), sendIndex);
		SetDWORD(sendBuffer, itemId, sendIndex);
		SetDWORD(sendBuffer, 0, sendIndex);
		SetByte(sendBuffer, ITEM_COUNT_CHANGE_EXISTING, sendIndex);
		SetShort(sendBuffer, 0, sendIndex);
		++silinen;
	}

	if (silinen == 0)
	{
		Mesaj(c.Gm, "Cantan zaten bos.");
		return;
	}

	int tmp = countIndex;
	SetShort(sendBuffer, silinen, tmp);
	c.Gm->SendItemWeight();
	c.Gm->Send(sendBuffer, sendIndex);
	Mesaj(c.Gm, fmt::format("Cantan temizlendi ({} esya silindi). Giydiklerin duruyor.", silinen));
}

void CmdItem(Ctx& c)
{
	long long id = 0, adet = 1;
	if (c.Say() < 1 || !SayiMi(c.Arg(0), id) || id <= 0)
	{
		Mesaj(c.Gm, "Kullanim: +item ESYANO [adet]");
		return;
	}

	if (c.Say() >= 2 && (!SayiMi(c.Arg(1), adet) || adet < 1))
		adet = 1;
	if (adet > 9999)
		adet = 9999;

	model::Item* pTable = c.Main->m_ItemTableMap.GetData(static_cast<int>(id));
	if (pTable == nullptr)
	{
		Mesaj(c.Gm, fmt::format("Boyle bir esya yok: {}", id));
		return;
	}

	int verilen = 0;
	if (pTable->Countable != 0)
	{
		if (c.Gm->GiveItem(static_cast<int>(id), static_cast<int16_t>(adet)))
			verilen = static_cast<int>(adet);
	}
	else
	{
		for (long long i = 0; i < adet && i < HAVE_MAX; i++)
		{
			if (!c.Gm->GiveItem(static_cast<int>(id), 1))
				break;
			++verilen;
		}
	}

	if (verilen == 0)
		Mesaj(c.Gm, "Esya verilemedi (canta dolu olabilir).");
	else
		Mesaj(c.Gm, fmt::format("Verildi: {} x{}", id, verilen));
}

void CmdGold(Ctx& c)
{
	long long miktar = 0;
	if (c.Say() < 1 || !SayiMi(c.Arg(0), miktar) || miktar <= 0)
	{
		Mesaj(c.Gm, "Kullanim: +gold MIKTAR [\"nick\"]");
		return;
	}

	CUser* hedef = c.Gm;
	std::shared_ptr<CUser> tut;
	if (c.Say() >= 2)
	{
		tut = OyundakiKarakter(c.Main, c.Arg(1));
		if (tut == nullptr)
		{
			Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(1)));
			return;
		}
		hedef = tut.get();
	}

	if (miktar > 2000000000LL)
		miktar = 2000000000LL;

	hedef->GoldGain(static_cast<int>(miktar));
	Mesaj(c.Gm, fmt::format("{} altin verildi: {}", miktar, hedef->m_pUserData->m_id));
}

void CmdLevel(Ctx& c)
{
	long long lv = 0;
	if (c.Say() < 1 || !SayiMi(c.Arg(0), lv) || lv < 1 || lv > MAX_LEVEL)
	{
		Mesaj(c.Gm, fmt::format("Kullanim: +level SEVIYE [\"nick\"]   (1 - {})", MAX_LEVEL));
		return;
	}

	CUser* hedef = c.Gm;
	std::shared_ptr<CUser> tut;
	if (c.Say() >= 2)
	{
		tut = OyundakiKarakter(c.Main, c.Arg(1));
		if (tut == nullptr)
		{
			Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(1)));
			return;
		}
		hedef = tut.get();
	}

	int cur = hedef->m_pUserData->m_bLevel;
	int to  = static_cast<int>(lv);
	if (to > cur)
	{
		for (int l = cur + 1; l <= to; l++)
		{
			hedef->m_pUserData->m_bLevel = static_cast<uint8_t>(l);
			hedef->m_pUserData->m_iExp   = 0;
			hedef->LevelChange(static_cast<int16_t>(l), true);
		}
	}
	else if (to < cur)
	{
		hedef->m_pUserData->m_bLevel = static_cast<uint8_t>(to);
		hedef->m_pUserData->m_iExp   = 0;
		hedef->LevelChange(static_cast<int16_t>(to), false);
	}

	Mesaj(c.Gm, fmt::format("{} seviyesi: {}", hedef->m_pUserData->m_id, to));
}

void CmdHp(Ctx& c)
{
	c.Gm->HpChange(c.Gm->m_iMaxHp);
	c.Gm->MSpChange(c.Gm->m_iMaxMp);
	Mesaj(c.Gm, "Can ve mana dolduruldu.");
}

// ---- Hava -----------------------------------------------------------------------

void HavaGonder(EbenezerApp* main)
{
	char sendBuffer[16] {};
	int sendIndex = 0;
	SetByte(sendBuffer, WIZ_WEATHER, sendIndex);
	SetByte(sendBuffer, static_cast<uint8_t>(main->m_nWeather), sendIndex);
	SetShort(sendBuffer, static_cast<int16_t>(main->m_nAmount), sendIndex);
	main->Send_All(sendBuffer, sendIndex);
}

void CmdHava(Ctx& c, int tur)
{
	long long oran = 100;
	if (tur != WEATHER_FINE)
	{
		if (c.Say() >= 1 && !SayiMi(c.Arg(0), oran))
		{
			Mesaj(c.Gm, "Oran sayi olmali (0 - 100). Ornek: +snow 50");
			return;
		}

		oran = std::clamp(oran, 0LL, 100LL);
	}
	else
	{
		oran = 0;
	}

	c.Main->m_nWeather = tur;
	c.Main->m_nAmount  = static_cast<int>(oran);
	s_havaKilit        = true;
	HavaGonder(c.Main);

	const char* ad     = tur == WEATHER_SNOW ? "Karli" : (tur == WEATHER_RAIN ? "Yagmurlu" : "Acik");
	Mesaj(c.Gm, fmt::format("Hava: {} %{}  (otomatik hava durdu, geri acmak: +hava_oto)", ad, oran));
}

void CmdHavaOto(Ctx& c)
{
	s_havaKilit = false;
	Mesaj(c.Gm, "Hava yine kendi kendine degisecek.");
}

// ---- Bilgi / diger -------------------------------------------------------------------

void CmdDuyuru(Ctx& c)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, "Kullanim: +duyuru mesaj");
		return;
	}

	std::string metin;
	for (const auto& a : c.Args)
	{
		if (!metin.empty())
			metin += ' ';
		metin += a;
	}

	HerkeseYaz(c.Main, fmt::format("[DUYURU] {}", metin));
}

void CmdOnline(Ctx& c)
{
	std::string adlar;
	int n           = 0;
	int socketCount = c.Main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto pUser = c.Main->GetUserPtrUnchecked(i);
		if (pUser == nullptr || pUser->GetState() != CONNECTION_STATE_GAMESTART)
			continue;

		if (++n <= 30)
		{
			if (!adlar.empty())
				adlar += ", ";
			adlar += pUser->m_pUserData->m_id;
		}
	}

	Mesaj(c.Gm, fmt::format("Oyunda {} kisi: {}{}", n, adlar, n > 30 ? " ..." : ""));
}

void CmdBilgi(Ctx& c)
{
	auto pUser = OyundakiKarakter(c.Main, c.Arg(0));
	if (pUser == nullptr)
	{
		Mesaj(c.Gm, fmt::format("Oyuncu oyunda degil: {}", c.Arg(0)));
		return;
	}

	const auto* d = pUser->m_pUserData;
	Mesaj(c.Gm, fmt::format("{}  hesap {}  IP {}  seviye {}  bolge {}  X {} Z {}  altin {}  yetki {}",
					d->m_id, pUser->m_strAccountID, pUser->GetRemoteIP(), (int) d->m_bLevel,
					(int) d->m_bZone, (int) d->m_curx, (int) d->m_curz, d->m_iGold,
					(int) d->m_bAuthority));

	int64_t sus = CezaKalan(TUR_SUSTUR, d->m_id);
	if (sus != 0)
		Mesaj(c.Gm, fmt::format("Susturulmus: {}", sus < 0 ? std::string("suresiz") : KalanYazi(sus)));
}

void CmdKonum(Ctx& c)
{
	const auto* d = c.Gm->m_pUserData;
	Mesaj(c.Gm, fmt::format("Konum: bolge {}  X {}  Z {}", (int) d->m_bZone, (int) d->m_curx,
					(int) d->m_curz));
}

// +gmver "nick" / +gmal "nick"
void CmdGmYetki(Ctx& c, bool ver)
{
	if (c.Say() < 1)
	{
		Mesaj(c.Gm, ver ? "Kullanim: +gmver \"nick\"" : "Kullanim: +gmal \"nick\"");
		return;
	}

	const std::string nick = c.Arg(0);
	if (!ver && Kucuk(nick) == Kucuk(c.GmAdi()))
	{
		Mesaj(c.Gm, "Kendi GM yetkini alamazsin.");
		return;
	}

	uint8_t yetki = ver ? AUTHORITY_MANAGER : AUTHORITY_USER;
	if (auto pUser = OyundakiKarakter(c.Main, nick))
	{
		// Oyundayken bellekteki deger degisir; cikista veritabanina bu yazilir.
		pUser->m_pUserData->m_bAuthority = yetki;
		Mesaj(pUser.get(), ver ? "Sana GM yetkisi verildi. Tam etki icin oyundan cikip tekrar gir."
							   : "GM yetkin alindi.");
		Mesaj(c.Gm, fmt::format("{} {}.", nick, ver ? "artik GM (cikip girmesi iyi olur)" : "artik normal oyuncu"));
		return;
	}

	long long etk = 0;
	DbCalistir("UPDATE USERDATA SET Authority = CAST(? AS tinyint) WHERE strUserId = ?",
		{ std::to_string(yetki), nick }, &etk);
	if (etk <= 0)
		Mesaj(c.Gm, fmt::format("Boyle bir karakter yok: {}", nick));
	else
		Mesaj(c.Gm, fmt::format("{} {} (oyunda degildi, kayda yazildi).", nick,
						ver ? "artik GM" : "artik normal oyuncu"));
}

void CmdYardim(Ctx& c)
{
	Mesaj(c.Gm, "Isinlanma: +zone L [X Z]  +goto X Z  +tp nick  +summon nick  +konum");
	Mesaj(c.Gm, "Mob/drop: +mr MOBKODU [adet]  +death SAYI  +dd SAYI (secili mob)");
	Mesaj(c.Gm, "Savas: +openwar  +closewar  +snowwar");
	Mesaj(c.Gm, "Ceza: +ban nick gun  +unban nick  +mute nick gun  +unmute nick  +kick nick");
	Mesaj(c.Gm, "Kalici: +permaban nick  +hdban nick  +ipban IP  +ipunban IP  +banlist");
	Mesaj(c.Gm, "GM: +vis (gorunmez)  +ivis (gorunur)  +gmver nick  +gmal nick");
	Mesaj(c.Gm, "Esya: +eclear / +cc (canta bosalt)  +item NO [adet]  +gold MIKTAR  +level SEVIYE  +hp");
	Mesaj(c.Gm, "Hava: +snow ORAN  +rain ORAN  +clear  +hava_oto   Diger: +duyuru  +online  +bilgi nick");
}

using Handler = void (*)(Ctx&);
struct Komut
{
	const char* Ad;
	Handler Fn;
};

const Komut Komutlar[] = {
	{ "+zone", CmdZone },
	{ "+goto", CmdGoto },
	{ "+tp", CmdTp },
	{ "+summon", CmdSummon },
	{ "+mr", CmdMr },
	{ "+death", CmdDeath },
	{ "+dd", CmdDd },
	{ "+openwar", [](Ctx& c) { CmdOpenWar(c, false); } },
	{ "+snowwar", [](Ctx& c) { CmdOpenWar(c, true); } },
	{ "+closewar", CmdCloseWar },
	{ "+ban", CmdBan },
	{ "+unban", CmdUnban },
	{ "+mute", CmdMute },
	{ "+unmute", CmdUnmute },
	{ "+kick", CmdKick },
	{ "+permaban", [](Ctx& c) { CmdKaliciBan(c, false); } },
	{ "+hdban", [](Ctx& c) { CmdKaliciBan(c, true); } },
	{ "+ipban", [](Ctx& c) { CmdIpBan(c, false); } },
	{ "+ipunban", [](Ctx& c) { CmdIpBan(c, true); } },
	{ "+banlist", CmdBanList },
	{ "+vis", [](Ctx& c) { CmdVis(c, true); } },
	{ "+ivis", [](Ctx& c) { CmdVis(c, false); } },
	{ "+eclear", CmdEClear },
	{ "+cc", CmdEClear },
	{ "+item", CmdItem },
	{ "+gold", CmdGold },
	{ "+level", CmdLevel },
	{ "+hp", CmdHp },
	{ "+snow", [](Ctx& c) { CmdHava(c, WEATHER_SNOW); } },
	{ "+rain", [](Ctx& c) { CmdHava(c, WEATHER_RAIN); } },
	{ "+clear", [](Ctx& c) { CmdHava(c, WEATHER_FINE); } },
	{ "+hava_oto", CmdHavaOto },
	{ "+duyuru", CmdDuyuru },
	{ "+online", CmdOnline },
	{ "+bilgi", CmdBilgi },
	{ "+konum", CmdKonum },
	{ "+gmver", [](Ctx& c) { CmdGmYetki(c, true); } },
	{ "+gmal", [](Ctx& c) { CmdGmYetki(c, false); } },
	{ "+yardim", CmdYardim },
	{ "+help", CmdYardim },
};

const Komut* Bul(std::string_view text)
{
	auto parts = Parcala(text);
	if (parts.empty())
		return nullptr;

	std::string ad = Kucuk(parts.front());
	for (const Komut& k : Komutlar)
	{
		if (ad == k.Ad)
			return &k;
	}

	return nullptr;
}

} // namespace

// ---------------------------------------------------------------------------
// Disariya acik fonksiyonlar
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Etkinlikler: otomatik Lunar savasi + Forgotten Temple (bastan yazildi)
// ---------------------------------------------------------------------------
//
// Lunar savasi (bolge 101): [MYKO] SAVAS_OTOMATIK=1 ise SAVAS_GUNLERI (0 Pazar .. 6 Cumartesi,
// virgulle) gunlerinde SAVAS_SAAT:SAVAS_DAKIKA'da acilir, SAVAS_SURE_DK dakika surer. 10 dk once
// duyurulur. Anit / kale ile kazanan cikmadiysa daha az olen irk kazanir. Kazanan irktan savas
// bolgesinde ya da dusman ulkesinde olanlar SAVAS_ODUL_NP ulusal puan + SAVAS_ODUL_GOLD alir.
//
// Forgotten Temple (bolge 55): MONSTER_CHALLENGE tablosundaki saatlerde (bStartTime1..3, 24+ =
// kapali) giris acilir, Moradon'daki NPC'nin mevcut gorevi (CHECK_MONSTER_CHALLENGE_TIME) ile
// girilir. FT_GIRIS_DK dakika sonra giris kapanir ve MONSTER_CHALLENGE_SUMMON_LIST'teki dalgalar
// sTime saniyelerinde dogar. Son dalgadan FT_BITIS_DK dakika sonra biter: icerde sag kalanlar
// FT_ODUL_GOLD + FT_ODUL_EXP alir, herkes Moradon'a doner, kalan moblar silinir.

namespace
{
struct EtkinlikAyar
{
	bool SavasOto      = true;
	std::vector<int> SavasGunleri { 6 };
	int SavasSaat      = 21;
	int SavasDakika    = 0;
	int SavasSureDk    = 60;
	int SavasOdulNp    = 300;
	int SavasOdulGold  = 500000;

	bool FtAcik        = true;
	int FtGirisDk      = 10;
	int FtBitisDk      = 5;
	int FtOdulGold     = 300000;
	int FtOdulExp      = 0;
	int FtMaxMob       = 15;
};

struct FtSeviye
{
	int Tur = 0; // 1..3 (MONSTER_CHALLENGE sIndex + 1)
	int Saatler[3] {};
	int MinLv = 0, MaxLv = 0;
};

struct FtDalga
{
	int Tur = 0, Asama = 0, Zaman = 0, Mob = 0, Adet = 0, X = 0, Z = 0, Menzil = 0;
};

EtkinlikAyar s_ayar;
std::mutex s_etkinlikLock;

bool s_ftYuklendi = false;
std::vector<FtSeviye> s_ftSeviyeler;
std::vector<FtDalga> s_ftDalgalar;

// Savas durumu
int s_savasDuyuruAnahtar = -1;
int s_savasAcilisAnahtar = -1;
bool s_savasOtoAcik      = false;
time_t s_savasBitis      = 0;

// FT durumu: 0 kapali, 1 giris acik, 2 dalgalar
int s_ftFaz              = 0;
int s_ftTur              = 0;
int s_ftAcilisAnahtar    = -1;
time_t s_ftFazBaslangic  = 0;
size_t s_ftSiradakiDalga = 0;
time_t s_ftBitis         = 0;
std::vector<FtDalga> s_ftAktifDalgalar;

constexpr int ZONE_FT = 55;

std::vector<int> GunListesi(const std::string& s)
{
	std::vector<int> gunler;
	std::string parca;
	for (char ch : s + ",")
	{
		if (ch == ',' || ch == ' ' || ch == ';')
		{
			if (!parca.empty())
			{
				try
				{
					int g = std::stoi(parca);
					if (g >= 0 && g <= 6)
						gunler.push_back(g);
				}
				catch (...)
				{
				}
				parca.clear();
			}
		}
		else
		{
			parca += ch;
		}
	}

	return gunler;
}

void FtTablolariYukle()
{
	s_ftYuklendi = true;
	s_ftSeviyeler.clear();
	s_ftDalgalar.clear();

	try
	{
		auto conn = Baglanti();
		if (conn == nullptr)
			return;

		{
			nanodbc::statement stmt = conn->CreateStatement(
				"SELECT sIndex, bStartTime1, bStartTime2, bStartTime3, bLevelMin, bLevelMax "
				"FROM MONSTER_CHALLENGE");
			nanodbc::result res = stmt.execute();
			while (res.next())
			{
				FtSeviye sv;
				sv.Tur        = res.get<int>(0, 0) + 1;
				sv.Saatler[0] = res.get<int>(1, 99);
				sv.Saatler[1] = res.get<int>(2, 99);
				sv.Saatler[2] = res.get<int>(3, 99);
				sv.MinLv      = res.get<int>(4, 0);
				sv.MaxLv      = res.get<int>(5, 0);
				s_ftSeviyeler.push_back(sv);
			}
		}

		{
			nanodbc::statement stmt = conn->CreateStatement(
				"SELECT bLevel, bStage, sTime, sSid, sCount, sPosX, sPosZ, bRange "
				"FROM MONSTER_CHALLENGE_SUMMON_LIST ORDER BY bLevel, sTime, bStage");
			nanodbc::result res = stmt.execute();
			while (res.next())
			{
				FtDalga d;
				d.Tur    = res.get<int>(0, 0);
				d.Asama  = res.get<int>(1, 0);
				d.Zaman  = res.get<int>(2, 0);
				d.Mob    = res.get<int>(3, 0);
				d.Adet   = res.get<int>(4, 0);
				d.X      = res.get<int>(5, 0);
				d.Z      = res.get<int>(6, 0);
				d.Menzil = res.get<int>(7, 0);
				if (d.Mob > 0 && d.Adet > 0)
					s_ftDalgalar.push_back(d);
			}
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::FtTablolariYukle");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoGm::FtTablolariYukle: {}", ex.what());
	}

	spdlog::info("MykoGm: Forgotten Temple {} seviye, {} dalga yuklendi", s_ftSeviyeler.size(),
		s_ftDalgalar.size());
}

void MobCagir(EbenezerApp* main, int zone, int mob, int adet, float x, float z)
{
	char sendBuffer[64] {};
	int sendIndex = 0;
	SetByte(sendBuffer, AG_MYKO_SUMMON, sendIndex);
	SetShort(sendBuffer, -1, sendIndex); // GM yok: sonuc kimseye gitmez
	SetShort(sendBuffer, static_cast<int16_t>(mob), sendIndex);
	SetShort(sendBuffer, static_cast<int16_t>(zone), sendIndex);
	SetFloat(sendBuffer, x, sendIndex);
	SetFloat(sendBuffer, z, sendIndex);
	SetByte(sendBuffer, static_cast<uint8_t>(std::clamp(adet, 1, 20)), sendIndex);
	main->Send_AIServer(zone, sendBuffer, sendIndex);
}

void BolgeMoblariniSil(EbenezerApp* main, int zone)
{
	char sendBuffer[16] {};
	int sendIndex = 0;
	SetByte(sendBuffer, AG_MYKO_ZONE_TEMIZLE, sendIndex);
	SetShort(sendBuffer, static_cast<int16_t>(zone), sendIndex);
	main->Send_AIServer(zone, sendBuffer, sendIndex);
}

std::vector<std::shared_ptr<CUser>> BolgedekiOyuncular(EbenezerApp* main, int zone)
{
	std::vector<std::shared_ptr<CUser>> liste;
	int socketCount = main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto pUser = main->GetUserPtrUnchecked(i);
		if (pUser != nullptr && pUser->GetState() == CONNECTION_STATE_GAMESTART
			&& pUser->m_pUserData->m_bZone == zone)
			liste.push_back(pUser);
	}

	return liste;
}

void SavasTick(EbenezerApp* main, const DateTime& now, time_t simdi)
{
	const int gun      = now.GetDayOfWeek();
	const int dakika   = now.GetHour() * 60 + now.GetMinute();
	const int baslangic = s_ayar.SavasSaat * 60 + s_ayar.SavasDakika;
	const int anahtar  = now.GetYear() * 1000 + now.GetMonth() * 40 + now.GetDay();

	const bool bugun   = std::find(s_ayar.SavasGunleri.begin(), s_ayar.SavasGunleri.end(), gun)
					   != s_ayar.SavasGunleri.end();

	if (s_ayar.SavasOto && bugun && main->m_byBattleOpen == NO_BATTLE && main->m_byBanishFlag == 0)
	{
		if (dakika == baslangic - 10 && s_savasDuyuruAnahtar != anahtar)
		{
			s_savasDuyuruAnahtar = anahtar;
			HerkeseYaz(main, "[SAVAS] Lunar savasi 10 dakika sonra basliyor! Ulke kapisindan savas "
							 "bolgesine gecebilirsiniz.");
		}

		if (dakika >= baslangic && dakika < baslangic + 5 && s_savasAcilisAnahtar != anahtar
			&& main->GetZoneIndex(ZONE_BATTLE) >= 0)
		{
			s_savasAcilisAnahtar = anahtar;
			main->m_sKarusDead   = 0;
			main->m_sElmoradDead = 0;
			main->BattleZoneOpen(BATTLEZONE_OPEN);
			s_savasOtoAcik = true;
			s_savasBitis   = simdi + static_cast<time_t>(std::max(10, s_ayar.SavasSureDk)) * 60;
			HerkeseYaz(main, fmt::format("[SAVAS] Lunar savasi basladi! {} dakika surecek.",
								 std::max(10, s_ayar.SavasSureDk)));
		}
	}

	if (s_savasOtoAcik)
	{
		if (main->m_byBattleOpen != NATION_BATTLE || main->m_byBanishFlag != 0)
		{
			s_savasOtoAcik = false; // GM kapatti ya da kazanan cikti
		}
		else if (simdi >= s_savasBitis)
		{
			s_savasOtoAcik       = false;
			main->m_byBanishFlag = 1; // normal kapanis: kazanan ilani -> herkes ulkesine
			HerkeseYaz(main, "[SAVAS] Savas suresi doldu, kazanan ilan ediliyor...");
		}
	}
}

void FtBitir(EbenezerApp* main, bool odul)
{
	auto oyuncular = BolgedekiOyuncular(main, ZONE_FT);
	for (auto& pUser : oyuncular)
	{
		if (odul && pUser->m_bResHpType != USER_DEAD && pUser->m_pUserData->m_sHp > 0)
		{
			if (s_ayar.FtOdulGold > 0)
				pUser->GoldGain(s_ayar.FtOdulGold);
			if (s_ayar.FtOdulExp > 0)
				pUser->ExpChange(s_ayar.FtOdulExp);
			Mesaj(pUser.get(), fmt::format("Forgotten Temple tamamlandi! Odul: {} gold{}",
								   s_ayar.FtOdulGold,
								   s_ayar.FtOdulExp > 0 ? fmt::format(", {} exp", s_ayar.FtOdulExp)
														: std::string()));
		}

		pUser->ZoneChange(ZONE_MORADON, 262.0f, 300.0f);
	}

	BolgeMoblariniSil(main, ZONE_FT);

	s_ftFaz                             = 0;
	s_ftTur                             = 0;
	s_ftAktifDalgalar.clear();
	main->_monsterChallengeActiveType   = 0;
	main->_monsterChallengeState        = 0;
	main->_monsterChallengePlayerCount  = 0;
	HerkeseYaz(main, "[ETKINLIK] Forgotten Temple sona erdi.");
}

void FtTick(EbenezerApp* main, const DateTime& now, time_t simdi)
{
	if (!s_ftYuklendi)
		FtTablolariYukle();

	if (!s_ayar.FtAcik || main->GetZoneIndex(ZONE_FT) < 0)
		return;

	main->_monsterChallengePlayerCount = static_cast<int16_t>(BolgedekiOyuncular(main, ZONE_FT).size());

	if (s_ftFaz == 0)
	{
		if (now.GetMinute() != 0)
			return;

		const int anahtar = (now.GetYear() * 1000 + now.GetMonth() * 40 + now.GetDay()) * 100
							+ now.GetHour();
		if (s_ftAcilisAnahtar == anahtar)
			return;

		for (const FtSeviye& sv : s_ftSeviyeler)
		{
			bool saat = false;
			for (int h : sv.Saatler)
				saat = saat || (h == now.GetHour());
			if (!saat)
				continue;

			s_ftAcilisAnahtar = anahtar;
			s_ftFaz           = 1;
			s_ftTur           = sv.Tur;
			s_ftFazBaslangic  = simdi;
			s_ftSiradakiDalga = 0;
			s_ftAktifDalgalar.clear();
			for (const FtDalga& d : s_ftDalgalar)
			{
				if (d.Tur == sv.Tur)
					s_ftAktifDalgalar.push_back(d);
			}

			main->_monsterChallengeActiveType = static_cast<uint8_t>(sv.Tur);
			main->_monsterChallengeState      = 1;
			HerkeseYaz(main, fmt::format("[ETKINLIK] Forgotten Temple acildi (seviye {}-{}). "
										 "{} dakika icinde Moradon'daki gorevliden girebilirsiniz.",
								 sv.MinLv, sv.MaxLv, s_ayar.FtGirisDk));
			break;
		}
		return;
	}

	if (s_ftFaz == 1)
	{
		if (simdi - s_ftFazBaslangic < static_cast<time_t>(s_ayar.FtGirisDk) * 60)
			return;

		main->_monsterChallengeState = 0; // giris kapandi
		if (main->_monsterChallengePlayerCount == 0 || s_ftAktifDalgalar.empty())
		{
			FtBitir(main, false);
			return;
		}

		s_ftFaz          = 2;
		s_ftFazBaslangic = simdi;
		const int sonDalga = s_ftAktifDalgalar.back().Zaman;
		s_ftBitis = simdi + sonDalga + static_cast<time_t>(std::max(1, s_ayar.FtBitisDk)) * 60;
		HerkeseYaz(main, "[ETKINLIK] Forgotten Temple girisi kapandi, canavarlar geliyor!");
		return;
	}

	// s_ftFaz == 2: dalgalar
	if (main->_monsterChallengePlayerCount == 0)
	{
		FtBitir(main, false); // icerde kimse kalmadi
		return;
	}

	const time_t gecen = simdi - s_ftFazBaslangic;
	while (s_ftSiradakiDalga < s_ftAktifDalgalar.size()
		   && s_ftAktifDalgalar[s_ftSiradakiDalga].Zaman <= gecen)
	{
		const FtDalga& d = s_ftAktifDalgalar[s_ftSiradakiDalga++];
		const int adet   = std::min(d.Adet, std::max(1, s_ayar.FtMaxMob));
		const float r    = static_cast<float>(std::max(0, std::min(d.Menzil, 40)));
		const float x    = static_cast<float>(d.X) + static_cast<float>(myrand(-100, 100)) * r / 200.0f;
		const float z    = static_cast<float>(d.Z) + static_cast<float>(myrand(-100, 100)) * r / 200.0f;
		MobCagir(main, ZONE_FT, d.Mob, adet, x, z);

		for (auto& pUser : BolgedekiOyuncular(main, ZONE_FT))
			Mesaj(pUser.get(), fmt::format("Forgotten Temple: {}. dalga", d.Asama));
	}

	if (simdi >= s_ftBitis)
		FtBitir(main, true);
}
} // namespace

void LoadEtkinlikAyarlari(CIni& ini)
{
	std::lock_guard<std::mutex> lock(s_etkinlikLock);
	s_ayar.SavasOto      = ini.GetInt("MYKO", "SAVAS_OTOMATIK", 1) != 0;
	s_ayar.SavasGunleri  = GunListesi(ini.GetString("MYKO", "SAVAS_GUNLERI", "6"));
	s_ayar.SavasSaat     = std::clamp(ini.GetInt("MYKO", "SAVAS_SAAT", 21), 0, 23);
	s_ayar.SavasDakika   = std::clamp(ini.GetInt("MYKO", "SAVAS_DAKIKA", 0), 0, 59);
	s_ayar.SavasSureDk   = std::clamp(ini.GetInt("MYKO", "SAVAS_SURE_DK", 60), 10, 600);
	s_ayar.SavasOdulNp   = std::clamp(ini.GetInt("MYKO", "SAVAS_ODUL_NP", 300), 0, 100000);
	s_ayar.SavasOdulGold = std::clamp(ini.GetInt("MYKO", "SAVAS_ODUL_GOLD", 500000), 0, 100000000);

	s_ayar.FtAcik        = ini.GetInt("MYKO", "FT_ACIK", 1) != 0;
	s_ayar.FtGirisDk     = std::clamp(ini.GetInt("MYKO", "FT_GIRIS_DK", 10), 1, 60);
	s_ayar.FtBitisDk     = std::clamp(ini.GetInt("MYKO", "FT_BITIS_DK", 5), 1, 60);
	s_ayar.FtOdulGold    = std::clamp(ini.GetInt("MYKO", "FT_ODUL_GOLD", 300000), 0, 100000000);
	s_ayar.FtOdulExp     = std::clamp(ini.GetInt("MYKO", "FT_ODUL_EXP", 0), 0, 100000000);
	s_ayar.FtMaxMob      = std::clamp(ini.GetInt("MYKO", "FT_DALGA_MAX_MOB", 15), 1, 20);
	s_ftYuklendi         = false; // tablolar da yeniden okunsun

	spdlog::info("MykoGm: otomatik savas={} gunler={} saat={:02}:{:02} sure={} dk, FT={}",
		s_ayar.SavasOto, s_ayar.SavasGunleri.size(), s_ayar.SavasSaat, s_ayar.SavasDakika,
		s_ayar.SavasSureDk, s_ayar.FtAcik);
}

void EtkinlikTick(EbenezerApp* main)
{
	std::lock_guard<std::mutex> lock(s_etkinlikLock);
	const DateTime now = DateTime::GetNow();
	const time_t simdi = std::time(nullptr);
	SavasTick(main, now, simdi);
	FtTick(main, now, simdi);
}

void SavasOdulu(EbenezerApp* main, int kazananIrk)
{
	if (kazananIrk != NATION_KARUS && kazananIrk != NATION_ELMORAD)
		return;

	const int dusmanUlke = (kazananIrk == NATION_KARUS) ? ZONE_ELMORAD : ZONE_KARUS;
	int socketCount      = main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto pUser = main->GetUserPtrUnchecked(i);
		if (pUser == nullptr || pUser->GetState() != CONNECTION_STATE_GAMESTART
			|| pUser->m_pUserData->m_bNation != kazananIrk)
			continue;

		const int zone = pUser->m_pUserData->m_bZone;
		if (zone != ZONE_BATTLE && zone != ZONE_SNOW_BATTLE && zone != dusmanUlke)
			continue;

		if (s_ayar.SavasOdulNp > 0)
			pUser->ChangeLoyalty(s_ayar.SavasOdulNp, false);
		if (s_ayar.SavasOdulGold > 0)
			pUser->GoldGain(s_ayar.SavasOdulGold);

		Mesaj(pUser.get(), fmt::format("Savasi kazandiniz! Odul: {} ulusal puan, {} gold.",
							   s_ayar.SavasOdulNp, s_ayar.SavasOdulGold));
	}
}

bool SqlCalistir(const std::string& sql, const std::vector<std::string>& params)
{
	return DbCalistir(sql, params);
}

std::vector<std::string> SqlListe(const std::string& sql, const std::vector<std::string>& params)
{
	return DbListe(sql, params);
}

void Init(EbenezerApp* /*main*/)
{
	const std::string tablolar = R"SQL(
IF OBJECT_ID('dbo.MYKO_CEZA', 'U') IS NULL
CREATE TABLE dbo.MYKO_CEZA (
	nId int IDENTITY(1,1) NOT NULL PRIMARY KEY,
	strTur varchar(10) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	strHedef varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	nBitis bigint NOT NULL DEFAULT 0,
	strGm varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NULL,
	strNot varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS NULL,
	dtTarih datetime NOT NULL DEFAULT GETDATE()
);
IF OBJECT_ID('dbo.MYKO_GIRIS', 'U') IS NULL
CREATE TABLE dbo.MYKO_GIRIS (
	strAccountID varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	strIP varchar(46) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	strCharID varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NULL,
	dtSon datetime NOT NULL DEFAULT GETDATE(),
	CONSTRAINT PK_MYKO_GIRIS PRIMARY KEY (strAccountID, strIP)
);
IF OBJECT_ID('dbo.MYKO_KAYITLI_BUFF', 'U') IS NULL
CREATE TABLE dbo.MYKO_KAYITLI_BUFF (
	strCharID varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL PRIMARY KEY,
	strBuff varchar(400) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
);
)SQL";

	s_dbHazir = DbCalistir(tablolar, {});
	if (!s_dbHazir)
	{
		spdlog::error("MykoGm::Init: MYKO_CEZA / MYKO_GIRIS tablolari olusturulamadi. Ban ve "
					  "susturma kayitlari calismayacak.");
		return;
	}

	std::vector<Ceza> yuklenen;
	try
	{
		auto conn = Baglanti();
		if (conn != nullptr)
		{
			nanodbc::statement stmt = conn->CreateStatement(
				"SELECT strTur, strHedef, nBitis FROM MYKO_CEZA WHERE nBitis = 0 OR nBitis > "
				"CAST(? AS bigint)");
			std::string now = std::to_string(Simdi());
			stmt.bind(0, now.c_str());
			nanodbc::result res = stmt.execute();
			while (res.next())
			{
				Ceza z;
				z.Tur   = res.get<std::string>(0, std::string());
				z.Hedef = res.get<std::string>(1, std::string());
				rtrim(z.Tur);
				rtrim(z.Hedef);
				z.Hedef = Kucuk(z.Hedef);
				z.Bitis = static_cast<int64_t>(res.get<long long>(2, 0));
				yuklenen.push_back(std::move(z));
			}
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::Init");
	}

	{
		std::lock_guard<std::mutex> lock(s_cezaLock);
		s_cezalar = std::move(yuklenen);
	}

	spdlog::info("MykoGm::Init: {} aktif ceza yuklendi", s_cezalar.size());

	LoadUpgradeGrades();
	LoadSkillDelays();

	// Myko: denge ayarlari (MYKO_DENGE). Yoksa tablo olusur, varsayilanlar eklenir.
	MykoDenge::Yukle(true, "Ebenezer");
}

namespace
{
std::mutex s_sinifLock;
std::map<int, std::pair<int, int>> s_nttSteps;
std::map<int, bool> s_nttUnlock;
std::map<int, int> s_esyaSinif;   // temel esya no (Num / 1000 * 1000) -> sinif 1..3
std::map<int, int> s_sinifOran;   // sinif * 100 + seviye -> oran
std::map<long long, int> s_kagitOran; // Myko: kagit no * 100 + seviye -> oran (upgrade editorunden)
std::map<int, int> s_kagitSinif;  // upgrade kagidi no -> basabildigi sinif (0 = hepsi, 1 low, 2 middle, 3 high)
// Tum kagitlar (Kind 98): no -> (sinifsiz ad anahtari, sinif). Low / Middle class bir kagit, ayni
// adli High class (ya da sinifsiz) kagidin ITEM_UPGRADE tariflerini kullanabilsin diye.
std::map<int, std::pair<std::string, int>> s_kagitAnahtar;

std::string KagitAnahtari(const std::string& ad)
{
	std::string h;
	for (char ch : ad)
		if (std::isalpha(static_cast<unsigned char>(ch)))
			h += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

	for (const char* c : { "lowclassitem", "middleclassitem", "highclassitem", "lowclass", "middleclass", "highclass" })
	{
		size_t p;
		while ((p = h.find(c)) != std::string::npos)
			h.erase(p, std::char_traits<char>::length(c));
	}
	return h;
}

// Kagidin adindan hangi sinif icin oldugunu cikarir ("Upgrade Scroll (Low Class item)" gibi).
int KagitSinifi(std::string ad)
{
	for (char& ch : ad)
		ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

	if (ad.find("low class") != std::string::npos || ad.find("lowclass") != std::string::npos)
		return 1;
	if (ad.find("middle class") != std::string::npos || ad.find("middleclass") != std::string::npos)
		return 2;
	if (ad.find("high class") != std::string::npos || ad.find("highclass") != std::string::npos)
		return 3;
	return 0;
}
} // namespace

void LoadUpgradeGrades()
{
	const std::string tablolar = R"SQL(
IF OBJECT_ID('dbo.MYKO_NTT_ANVIL', 'U') IS NULL
CREATE TABLE dbo.MYKO_NTT_ANVIL (Num int PRIMARY KEY, NextNum int NOT NULL, Grade int NOT NULL);
IF OBJECT_ID('dbo.MYKO_ESYA_SINIF', 'U') IS NULL
CREATE TABLE dbo.MYKO_ESYA_SINIF (
	nNum int NOT NULL PRIMARY KEY,
	bSinif tinyint NOT NULL
);
IF OBJECT_ID('dbo.MYKO_UPGRADE_SINIF', 'U') IS NULL
CREATE TABLE dbo.MYKO_UPGRADE_SINIF (
	bSinif tinyint NOT NULL,
	bSeviye tinyint NOT NULL,
	nOran smallint NOT NULL,
	CONSTRAINT PK_MYKO_UPGRADE_SINIF PRIMARY KEY (bSinif, bSeviye)
);
IF OBJECT_ID('dbo.MYKO_KAGIT_ORAN', 'U') IS NULL
CREATE TABLE dbo.MYKO_KAGIT_ORAN (
	nKagit int NOT NULL,
	bSeviye tinyint NOT NULL,
	nOran smallint NOT NULL,
	CONSTRAINT PK_MYKO_KAGIT_ORAN PRIMARY KEY (nKagit, bSeviye)
);
)SQL";

	if (!DbCalistir(tablolar, {}))
		return;

	std::map<int, std::pair<int, int>> steps;
	std::map<int, bool> unlock;
	std::map<int, int> esya, oran, kagit;
	std::map<long long, int> kagitOran;
	std::map<int, std::pair<std::string, int>> anahtar;
	try
	{
		auto conn = Baglanti();
		if (conn == nullptr)
			return;

		{
			auto rows = conn->CreateStatement(
				"SELECT a.Num, a.NextNum, a.Grade, CAST(i.ItemType AS int), CAST(i.Slot AS int), CAST(i.Kind AS int) "
				"FROM dbo.MYKO_NTT_ANVIL a JOIN dbo.ITEM i ON i.Num=a.Num").execute();
			while (rows.next())
			{
				int id = rows.get<int>(0, 0);
				steps[id] = { rows.get<int>(1, 0), rows.get<int>(2, 0) };
				if (rows.get<int>(2, 0) == 0 && rows.get<int>(3, 0) == 4
					&& rows.get<int>(4, 0) <= 4 && rows.get<int>(5, 0) != 60)
					unlock[id] = true;
			}
		}
		nanodbc::result r1 = conn->CreateStatement("SELECT nNum, bSinif FROM MYKO_ESYA_SINIF").execute();
		while (r1.next())
			esya[r1.get<int>(0, 0) / 1000 * 1000] = r1.get<int>(1, 0);

		nanodbc::result r2 =
			conn->CreateStatement("SELECT bSinif, bSeviye, nOran FROM MYKO_UPGRADE_SINIF").execute();
		while (r2.next())
			oran[r2.get<int>(0, 0) * 100 + r2.get<int>(1, 0)] = r2.get<int>(2, 0);

		// Charon'un satti tum arti kagitlari (Upgrade Scroll, Blessed Upgrade Scroll,
		// Upgrade Scroll (Low / Middle class item) ...). "i" harfi Turkce harmanlamada
		// sorun cikarmasin diye LIKE kalibinda i yok.
		nanodbc::result r3 = conn->CreateStatement(
									 "SELECT Num, strName FROM ITEM WHERE Kind = 98 AND strName LIKE '%pgrade %croll%'")
								 .execute();
		while (r3.next())
		{
			std::string ad = r3.get<std::string>(1, std::string());
			std::string kucuk = ad;
			for (char& ch : kucuk)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

			// "Blessed Item Upgrade Scroll" aksesuar / ozel tarif kagidi, arti kagidi degil
			if (kucuk.find("item upgrade") != std::string::npos)
				continue;

			kagit[r3.get<int>(0, 0)] = KagitSinifi(ad);
		}

		nanodbc::result r5 = conn->CreateStatement("SELECT nKagit, bSeviye, nOran FROM MYKO_KAGIT_ORAN").execute();
		while (r5.next())
			kagitOran[static_cast<long long>(r5.get<int>(0, 0)) * 100 + r5.get<int>(1, 0)] = r5.get<int>(2, 0);

		nanodbc::result r4 = conn->CreateStatement("SELECT Num, strName FROM ITEM WHERE Kind = 98 OR strName LIKE '%croll%'").execute();
		while (r4.next())
		{
			std::string ad = r4.get<std::string>(1, std::string());
			anahtar[r4.get<int>(0, 0)] = { KagitAnahtari(ad), KagitSinifi(ad) };
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::LoadUpgradeGrades");
		return;
	}

	std::lock_guard<std::mutex> lock(s_sinifLock);
	s_nttSteps = std::move(steps);
	s_nttUnlock = std::move(unlock);
	s_esyaSinif = std::move(esya);
	s_sinifOran = std::move(oran);
	s_kagitOran = std::move(kagitOran);
	s_kagitSinif = std::move(kagit);
	s_kagitAnahtar = std::move(anahtar);
	s_kagitSinif.try_emplace(MYKO_UPGRADE_SCROLL, 0);
	s_kagitSinif.try_emplace(MYKO_BLESSED_UPGRADE_SCROLL, 0);
	spdlog::info("MykoGm: {} esya sinifi, {} sinif orani, {} upgrade kagidi yuklendi",
		s_esyaSinif.size(), s_sinifOran.size(), s_kagitSinif.size());
}

bool NttStep(int id, int& target, int& grade, bool& unlock)
{
	std::lock_guard<std::mutex> lock(s_sinifLock);
	auto it = s_nttSteps.find(id);
	if (it == s_nttSteps.end())
		return false;
	unlock = s_nttUnlock.contains(id);
	target = it->second.first;
	grade = it->second.second;
	return true;
}

bool UpgradeRateOverride(int originItemId, int& rate)
{
	std::lock_guard<std::mutex> lock(s_sinifLock);
	auto e = s_esyaSinif.find(originItemId / 1000 * 1000);
	if (e == s_esyaSinif.end())
		return false;

	auto o = s_sinifOran.find(e->second * 100 + originItemId % 10);
	if (o == s_sinifOran.end())
		return false;

	rate = std::clamp(o->second, 0, 10000);
	return true;
}

bool ScrollRateOverride(const int32_t (&reqItemId)[ANVIL_REQ_MAX], const uint8_t (&reqItemPos)[ANVIL_REQ_MAX],
	int level, int& rate)
{
	std::lock_guard<std::mutex> lock(s_sinifLock);
	for (int i = 0; i < ANVIL_REQ_MAX; i++)
	{
		if (reqItemPos[i] == 255 || reqItemId[i] == 0)
			continue;
		auto o = s_kagitOran.find(static_cast<long long>(reqItemId[i]) * 100 + level);
		if (o != s_kagitOran.end())
		{
			rate = std::clamp(o->second, 0, 10000);
			return true;
		}
	}
	return false;
}

int ItemGrade(int originItemId)
{
	std::lock_guard<std::mutex> lock(s_sinifLock);
	auto e = s_esyaSinif.find(originItemId / 1000 * 1000);
	return e == s_esyaSinif.end() ? 0 : e->second;
}

bool ScrollUpgradeRecipe(EbenezerApp* main, int originItemId, const int32_t (&reqItemId)[ANVIL_REQ_MAX],
	const uint8_t (&reqItemPos)[ANVIL_REQ_MAX], model::ItemUpgrade& recipe)
{
	// Varsayilan oranlar (simdiki arti seviyesi -> bir ustu). Editorde sinif orani
	// girildiyse ItemUpgrade icinde UpgradeRateOverride onu kullanir.
	static constexpr int VarsayilanOran[9] = { 10000, 10000, 10000, 7000, 7000, 6000, 3000, 500, 200 };

	int seviye = originItemId % 10;
	if (seviye >= 9)
		return false;

	// Gereken esyalar: tam olarak bir kagit
	int kagit = 0, adet = 0;
	for (int i = 0; i < ANVIL_REQ_MAX; i++)
	{
		if (reqItemPos[i] == 255 || reqItemId[i] == 0)
			continue;

		++adet;
		kagit = reqItemId[i];
	}

	if (adet != 1)
		return false;

	// Kagit Charon'un arti kagitlarindan biri mi, hangi sinif icin?
	int kagitSinif = -1;
	{
		std::lock_guard<std::mutex> lock(s_sinifLock);
		auto k = s_kagitSinif.find(kagit);
		if (k != s_kagitSinif.end())
			kagitSinif = k->second;
	}

	if (kagitSinif < 0 && (kagit == MYKO_UPGRADE_SCROLL || kagit == MYKO_BLESSED_UPGRADE_SCROLL))
		kagitSinif = 0;

	if (kagitSinif < 0 || kagitSinif == 3)
		return false; // arti kagidi degil / High class kagidi: oyunun kendi tarifleri

	int sinif = ItemGrade(originItemId);
	if (sinif != 0 && sinif != 1 && sinif != 2)
		return false; // High sinif: oyunun kendi tarifleri

	// Low class kagidi yalnizca Low class esyayi, Middle class kagidi yalnizca Middle class
	// esyayi basar. Esyanin sinifi bilinmiyorsa (editorde siniflar alinmadiysa) kabul edilir.
	if (kagitSinif != 0 && sinif != 0 && kagitSinif != sinif)
		return false;

	// Bir ust seviye esya oyunda olmali (ornegin +3 -> +4)
	if (main->m_ItemTableMap.GetData(originItemId + 1) == nullptr)
		return false;

	model::Item* pItem = main->m_ItemTableMap.GetData(originItemId);
	if (pItem == nullptr)
		return false;

	recipe                 = {};
	recipe.Index           = 0;
	recipe.OriginType      = -1;
	recipe.OriginItem      = static_cast<decltype(recipe.OriginItem)>(originItemId % 1000);
	recipe.RequiredItem[0] = kagit;
	recipe.RequiredCoins   = 0;
	recipe.GenRate         = VarsayilanOran[seviye];
	recipe.GiveItem        = 1;
	return true;
}

bool ScrollStandsFor(int givenScroll, int expectedScroll, int originItemId)
{
	if (givenScroll == expectedScroll)
		return true;

	int esyaSinif = ItemGrade(originItemId);

	std::lock_guard<std::mutex> lock(s_sinifLock);
	auto g = s_kagitAnahtar.find(givenScroll);
	auto e = s_kagitAnahtar.find(expectedScroll);
	if (g == s_kagitAnahtar.end() || e == s_kagitAnahtar.end())
		return false;

	// Verilen Low / Middle class kagit, tarifteki High class (ya da sinifsiz) kagidin ayni turu olmali
	if (g->second.second != 1 && g->second.second != 2)
		return false;
	if (e->second.second != 0 && e->second.second != 3)
		return false;
	if (g->second.first.empty() || g->second.first != e->second.first)
		return false;

	// Low class kagit Low class esyaya, Middle class kagit Middle class esyaya (sinif bilinmiyorsa serbest)
	return esyaSinif == 0 || esyaSinif == g->second.second;
}

std::string UpgradeFailInfo(int originItemId, const int32_t (&reqItemId)[ANVIL_REQ_MAX],
	const uint8_t (&reqItemPos)[ANVIL_REQ_MAX], int recipeCount)
{
	int esyaSinif = ItemGrade(originItemId);
	std::string y = fmt::format("Myko upgrade eslesmedi: esya={} sinif={} tarif={}", originItemId, esyaSinif, recipeCount);
	std::lock_guard<std::mutex> lock(s_sinifLock);
	for (int i = 0; i < ANVIL_REQ_MAX; i++)
	{
		if (reqItemPos[i] == 255 || reqItemId[i] == 0)
			continue;
		auto g = s_kagitAnahtar.find(reqItemId[i]);
		if (g == s_kagitAnahtar.end())
		{
			y += fmt::format(" | kagit {} listede yok", reqItemId[i]);
			continue;
		}
		int esi = 0;
		for (const auto& [no, v] : s_kagitAnahtar)
			if (no != reqItemId[i] && v.first == g->second.first && (v.second == 0 || v.second == 3))
			{
				esi = no;
				break;
			}
		y += fmt::format(" | kagit {} [{}] sinif={} esi={}", reqItemId[i], g->second.first, g->second.second, esi);
	}
	return y;
}

bool IsKnownCommand(std::string_view text)
{
	return Bul(text) != nullptr;
}

bool Process(EbenezerApp* main, CUser* gm, std::string_view text)
{
	const Komut* k = Bul(text);
	if (k == nullptr || gm == nullptr)
		return false;

	Ctx c;
	c.Main  = main;
	c.Gm    = gm;
	c.Args  = Parcala(text);
	c.Komut = Kucuk(c.Args.front());
	c.Args.erase(c.Args.begin());

	spdlog::info("MykoGm: GM {} komut: {}", gm->m_pUserData->m_id, text);

	try
	{
		k->Fn(c);
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoGm::Process: {} -> {}", text, ex.what());
		Mesaj(gm, "Komut calisirken hata oldu (sunucu loguna bak).");
	}

	return true;
}

bool IsLoginBlocked(const char* accountId, const std::string& ip)
{
	if (accountId != nullptr && CezaKalan(TUR_HESAP, accountId) != 0)
		return true;

	if (!IsLoopback(ip) && CezaKalan(TUR_IP, ip) != 0)
		return true;

	return false;
}

bool IsCharBanned(const char* charId)
{
	return charId != nullptr && CezaKalan(TUR_KARAKTER, charId) != 0;
}

int64_t MuteSecondsLeft(const char* charId)
{
	if (charId == nullptr)
		return 0;

	int64_t k = CezaKalan(TUR_SUSTUR, charId);
	return k < 0 ? INT64_MAX : k;
}

void RecordLogin(const char* accountId, const char* charId, const std::string& ip)
{
	if (!s_dbHazir || accountId == nullptr || accountId[0] == '\0' || ip.empty())
		return;

	std::string acc = Kucuk(accountId);
	std::string chr = charId != nullptr ? std::string(charId) : std::string();
	std::string i   = Kucuk(ip);

	long long etk   = 0;
	DbCalistir("UPDATE MYKO_GIRIS SET strCharID = ?, dtSon = GETDATE() WHERE strAccountID = ? AND "
			   "strIP = ?",
		{ chr, acc, i }, &etk);
	if (etk <= 0)
		DbCalistir("INSERT INTO MYKO_GIRIS (strAccountID, strIP, strCharID) VALUES (?, ?, ?)",
			{ acc, i, chr });
}

void OnUserEnteredGame(CUser* user)
{
	if (user == nullptr)
		return;

	EbenezerApp* main = user->m_pMain;

	// Bu kisi gorunmez bir GM ise (etrafa UserInOut icinde bildirildi) hatirlat.
	if (GorunmezMi(user))
		Mesaj(user, "Hala gorunmezsin. Gorunur olmak: +ivis");

	// Yeni gelen oyuncuya, ayni bolgedeki gorunmez GM'leri bildir.
	int socketCount = main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto p = main->GetUserPtrUnchecked(i);
		if (p == nullptr || p.get() == user || p->GetState() != CONNECTION_STATE_GAMESTART)
			continue;

		if (p->m_pUserData->m_bZone != user->m_pUserData->m_bZone || !GorunmezMi(p.get()))
			continue;

		OnUserInfoSent(user, p.get());
	}
}

void OnUserInfoSent(CUser* viewer, CUser* other)
{
	if (viewer == nullptr || other == nullptr || viewer == other || !GorunmezMi(other))
		return;

	char buf[32] {};
	int idx = 0;
	GorunurlukPaketi(other, true, buf, idx);
	viewer->Send(buf, idx);
}

void OnUserInOut(CUser* user)
{
	if (GorunmezMi(user))
		GorunurlukBolgeye(user->m_pMain, user, true);
}

bool IsWeatherLocked()
{
	return s_havaKilit;
}

void OnAiSummonResult(EbenezerApp* main, char* pBuf)
{
	int index         = 0;
	int16_t uid       = GetShort(pBuf, index);
	int16_t monsterId = GetShort(pBuf, index);
	uint8_t result    = GetByte(pBuf, index);
	int spawned       = GetByte(pBuf, index);

	auto pUser        = main->GetUserPtr(uid);
	if (pUser == nullptr || pUser->GetState() != CONNECTION_STATE_GAMESTART)
		return;

	switch (result)
	{
		case 0:
			Mesaj(pUser.get(), fmt::format("Mob cagrildi: {} x{} (oldugunde tekrar dogmaz)",
								   monsterId, spawned));
			break;
		case 1:
			Mesaj(pUser.get(), fmt::format("Boyle bir mob kodu yok (K_MONSTER): {}", monsterId));
			break;
		case 2:
			Mesaj(pUser.get(), "Bu bolge AI sunucusunda yok.");
			break;
		case 4:
			Mesaj(pUser.get(), "Yakininda mob dogabilecek yurunebilir yer yok. Biraz yuru, tekrar dene.");
			break;
		default:
			Mesaj(pUser.get(), "Cagrilan mob siniri (100) dolu. Biraz mob oldur ya da AIServer'i "
							   "yeniden baslat.");
			break;
	}
}

void OnAiDropRoll(EbenezerApp* main, char* pBuf)
{
	int index     = 0;
	int16_t uid   = GetShort(pBuf, index);
	int16_t npcId = GetShort(pBuf, index);
	int money     = GetInt(pBuf, index);
	int count     = GetByte(pBuf, index);

	auto pUser    = main->GetUserPtr(uid);
	if (pUser == nullptr || pUser->GetState() != CONNECTION_STATE_GAMESTART)
		return;

	int verilen = 0, sigmayan = 0;
	for (int i = 0; i < count; i++)
	{
		int itemId    = GetInt(pBuf, index);
		int16_t adet  = GetShort(pBuf, index);

		model::Item* pTable = main->m_ItemTableMap.GetData(itemId);
		if (pTable == nullptr || adet <= 0)
			continue;

		if (pTable->Countable != 0)
		{
			if (pUser->GiveItem(itemId, adet))
				verilen += adet;
			else
				sigmayan += adet;
			continue;
		}

		for (int a = 0; a < adet; a++)
		{
			if (pUser->GiveItem(itemId, 1))
				++verilen;
			else
				++sigmayan;
		}
	}

	if (money > 0)
		pUser->GoldGain(money);

	std::string ad;
	if (CNpc* pNpc = main->m_NpcMap.GetData(npcId))
		ad = pNpc->m_strName;

	Mesaj(pUser.get(), fmt::format("{} dropu: {} esya, {} altin cantana eklendi.{}", ad, verilen,
						   money,
						   sigmayan > 0 ? fmt::format(" {} esya canta dolu oldugu icin verilemedi.",
											  sigmayan)
										: std::string()));
}

// ---------------------------------------------------------------------------
// Skill arasi gizli bekleme (skill editorunden): MYKO_SKILL_GECIKME
//   nSkill = 0     -> tum skillerin genel beklemesi (yoksa 1000 ms)
//   nSkill = no    -> o skill kullanildiktan sonra sonraki skill icin beklenen sure
// Sunucu sadece okuyup istemciye gonderir (WIZ_MYKO_SETTINGS type 4 / 5); kontrolu istemci yapar.
// ---------------------------------------------------------------------------
namespace
{
std::mutex s_gecikmeLock;
int s_genelGecikme = MYKO_SKILL_GECIKME_VARSAYILAN;
std::vector<std::pair<int, int>> s_skillGecikme;
std::vector<std::pair<int, int>> s_skillAnim; // skill no -> animasyon modu
std::vector<std::pair<int, int>> s_skillBekleme; // skill no (1..4 = meslek) -> skill sonrasi gorunmez bekleme (ms)
std::vector<std::pair<int, int>> s_skillAnimHiz; // skill no (1..4 = meslek) -> animasyon hizi (%)
std::vector<std::pair<int, int>> s_skillAnimSure; // skill no (1..4 = meslek) -> toplam animasyon suresi (ms)

// nSkill + tek deger sutunlu myko tablosunu okur (enAz'dan kucuk satirlar atlanir)
std::vector<std::pair<int, int>> TekDegerTablosuOku(const char* tablo, const char* sutun, int enAz, int enCok)
{
	DbCalistir(fmt::format("IF OBJECT_ID('dbo.{0}', 'U') IS NULL CREATE TABLE dbo.{0} (nSkill int NOT NULL PRIMARY KEY, {1} int NOT NULL);",
				   tablo, sutun),
		{});

	std::vector<std::pair<int, int>> liste;
	try
	{
		auto conn = Baglanti();
		if (conn != nullptr)
		{
			nanodbc::result r = conn->CreateStatement(fmt::format("SELECT nSkill, {} FROM {}", sutun, tablo)).execute();
			while (r.next())
			{
				int skill = r.get<int>(0, 0);
				int deger = r.get<int>(1, 0);
				if (skill > 0 && deger >= enAz)
					liste.emplace_back(skill, std::min(deger, enCok));
			}
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, fmt::format("MykoGm::LoadSkillDelays({})", tablo).c_str());
	}
	return liste;
}
} // namespace

void LoadSkillDelays()
{
	const std::string tablo = R"SQL(
IF OBJECT_ID('dbo.MYKO_SKILL_GECIKME', 'U') IS NULL
CREATE TABLE dbo.MYKO_SKILL_GECIKME (
	nSkill int NOT NULL PRIMARY KEY,
	nGecikme int NOT NULL
);
)SQL";

	if (!DbCalistir(tablo, {}))
		return;

	// Bir kerelik varsayilan: okcu Multiple Shot (x515) ve Arrow Shower (x555) birbirine 0.3 sn'de kombolanir.
	// nSkill -1 satiri "eklendi" isaretidir; kullanici editorde degistirirse / silerse tekrar eklenmez.
	const std::string okcu = R"SQL(
IF NOT EXISTS (SELECT 1 FROM dbo.MYKO_SKILL_GECIKME WHERE nSkill = -1)
BEGIN
	INSERT INTO dbo.MYKO_SKILL_GECIKME (nSkill, nGecikme)
	SELECT MagicNum, 300 FROM MAGIC
	WHERE MagicNum % 1000 IN (515, 555) AND (MagicNum / 1000) % 100 IN (2, 7, 8)
		AND MagicNum NOT IN (SELECT nSkill FROM dbo.MYKO_SKILL_GECIKME);
	INSERT INTO dbo.MYKO_SKILL_GECIKME (nSkill, nGecikme) VALUES (-1, 1);
END
)SQL";
	DbCalistir(okcu, {});

	// Skill animasyon modu (skill editorunden): 1 = hazirlama suresi 0 olsa da hazirlama animasyonu oynar
	DbCalistir(R"SQL(
IF OBJECT_ID('dbo.MYKO_SKILL_ANIM', 'U') IS NULL
CREATE TABLE dbo.MYKO_SKILL_ANIM (
	nSkill int NOT NULL PRIMARY KEY,
	nMod int NOT NULL
);
)SQL",
		{});

	std::vector<std::pair<int, int>> animListe;
	try
	{
		auto conn = Baglanti();
		if (conn != nullptr)
		{
			nanodbc::result r = conn->CreateStatement("SELECT nSkill, nMod FROM MYKO_SKILL_ANIM").execute();
			while (r.next())
			{
				int skill = r.get<int>(0, 0);
				int mod   = std::clamp(r.get<int>(1, 0), 0, 255);
				if (skill > 0 && mod > 0)
					animListe.emplace_back(skill, mod);
			}
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::LoadSkillDelays(MYKO_SKILL_ANIM)");
	}

	// Skill sonrasi gorunmez bekleme (ms) ve animasyon hizi (%), skill editorunden. nSkill 1..4 = meslek varsayilani.
	// bekleme: 0 = gercekten beklemesiz (satir yoksa eski davranis)
	auto beklemeListe = TekDegerTablosuOku("MYKO_SKILL_BEKLEME", "nMs", 0, 10000);
	auto animHizListe = TekDegerTablosuOku("MYKO_SKILL_ANIMHIZ", "nYuzde", 10, 500);
	auto animSureListe = TekDegerTablosuOku("MYKO_SKILL_ANIMSURE", "nMs", 50, 10000);

	{
		std::lock_guard<std::mutex> lock(s_gecikmeLock);
		s_skillAnim     = std::move(animListe);
		s_skillBekleme  = std::move(beklemeListe);
		s_skillAnimHiz  = std::move(animHizListe);
		s_skillAnimSure = std::move(animSureListe);
	}

	int genel = MYKO_SKILL_GECIKME_VARSAYILAN;
	std::vector<std::pair<int, int>> liste;
	try
	{
		auto conn = Baglanti();
		if (conn == nullptr)
			return;

		nanodbc::result r = conn->CreateStatement("SELECT nSkill, nGecikme FROM MYKO_SKILL_GECIKME").execute();
		while (r.next())
		{
			int skill = r.get<int>(0, 0);
			int ms    = std::clamp(r.get<int>(1, 0), 0, 10000);
			if (skill == 0)
				continue; // eski genel skill arasi bekleme kaldirildi (kombo suresi varsayilani sabit 0.8 sn)
			else if (skill > 0)
				liste.emplace_back(skill, ms);
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoGm::LoadSkillDelays");
		return;
	}

	std::lock_guard<std::mutex> lock(s_gecikmeLock);
	s_genelGecikme = genel;
	s_skillGecikme = std::move(liste);
	spdlog::info("MykoGm: skill arasi bekleme genel={} ms, {} skille ozel", s_genelGecikme, s_skillGecikme.size());
}

void SkillDelays(int& genel, std::vector<std::pair<int, int>>& liste)
{
	std::lock_guard<std::mutex> lock(s_gecikmeLock);
	genel = s_genelGecikme;
	liste = s_skillGecikme;
}

void SkillAnimModes(std::vector<std::pair<int, int>>& liste)
{
	std::lock_guard<std::mutex> lock(s_gecikmeLock);
	liste = s_skillAnim;
}

void SkillBeklemeVeAnimHiz(std::vector<std::pair<int, int>>& bekleme, std::vector<std::pair<int, int>>& animHiz,
	std::vector<std::pair<int, int>>& animSure)
{
	std::lock_guard<std::mutex> lock(s_gecikmeLock);
	bekleme  = s_skillBekleme;
	animHiz  = s_skillAnimHiz;
	animSure = s_skillAnimSure;
}

} // namespace MykoGm

} // namespace Ebenezer
