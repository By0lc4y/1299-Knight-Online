// MykoSistem.cpp: Kral, esya kiralama, Delos kale kusatmasi, klan pelerini + ittifak, donusum.
//
// 1299 (OpenKO 1298) istemcisinde bu sistemlerin penceresi yoktu. Hepsi tek bir "sunucunun tarif
// ettigi pencere" ile calisir: sunucu baslik, metin, satirlar (istege bagli esya ikonu), dugmeler ve
// istege bagli bir yazi kutusu gonderir; istemci (src/Client/WarFare/MykoPencere.cpp) cizer ve
// tiklanani geri yollar. Pencereler sohbetten acilir (tus atamasi yok):
//   +kral  +kira  +kale  +klan  +donusum  ve  +ic <mesaj> (ittifak sohbeti)
//
// Paketler (WIZ_MYKO_PENCERE = 0x7E)
//   sunucu -> istemci
//     1 AC       u16 pencere, str2 baslik, str2 metin, u8 n, n x (u32 id, u32 esya, str2 yazi, u32 renk),
//                u8 m, m x (u32 id, str2 etiket), u8 giris (0 yok / 1 sayi / 2 yazi), str2 giris ipucu
//     2 KAPAT    -
//     3 BILGI    str2 yazi (bos = gizle), u32 renk          (ekranin ustunde kalan yazi: kale sayaci)
//     4 UNVAN    u16 n, n x (str2 ad, str2 unvan, u32 renk) (nickin ustunde: [Kral], [Kale Lordu])
//     5 PELERIN  u16 n, n x (u16 klan, u16 pelerin)         (klan -> pelerin deseni 1..12)
//     6 DONUSUM  u16 oyuncu, u16 resim (0 = bitti), u16 boy (%)
//     7 SIMGE    u16 klan, u16 bayt (0 = simge yok), bayt x u8   (32x32 ARGB1555 klan simgesi)
//   istemci -> sunucu
//     1 TIK      u16 pencere, u32 dugme ya da satir id, str2 yazi kutusu
//     8 SECIM    u16 npc, str2 baslik, u8 n, n x str2  (NPC konusma menusu; secim WIZ_SELECT_MSG ile doner)
//   istemci -> sunucu (devam)
//     2 SIMGE    u16 kenar (32), kenar*kenar x u16 ARGB1555   (Sarvice > Register Knights Symbol > Yukle)
//
// Pelerin (orijinal 1299 gibi):
//   Knight Clerk (NPC_CLAN): eski konusma + "Exchanging the cape key" (Brain of Centaur + 10m, grade 3+)
//     -> baslangic pelerini (siyah desensiz, kod 1).
//   Sarvice [Cape Merchant] (NPC_MARK, eski adi Sabice/Habice [Mantle]): Cape / Register Knights Symbol /
//     Walk away. Renk degistirmek icin Brain of Centaur gerekmez, sadece gold + grade 3.
//   Klan grade 4-5'e duserse pelerin gorunmez, 3 ve ustune cikinca yine gorunur.
//   Pelerin kodu = desen * 100 + renk (orijinal Data\Cloak.tbl gibi), 999 = baslangic pelerini (cloak_basic).
//   Renkler (Item\cloak_c_XX): 1 siyah, 2 acik mavi, 3 kirmizi, 4 mor, 5 yesil, 7 mavi, 8 turuncu.
//   Desenler (Item\cloak_M_XX): 1..5.
//
// gameserver.ini [MYKO] ayarlari docs/GM_Komutlari.txt icinde yazili (KRAL_*, KIRA_*, KALE_*,
// PELERIN_*, ITTIFAK_*, DONUSUM_*). Hicbiri yazilmasa da varsayilanlarla calisir.

#include "pch.h"
#include "MykoSistem.h"
#include "Define.h"
#include "EbenezerApp.h"
#include "Knights.h"
#include "Npc.h"
#include "User.h"

#include <db-library/ConnectionManager.h>
#include <db-library/PoolConnection.h>
#include <db-library/utils.h>
#include <nanodbc/nanodbc.h>

#include <shared/DateTime.h>
#include <shared/Ini.h>
#include <shared/packets.h>
#include <shared/StringUtils.h>
#include <shared-server/utilities.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace Ebenezer
{

namespace
{

// ---- paket ----
enum : uint8_t
{
	P_AC      = 1,
	P_KAPAT   = 2,
	P_BILGI   = 3,
	P_UNVAN   = 4,
	P_PELERIN = 5,
	P_DONUSUM = 6,
	P_SIMGE   = 7,
	P_SECIM   = 8,
	P_DUKKAN  = 9  // u8 tur: 1 pelerin magazasi (co_KnightsMantleShop), 2 simge kaydi (co_knights_crest)
};

enum : uint8_t
{
	P_TIK          = 1,
	P_SIMGE_YUKLE  = 2,
	P_PELERIN_AL   = 3, // i16 pelerin kodu (pelerin magazasi > Buy)
	P_ANAHTAR_AL   = 4  // pelerin magazasi > Ticket Exchange (pelerin anahtari)
};

constexpr int SIMGE_KENAR = 32;
constexpr int SIMGE_BAYT  = SIMGE_KENAR * SIMGE_KENAR * 2;

// ---- pencereler ----
enum : uint16_t
{
	W_KRAL             = 1,
	W_KRAL_DUYURU      = 2,
	W_KRAL_EXP         = 3,
	W_KRAL_HAVA        = 4,
	W_KRAL_ODUL        = 5,

	W_KIRA             = 20,
	W_KIRA_DETAY       = 21,
	W_KIRA_VER         = 22,
	W_KIRA_FIYAT       = 23,
	W_KIRA_SURE        = 24,
	W_KIRA_ALDIKLARIM  = 25,
	W_KIRA_VERDIKLERIM = 26,

	W_KALE             = 40,

	W_KLAN             = 60,
	W_KLAN_DAVET       = 62,
	W_KLAN_SIMGE       = 64, // istemci bu penceredeki 1. dugmede simge.bmp'yi yollar

	W_DONUSUM          = 80
};

constexpr uint32_t C_YAZI    = 0xffe8e0d0;
constexpr uint32_t C_ALTIN   = 0xffffd27a;
constexpr uint32_t C_YESIL   = 0xff80e080;
constexpr uint32_t C_KIRMIZI = 0xffff8080;
constexpr uint32_t C_SOLUK   = 0xff9a8f80;
constexpr uint32_t C_MOR     = 0xffd0a0ff;

constexpr uint32_t GERI          = 900;    // "Geri" dugmesi (satir id'leriyle cakismasin)
constexpr uint32_t KIRA_SATIR    = 100000; // kira satirlari: KIRA_SATIR + kayit no
constexpr uint32_t SATIR_100     = 100;    // canta / donusum satirlari

constexpr int TRANSFORMATION_GEM = 379091000;
constexpr long DB_SURE           = 10;
constexpr int GOLD_SINIR         = 2100000000;

// ---- ayarlar ----
struct Ayar
{
	bool KralAcik             = true;
	std::vector<int> KralGunleri { 0 };
	int KralSaat              = 19;
	int KralAdayDk            = 60;
	int KralOyDk              = 60;
	int KralAdaySeviye        = 30;
	int KralOySeviye          = 10;
	int KralVergi             = 10;
	int KralExpEnCok          = 50;
	int KralExpBeklemeSaat    = 6;

	bool KiraAcik             = true;
	int KiraEnCokSaat         = 168;

	bool KaleAcik             = true;
	std::vector<int> KaleGunleri { 0 };
	int KaleSaat              = 21;
	int KaleDakika            = 0;
	int KaleSureDk            = 60;
	int KaleBekciMob          = 2423;
	int KaleX                 = 512;
	int KaleZ                 = 512;
	int KaleGirisX            = 512;
	int KaleGirisZ            = 480;
	int KaleBekciSn           = 60;
	int KaleOdulGold          = 1000000;
	int KaleOdulNp            = 500;
	int KaleSeviye            = 30;

	int AnahtarFiyat          = 10000000;  // Knight Clerk: Exchanging the cape key
	int AnahtarEsya           = 910045000; // Brain of Centaur
	int AnahtarEsyaAdet       = 1;
	int PelerinGrade          = 3;         // pelerin icin klan grade en az bu (1 en iyi); asagisinda gorunmez
	bool PelerinSadeceKnights = false;     // true = sadece Knights (onayli) klanlar
	std::map<int, int> PelerinFiyatlari;   // kod -> gold (ini: PELERIN_FIYAT_<kod>)
	int SimgeFiyat            = 5000000; // orijinal ekran: "Registering the Knights symbol will cost 5,000,000 Coins"
	int SimgeEsya             = 0;
	int SimgeEsyaAdet         = 1;
	int SimgeGrade            = 0;
	bool SimgeSadeceKnights   = false;
	int NpcMesafe             = 15;
	int IttifakEnCok          = 4;

	bool DonusumAcik          = true;
	int DonusumGold           = 50000;
};

Ayar s_ayar;

std::recursive_mutex s_kilit;
EbenezerApp* s_main = nullptr;
bool s_dbHazir      = false;

// ---- genel yardimcilar ----
int64_t Simdi()
{
	return static_cast<int64_t>(std::time(nullptr));
}

std::string Kucuk(std::string s)
{
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

bool AyniAd(const std::string& a, const std::string& b)
{
	return !a.empty() && Kucuk(a) == Kucuk(b);
}

std::string Ad(const CUser* u)
{
	return u->m_pUserData->m_id;
}

std::string Para(int64_t v)
{
	std::string s = std::to_string(v < 0 ? -v : v);
	std::string out;
	int sayac = 0;
	for (auto it = s.rbegin(); it != s.rend(); ++it)
	{
		if (sayac > 0 && sayac % 3 == 0)
			out.push_back('.');
		out.push_back(*it);
		sayac++;
	}
	if (v < 0)
		out.push_back('-');
	std::reverse(out.begin(), out.end());
	return out;
}

int64_t Sayi(const std::string& s, int64_t varsayilan = 0)
{
	try
	{
		size_t n = 0;
		long long v = std::stoll(s, &n);
		return n > 0 ? static_cast<int64_t>(v) : varsayilan;
	}
	catch (...)
	{
		return varsayilan;
	}
}

std::string Kirp(const std::string& s, size_t n)
{
	return s.size() > n ? s.substr(0, n) : s;
}

std::string UlkeAdi(int ulke)
{
	return ulke == NATION_KARUS ? "Karus" : (ulke == NATION_ELMORAD ? "El Morad" : "?");
}

std::string Sure(int64_t sn)
{
	if (sn < 0)
		sn = 0;
	if (sn >= 3600)
		return fmt::format("{} sa {} dk", sn / 3600, (sn % 3600) / 60);
	return fmt::format("{} dk", (sn + 59) / 60);
}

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
				int64_t g = Sayi(parca, -1);
				if (g >= 0 && g <= 6)
					gunler.push_back(static_cast<int>(g));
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

std::string GunAdi(int g)
{
	static const char* const adlar[] = { "Pazar", "Pazartesi", "Sali", "Carsamba", "Persembe", "Cuma",
		"Cumartesi" };
	return (g >= 0 && g <= 6) ? adlar[g] : "?";
}

std::string Gunler(const std::vector<int>& v)
{
	std::string s;
	for (int g : v)
		s += (s.empty() ? "" : ", ") + GunAdi(g);
	return s.empty() ? "-" : s;
}

std::vector<std::shared_ptr<CUser>> Oyuncular(EbenezerApp* main)
{
	std::vector<std::shared_ptr<CUser>> liste;
	const int socketCount = main->GetUserSocketCount();
	for (int i = 0; i < socketCount; i++)
	{
		auto pUser = main->GetUserPtrUnchecked(i);
		if (pUser != nullptr && pUser->GetState() == CONNECTION_STATE_GAMESTART)
			liste.push_back(pUser);
	}
	return liste;
}

std::shared_ptr<CUser> OyuncuBul(EbenezerApp* main, const std::string& ad)
{
	if (ad.empty())
		return nullptr;
	for (auto& u : Oyuncular(main))
		if (AyniAd(Ad(u.get()), ad))
			return u;
	return nullptr;
}

void Yaz(CUser* u, const std::string& s)
{
	if (u != nullptr)
		u->SendGmFeedback(s);
}

void SohbetGonder(EbenezerApp* main, uint8_t tur, const std::string& ad, const std::string& metin, int ulke,
	CUser* tekKisi = nullptr)
{
	char buf[1024] {};
	int idx = 0;
	SetByte(buf, WIZ_CHAT, idx);
	SetByte(buf, tur, idx);
	SetByte(buf, 0, idx);
	SetShort(buf, -1, idx);
	SetString1(buf, Kirp(ad, 40), idx);
	SetString2(buf, Kirp(metin, 500), idx);
	if (tekKisi != nullptr)
		tekKisi->Send(buf, idx);
	else
		main->Send_All(buf, idx, nullptr, ulke);
}

void Duyur(EbenezerApp* main, const std::string& metin, int ulke = 0)
{
	SohbetGonder(main, PUBLIC_CHAT, "", metin, ulke);
}

// ---- veritabani ----
std::shared_ptr<db::PoolConnection> Baglanti()
{
	return db::ConnectionManager::CreatePoolConnection(modelUtil::DbType::GAME, DB_SURE);
}

bool Calistir(const std::string& sql, const std::vector<std::string>& params)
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
		(void) res;
		return true;
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoSistem::Calistir");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoSistem::Calistir: {}", ex.what());
	}
	return false;
}

std::vector<std::vector<std::string>> Satirlar(
	const std::string& sql, const std::vector<std::string>& params, int sutun)
{
	std::vector<std::vector<std::string>> rows;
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
			std::vector<std::string> r;
			for (int c = 0; c < sutun; c++)
			{
				std::string v = res.get<std::string>(static_cast<short>(c), std::string());
				rtrim(v);
				r.push_back(v);
			}
			rows.push_back(std::move(r));
		}
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoSistem::Satirlar");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoSistem::Satirlar: {}", ex.what());
	}
	return rows;
}

std::string S(int64_t v)
{
	return std::to_string(v);
}

// ---- pencere ----
struct Satir
{
	uint32_t Id   = 0;
	uint32_t Esya = 0;
	std::string Yazi;
	uint32_t Renk = C_YAZI;
};

struct Dugme
{
	uint32_t Id = 0;
	std::string Etiket;
};

struct Pencere
{
	uint16_t No = 0;
	std::string Baslik;
	std::string Metin;
	std::vector<Satir> Satirlar;
	std::vector<Dugme> Dugmeler;
	uint8_t Giris = 0;
	std::string Ipucu;

	void Satir_(uint32_t id, uint32_t esya, const std::string& yazi, uint32_t renk = C_YAZI)
	{
		Satirlar.push_back({ id, esya, yazi, renk });
	}

	void Dugme_(uint32_t id, const std::string& etiket)
	{
		Dugmeler.push_back({ id, etiket });
	}
};

void PencereGonder(CUser* u, const Pencere& p)
{
	if (u == nullptr)
		return;

	std::vector<char> buf(MAX_PACKET_SIZE - 128, 0);
	int idx = 0;
	SetByte(buf.data(), WIZ_MYKO_PENCERE, idx);
	SetByte(buf.data(), P_AC, idx);
	SetShort(buf.data(), p.No, idx);
	SetString2(buf.data(), Kirp(p.Baslik, 60), idx);
	SetString2(buf.data(), Kirp(p.Metin, 1200), idx);

	const size_t n = std::min<size_t>(p.Satirlar.size(), 40);
	SetByte(buf.data(), static_cast<uint8_t>(n), idx);
	for (size_t i = 0; i < n; i++)
	{
		const Satir& s = p.Satirlar[i];
		SetDWORD(buf.data(), s.Id, idx);
		SetDWORD(buf.data(), s.Esya, idx);
		SetString2(buf.data(), Kirp(s.Yazi, 90), idx);
		SetDWORD(buf.data(), s.Renk, idx);
	}

	const size_t m = std::min<size_t>(p.Dugmeler.size(), 8);
	SetByte(buf.data(), static_cast<uint8_t>(m), idx);
	for (size_t i = 0; i < m; i++)
	{
		SetDWORD(buf.data(), p.Dugmeler[i].Id, idx);
		SetString2(buf.data(), Kirp(p.Dugmeler[i].Etiket, 30), idx);
	}

	SetByte(buf.data(), p.Giris, idx);
	SetString2(buf.data(), Kirp(p.Ipucu, 80), idx);
	u->Send(buf.data(), idx);
}

void PencereKapat(CUser* u)
{
	char buf[8] {};
	int idx = 0;
	SetByte(buf, WIZ_MYKO_PENCERE, idx);
	SetByte(buf, P_KAPAT, idx);
	u->Send(buf, idx);
}

void BilgiGonder(CUser* u, const std::string& yazi, uint32_t renk)
{
	char buf[256] {};
	int idx = 0;
	SetByte(buf, WIZ_MYKO_PENCERE, idx);
	SetByte(buf, P_BILGI, idx);
	SetString2(buf, Kirp(yazi, 150), idx);
	SetDWORD(buf, renk, idx);
	u->Send(buf, idx);
}

// Oyuncunun pencereler arasi secimleri
struct Baglam
{
	int KiraSecili  = 0;
	int KiraSlot    = -1;
	int KiraEsya    = 0;
	int64_t KiraFiyat = 0;
};

std::map<std::string, Baglam> s_baglam;

Baglam& BaglamAl(CUser* u)
{
	return s_baglam[Kucuk(Ad(u))];
}

// ============================================================================================
// Kral
// ============================================================================================

struct Kral
{
	std::string Ad;
	int64_t Hazine   = 0;
	int ExpYuzde     = 0;
	int64_t ExpBitis = 0;
	int64_t ExpSon   = 0;
	bool Kirli       = false;
	int64_t SonDuyuru = 0;
	int64_t SonHava   = 0;
};

struct Aday
{
	std::string Ad;
	int Oy = 0;
};

Kral s_kral[3];
int s_secimFaz            = 0; // 0 yok, 1 aday kaydi, 2 oylama
int64_t s_secimFazBitis   = 0;
int s_secimAnahtar        = -1;
std::vector<Aday> s_adaylar[3];
std::set<std::string> s_oyVerenler; // hesap adi (kucuk)

bool UlkeGecerli(int u)
{
	return u == NATION_KARUS || u == NATION_ELMORAD;
}

bool KralMi(CUser* u)
{
	const int ulke = u->m_pUserData->m_bNation;
	return UlkeGecerli(ulke) && AyniAd(s_kral[ulke].Ad, Ad(u));
}

void KralKaydet(int ulke)
{
	if (!s_dbHazir || !UlkeGecerli(ulke))
		return;
	const Kral& k = s_kral[ulke];
	Calistir("UPDATE MYKO_KRAL SET strKral = ?, nHazine = CAST(? AS bigint), nExpYuzde = CAST(? AS int), "
			 "nExpBitis = CAST(? AS bigint), nExpSon = CAST(? AS bigint) WHERE bNation = CAST(? AS tinyint); "
			 "IF @@ROWCOUNT = 0 INSERT INTO MYKO_KRAL (bNation, strKral, nHazine, nExpYuzde, nExpBitis, nExpSon) "
			 "VALUES (CAST(? AS tinyint), ?, CAST(? AS bigint), CAST(? AS int), CAST(? AS bigint), CAST(? AS bigint))",
		{ k.Ad, S(k.Hazine), S(k.ExpYuzde), S(k.ExpBitis), S(k.ExpSon), S(ulke), S(ulke), k.Ad, S(k.Hazine),
			S(k.ExpYuzde), S(k.ExpBitis), S(k.ExpSon) });
	s_kral[ulke].Kirli = false;
}

// ============================================================================================
// Kale (Delos)
// ============================================================================================

int s_kaleFaz            = 0; // 0 kapali, 1 kusatma
int64_t s_kaleBitis      = 0;
int s_kaleAnahtar        = -1;
int16_t s_kaleTutan      = 0;
int16_t s_kaleSahip      = 0;
int64_t s_kaleSahipTarih = 0;
bool s_kaleBekciVar      = false;
int64_t s_kaleBekciDogma = 0;

std::string KlanAdi(EbenezerApp* main, int16_t id)
{
	if (id <= 0)
		return "";
	CKnights* k = main->GetKnightsPtr(id);
	return k != nullptr ? std::string(k->m_strName) : std::string();
}

void KaleKaydet()
{
	if (!s_dbHazir)
		return;
	Calistir("UPDATE MYKO_KALE SET sKlan = CAST(? AS smallint), nTarih = CAST(? AS bigint) WHERE nId = 1; "
			 "IF @@ROWCOUNT = 0 INSERT INTO MYKO_KALE (nId, sKlan, nTarih) VALUES (1, CAST(? AS smallint), "
			 "CAST(? AS bigint))",
		{ S(s_kaleSahip), S(s_kaleSahipTarih), S(s_kaleSahip), S(s_kaleSahipTarih) });
}

// ============================================================================================
// Klan pelerini + ittifak
// ============================================================================================

struct Klan
{
	int16_t Pelerin = 0;  // pelerin kodu (bkz. dosya basi), 0 = yok
	int16_t Ittifak = 0;  // lider klanin id'si (lider icin kendisi), 0 = ittifak yok
	bool Anahtar    = false; // Knight Clerk'te pelerin anahtari bir kez degistirildi
	std::string Simge;    // SIMGE_BAYT bayt (ARGB1555), bos = yok
};

std::map<int16_t, Klan> s_klanlar;
std::map<int16_t, std::pair<int16_t, int64_t>> s_davetler; // davet edilen klan -> (lider klan, zaman)

// ---- pelerin turleri ----
struct PelerinRenk
{
	int Renk;           // Item\cloak_c_XX
	const char* Ad;
	int Duz;            // desensiz fiyat (0 = satilmaz)
	int Desenli;        // desenli fiyat
};

const PelerinRenk PELERIN_RENKLERI[] = {
	{ 5, "Green", 100000000, 110000000 },
	{ 3, "Red", 120000000, 130000000 },
	{ 7, "Blue", 110000000, 120000000 },
	{ 4, "Purple", 100000000, 110000000 },
	{ 8, "Orange", 120000000, 130000000 },
	{ 2, "Light Blue", 120000000, 130000000 },
	{ 1, "Black", 0, 20000000 },
};

constexpr int PELERIN_BASLANGIC = 999; // siyah desensiz baslangic pelerini (Knight Clerk), cloak_basic
constexpr int DESEN             = 100;
constexpr int DESEN_SAYISI      = 5;   // Item\cloak_M_01..05

const PelerinRenk* RenkBul(int renk)
{
	for (const auto& r : PELERIN_RENKLERI)
		if (r.Renk == renk)
			return &r;
	return nullptr;
}

bool PelerinGecerli(int kod)
{
	return kod == PELERIN_BASLANGIC || (kod > 0 && kod / DESEN <= DESEN_SAYISI && RenkBul(kod % DESEN) != nullptr);
}

// 0 = satilmaz
int PelerinFiyati(int kod);

void KlanKaydet(int16_t id)
{
	if (!s_dbHazir || id <= 0)
		return;
	const Klan& k = s_klanlar[id];
	Calistir("UPDATE MYKO_KLAN SET sPelerin = CAST(? AS smallint), sIttifak = CAST(? AS smallint) WHERE IDNum = "
			 "CAST(? AS smallint); IF @@ROWCOUNT = 0 INSERT INTO MYKO_KLAN (IDNum, sPelerin, sIttifak) VALUES "
			 "(CAST(? AS smallint), CAST(? AS smallint), CAST(? AS smallint))",
		{ S(k.Pelerin), S(k.Ittifak), S(id), S(id), S(k.Pelerin), S(k.Ittifak) });
	Calistir("UPDATE MYKO_KLAN SET bAnahtar = CAST(? AS tinyint) WHERE IDNum = CAST(? AS smallint)",
		{ S(k.Anahtar ? 1 : 0), S(id) });
}

std::string PelerinAdi(int kod)
{
	if (kod <= 0)
		return "none";
	if (kod == PELERIN_BASLANGIC)
		return "Black (starting cape)";
	const PelerinRenk* r = RenkBul(kod % DESEN);
	if (r == nullptr)
		return fmt::format("Cape {}", kod);
	return kod >= DESEN ? fmt::format("{} with pattern {}", r->Ad, kod / DESEN) : std::string(r->Ad);
}

int PelerinFiyati(int kod)
{
	if (kod == PELERIN_BASLANGIC || !PelerinGecerli(kod))
		return 0;
	const int renk   = kod % DESEN;
	const bool desen = kod >= DESEN;
	// ini: PELERIN_FIYAT_<renk> (duz), PELERIN_FIYAT_<100 + renk> (desenli, butun desenler ayni)
	auto it = s_ayar.PelerinFiyatlari.find(desen ? DESEN + renk : renk);
	if (it != s_ayar.PelerinFiyatlari.end())
		return it->second;
	const PelerinRenk* r = RenkBul(renk);
	return r == nullptr ? 0 : (desen ? r->Desenli : r->Duz);
}

// Klanin pelerini gorunur mu (grade 3 ve ustu; 1 en iyi)
bool GradeYeterli(EbenezerApp* main, int16_t id)
{
	CKnights* pK = main->GetKnightsPtr(id);
	if (pK == nullptr)
		return false;
	return s_ayar.PelerinGrade <= 0 || pK->m_byGrade <= s_ayar.PelerinGrade;
}

std::string Hex(const std::string& b)
{
	static const char* H = "0123456789ABCDEF";
	std::string s;
	s.reserve(b.size() * 2);
	for (unsigned char c : b)
	{
		s += H[c >> 4];
		s += H[c & 15];
	}
	return s;
}

std::string HexCoz(const std::string& s)
{
	auto d = [](char c) -> int
	{
		if (c >= '0' && c <= '9')
			return c - '0';
		if (c >= 'A' && c <= 'F')
			return c - 'A' + 10;
		if (c >= 'a' && c <= 'f')
			return c - 'a' + 10;
		return 0;
	};
	std::string b;
	for (size_t i = 0; i + 1 < s.size(); i += 2)
		b += static_cast<char>((d(s[i]) << 4) | d(s[i + 1]));
	return b;
}

void SimgeKaydet(int16_t id)
{
	if (!s_dbHazir || id <= 0)
		return;
	KlanKaydet(id);
	const Klan& k = s_klanlar[id];
	Calistir("UPDATE MYKO_KLAN SET strSimge = ? WHERE IDNum = CAST(? AS smallint)", { Hex(k.Simge), S(id) });
}

void SimgeGonder(EbenezerApp* main, CUser* tek, int16_t id)
{
	const Klan& k = s_klanlar[id];
	const int n   = k.Simge.size() == SIMGE_BAYT ? SIMGE_BAYT : 0;
	std::vector<char> buf(16 + n, 0);
	int idx = 0;
	SetByte(buf.data(), WIZ_MYKO_PENCERE, idx);
	SetByte(buf.data(), P_SIMGE, idx);
	SetShort(buf.data(), id, idx);
	SetShort(buf.data(), n, idx);
	if (n > 0)
	{
		memcpy(buf.data() + idx, k.Simge.data(), n);
		idx += n;
	}
	if (tek != nullptr)
		tek->Send(buf.data(), idx);
	else
		main->Send_All(buf.data(), idx);
}

int16_t EtkinPelerin(int16_t id)
{
	auto it = s_klanlar.find(id);
	if (it == s_klanlar.end())
		return 0;
	if (it->second.Ittifak > 0 && it->second.Ittifak != id)
	{
		auto lider = s_klanlar.find(it->second.Ittifak);
		if (lider != s_klanlar.end() && lider->second.Pelerin > 0)
			return lider->second.Pelerin;
	}
	return it->second.Pelerin;
}

std::vector<int16_t> IttifakUyeleri(int16_t lider)
{
	std::vector<int16_t> v;
	if (lider <= 0)
		return v;
	for (auto& [id, k] : s_klanlar)
		if (k.Ittifak == lider)
			v.push_back(id);
	return v;
}

void PelerinListesiGonder(EbenezerApp* main, CUser* tek)
{
	std::vector<std::pair<int16_t, int16_t>> liste;
	for (auto& [id, k] : s_klanlar)
	{
		(void) k;
		int16_t p = EtkinPelerin(id);
		if (p > 0 && GradeYeterli(main, id)) // grade 4-5: pelerin gecici olarak gorunmez
			liste.emplace_back(id, p);
	}
	if (liste.size() > 1500)
		liste.resize(1500);

	// grade guncellemesinden sonra: degismediyse herkese tekrar yollama
	static std::vector<std::pair<int16_t, int16_t>> s_son;
	if (tek == nullptr && main != nullptr)
	{
		if (liste == s_son && !s_son.empty())
			return;
		s_son = liste;
	}

	std::vector<char> buf(16 + liste.size() * 4, 0);
	int idx = 0;
	SetByte(buf.data(), WIZ_MYKO_PENCERE, idx);
	SetByte(buf.data(), P_PELERIN, idx);
	SetShort(buf.data(), static_cast<int>(liste.size()), idx);
	for (auto& [k, p] : liste)
	{
		SetShort(buf.data(), k, idx);
		SetShort(buf.data(), p, idx);
	}

	if (tek != nullptr)
		tek->Send(buf.data(), idx);
	else
		main->Send_All(buf.data(), idx);
}

// ============================================================================================
// Unvanlar (nickin ustu)
// ============================================================================================

void UnvanGonder(EbenezerApp* main, CUser* tek)
{
	struct U
	{
		std::string Ad, Unvan;
		uint32_t Renk;
	};
	std::vector<U> liste;
	if (!s_kral[NATION_KARUS].Ad.empty())
		liste.push_back({ s_kral[NATION_KARUS].Ad, "[Karus Krali]", C_ALTIN });
	if (!s_kral[NATION_ELMORAD].Ad.empty())
		liste.push_back({ s_kral[NATION_ELMORAD].Ad, "[El Morad Krali]", C_ALTIN });
	if (s_kaleSahip > 0)
	{
		CKnights* k = main->GetKnightsPtr(s_kaleSahip);
		if (k != nullptr && k->m_strChief[0] != '\0')
			liste.push_back({ k->m_strChief, "[Delos Lordu]", C_MOR });
	}

	char buf[512] {};
	int idx = 0;
	SetByte(buf, WIZ_MYKO_PENCERE, idx);
	SetByte(buf, P_UNVAN, idx);
	SetShort(buf, static_cast<int>(liste.size()), idx);
	for (const U& u : liste)
	{
		SetString2(buf, Kirp(u.Ad, 21), idx);
		SetString2(buf, u.Unvan, idx);
		SetDWORD(buf, u.Renk, idx);
	}

	if (tek != nullptr)
		tek->Send(buf, idx);
	else
		main->Send_All(buf, idx);
}

// ============================================================================================
// Donusum
// ============================================================================================

struct Donusum
{
	int Magic  = 0;
	std::string Ad;
	int Boy    = 100;
	int Resim  = 0;
	int Sure   = 0;
	int Seviye = 1;
};

std::vector<Donusum> s_donusumler;

// ============================================================================================
// Kiralama
// ============================================================================================

struct Kira
{
	int Id = 0;
	std::string Sahip;
	std::string Kiraci;
	int Esya         = 0;
	int16_t Dur      = 0;
	int64_t Serial   = 0;
	int Fiyat        = 0;
	int Saat         = 0;
	int64_t Bitis    = 0;
	int Durum        = 0; // 0 ilanda, 1 kirada, 2 sahibine donecek, 3 bitti
	int Bekleyen     = 0; // sahibe verilecek gold (cevrimdisiyken kiralandi)
};

std::map<int, Kira> s_kiralar;

void KiraKaydet(const Kira& k)
{
	if (!s_dbHazir)
		return;
	if (k.Durum >= 3 && k.Bekleyen <= 0)
	{
		Calistir("DELETE FROM MYKO_KIRALIK WHERE nId = CAST(? AS int)", { S(k.Id) });
		return;
	}
	Calistir("UPDATE MYKO_KIRALIK SET strKiraci = ?, nBitis = CAST(? AS bigint), bDurum = CAST(? AS tinyint), "
			 "nBekleyenGold = CAST(? AS int) WHERE nId = CAST(? AS int)",
		{ k.Kiraci, S(k.Bitis), S(k.Durum), S(k.Bekleyen), S(k.Id) });
}

bool KiradaMi(int64_t serial)
{
	if (serial == 0)
		return false;
	for (auto& [id, k] : s_kiralar)
	{
		(void) id;
		if (k.Durum == 1 && k.Serial == serial)
			return true;
	}
	return false;
}

// Oyuncunun cantasindaki / ustundeki bu seri numarali esyayi bulur (m_sItemArray sirasi), yoksa -1
int SeriBul(CUser* u, int esya, int64_t serial)
{
	for (int i = 0; i < SLOT_MAX + HAVE_MAX; i++)
	{
		const _ITEM_DATA& d = u->m_pUserData->m_sItemArray[i];
		if (d.nNum == esya && d.nSerialNum == serial)
			return i;
	}
	return -1;
}

} // namespace

// ============================================================================================
// CUser yardimcilari (User.h'de bildirildi)
// ============================================================================================

void CUser::MykoEsyaPaketi(uint8_t bolge, int yer, int esya, int adet, int dur, bool yeni)
{
	char b[64] {};
	int i = 0;
	SetByte(b, WIZ_ITEM_COUNT_CHANGE, i);
	SetShort(b, 1, i);
	SetByte(b, bolge, i);
	SetByte(b, static_cast<uint8_t>(yer), i);
	SetDWORD(b, esya, i);
	SetDWORD(b, adet, i);
	SetByte(b, yeni ? ITEM_COUNT_CHANGE_NEW : ITEM_COUNT_CHANGE_EXISTING, i);
	SetShort(b, dur, i);
	Send(b, i);
}

bool CUser::MykoEsyaVer(int esya, int16_t dur, int64_t serial)
{
	const int yer = GetEmptySlot(esya, 0);
	if (yer < 0 || yer >= HAVE_MAX)
		return false;

	_ITEM_DATA& d = m_pUserData->m_sItemArray[SLOT_MAX + yer];
	if (d.nNum != 0)
		return false;

	d.nNum           = esya;
	d.sDuration      = dur;
	d.sCount         = 1;
	d.byFlag         = 0;
	d.sTimeRemaining = 0;
	d.nSerialNum     = serial;

	SendItemWeight();
	MykoEsyaPaketi(1, yer, esya, 1, dur, true);
	return true;
}

void CUser::MykoEsyaSil(int arrayIndex)
{
	if (arrayIndex < 0 || arrayIndex >= SLOT_MAX + HAVE_MAX)
		return;

	_ITEM_DATA& d    = m_pUserData->m_sItemArray[arrayIndex];
	const int esya   = d.nNum;
	d.nNum           = 0;
	d.sDuration      = 0;
	d.sCount         = 0;
	d.byFlag         = 0;
	d.sTimeRemaining = 0;
	d.nSerialNum     = 0;

	if (arrayIndex < SLOT_MAX)
	{
		MykoEsyaPaketi(0, arrayIndex, esya, 0, 0, false);
		SetSlotItemValue();
		SetUserAbility();

		char sendBuffer[128] {};
		int sendIndex = 0;
		SetByte(sendBuffer, WIZ_ITEM_MOVE, sendIndex);
		SetByte(sendBuffer, 0x01, sendIndex);
		SetShort(sendBuffer, m_sTotalHit, sendIndex);
		SetShort(sendBuffer, m_sTotalAc, sendIndex);
		SetShort(sendBuffer, GetCurrentWeightForClient(), sendIndex);
		SetShort(sendBuffer, m_iMaxHp, sendIndex);
		SetShort(sendBuffer, m_iMaxMp, sendIndex);
		SetShort(sendBuffer, m_sItemStr + m_sStrAmount, sendIndex);
		SetShort(sendBuffer, m_sItemSta + m_sStaAmount, sendIndex);
		SetShort(sendBuffer, m_sItemDex + m_sDexAmount, sendIndex);
		SetShort(sendBuffer, m_sItemIntel + m_sIntelAmount, sendIndex);
		SetShort(sendBuffer, m_sItemCham + m_sChaAmount, sendIndex);
		SetShort(sendBuffer, m_bFireR, sendIndex);
		SetShort(sendBuffer, m_bColdR, sendIndex);
		SetShort(sendBuffer, m_bLightningR, sendIndex);
		SetShort(sendBuffer, m_bMagicR, sendIndex);
		SetShort(sendBuffer, m_bDiseaseR, sendIndex);
		SetShort(sendBuffer, m_bPoisonR, sendIndex);
		Send(sendBuffer, sendIndex);

		UserLookChange(arrayIndex, 0, 0);
	}
	else
	{
		MykoEsyaPaketi(1, arrayIndex - SLOT_MAX, esya, 0, 0, false);
	}

	SendItemWeight();
}

void CUser::MykoDonusumGonder(CUser* pAlici)
{
	char buf[16] {};
	int idx = 0;
	SetByte(buf, WIZ_MYKO_PENCERE, idx);
	SetByte(buf, P_DONUSUM, idx);
	SetShort(buf, _socketId, idx);
	SetShort(buf, m_sMykoDonusum, idx);
	SetShort(buf, m_sMykoDonusumBoy, idx);

	if (pAlici != nullptr)
		pAlici->Send(buf, idx);
	else
		m_pMain->Send_Region(buf, idx, m_pUserData->m_bZone, m_RegionX, m_RegionZ);
}

void CUser::MykoDonusumBitir()
{
	if (m_sMykoDonusum == 0)
		return;

	m_sMykoDonusum      = 0;
	m_sMykoDonusumBoy   = 100;
	m_fMykoDonusumBitis = 0.0;
	MykoDonusumGonder(nullptr);
	Send2AI_UserUpdateInfo();
	SendGmFeedback("Donusum bitti.");
}

namespace MykoSistem
{

namespace
{

// ============================================================================================
// Kral pencereleri
// ============================================================================================

void KralPenceresi(CUser* u)
{
	const int ulke = u->m_pUserData->m_bNation;
	if (!UlkeGecerli(ulke))
		return;

	const Kral& k   = s_kral[ulke];
	const int64_t t = Simdi();

	Pencere p;
	p.No     = W_KRAL;
	p.Baslik = fmt::format("{} Kralligi", UlkeAdi(ulke));

	std::string m;
	m += fmt::format("Kral: {}\n", k.Ad.empty() ? "yok" : k.Ad);
	m += fmt::format("Ulke hazinesi: {} gold (NPC alisverisinin %{} vergisi)\n", Para(k.Hazine), s_ayar.KralVergi);
	if (k.ExpBitis > t && k.ExpYuzde > 0)
		m += fmt::format("Kralin exp etkinligi: %{} (kalan {})\n", k.ExpYuzde, Sure(k.ExpBitis - t));

	if (s_secimFaz == 1)
		m += fmt::format("\nSECIM: aday kaydi acik (kalan {}). En az seviye {}.\n", Sure(s_secimFazBitis - t),
			s_ayar.KralAdaySeviye);
	else if (s_secimFaz == 2)
		m += fmt::format("\nSECIM: oylama acik (kalan {}). Oy icin en az seviye {}. Adayin uzerine tikla.\n",
			Sure(s_secimFazBitis - t), s_ayar.KralOySeviye);
	else if (s_ayar.KralAcik)
		m += fmt::format("\nSecim: {} {:02}:00 (aday kaydi {} dk, oylama {} dk)\n", Gunler(s_ayar.KralGunleri),
			s_ayar.KralSaat, s_ayar.KralAdayDk, s_ayar.KralOyDk);
	else
		m += "\nOtomatik secim kapali (GM baslatabilir).\n";

	if (KralMi(u))
		m += "\nSen kralsin: asagidaki dugmelerle ulkene duyuru yapabilir, exp etkinligi baslatabilir, havayi "
			 "degistirebilir ve hazineden odul verebilirsin.";

	p.Metin = m;

	if (s_secimFaz != 0)
	{
		uint32_t i = 0;
		for (const Aday& a : s_adaylar[ulke])
		{
			p.Satir_(s_secimFaz == 2 ? 1000 + i : 0, 0, fmt::format("{}   ({} oy)", a.Ad, a.Oy),
				s_secimFaz == 2 ? C_ALTIN : C_YAZI);
			i++;
		}
		if (s_adaylar[ulke].empty())
			p.Satir_(0, 0, "Henuz aday yok.", C_SOLUK);
	}

	if (s_secimFaz == 1)
		p.Dugme_(1, "Aday ol");

	if (KralMi(u))
	{
		p.Dugme_(10, "Duyuru");
		p.Dugme_(11, "Exp etkinligi");
		p.Dugme_(12, "Hava");
		p.Dugme_(13, "Odul ver");
	}

	if (u->m_pUserData->m_bAuthority == AUTHORITY_MANAGER)
	{
		if (s_secimFaz == 0)
			p.Dugme_(90, "Secimi baslat (GM)");
		else
			p.Dugme_(91, "Asamayi bitir (GM)");
	}

	PencereGonder(u, p);
}

void SecimBaslat(EbenezerApp* main)
{
	s_secimFaz       = 1;
	s_secimFazBitis  = Simdi() + static_cast<int64_t>(std::max(1, s_ayar.KralAdayDk)) * 60;
	s_adaylar[1].clear();
	s_adaylar[2].clear();
	s_oyVerenler.clear();
	Duyur(main, fmt::format("[KRAL] Kral secimi basladi! Aday kaydi {} dakika acik. Seviye {} ve ustu +kral "
						   "yazip aday olabilir.",
					s_ayar.KralAdayDk, s_ayar.KralAdaySeviye));
}

void SecimAsamaBitir(EbenezerApp* main)
{
	if (s_secimFaz == 1)
	{
		if (s_adaylar[1].empty() && s_adaylar[2].empty())
		{
			s_secimFaz = 0;
			Duyur(main, "[KRAL] Kimse aday olmadi, secim yapilmadi. Krallar yerinde kaldi.");
			return;
		}
		s_secimFaz      = 2;
		s_secimFazBitis = Simdi() + static_cast<int64_t>(std::max(1, s_ayar.KralOyDk)) * 60;
		Duyur(main, fmt::format("[KRAL] Oylama basladi! {} dakika icinde +kral yazip adayina oy ver (seviye {}+).",
						s_ayar.KralOyDk, s_ayar.KralOySeviye));
		return;
	}

	if (s_secimFaz == 2)
	{
		s_secimFaz = 0;
		for (int ulke = 1; ulke <= 2; ulke++)
		{
			const Aday* kazanan = nullptr;
			for (const Aday& a : s_adaylar[ulke])
				if (a.Oy > 0 && (kazanan == nullptr || a.Oy > kazanan->Oy))
					kazanan = &a;

			if (kazanan == nullptr)
			{
				if (!s_adaylar[ulke].empty())
					Duyur(main, fmt::format("[KRAL] {} secimine kimse oy vermedi, kral degismedi.", UlkeAdi(ulke)));
				continue;
			}

			s_kral[ulke].Ad = kazanan->Ad;
			KralKaydet(ulke);
			Duyur(main, fmt::format("[KRAL] Yeni {} krali: {} ({} oy). Yasasin kral!", UlkeAdi(ulke), kazanan->Ad,
							kazanan->Oy));
		}
		s_adaylar[1].clear();
		s_adaylar[2].clear();
		s_oyVerenler.clear();
		UnvanGonder(main, nullptr);
	}
}

void KralTik(EbenezerApp* main, CUser* u, uint16_t pencere, uint32_t dugme, const std::string& girdi)
{
	const int ulke = u->m_pUserData->m_bNation;
	if (!UlkeGecerli(ulke))
		return;
	Kral& k         = s_kral[ulke];
	const int64_t t = Simdi();

	if (pencere == W_KRAL)
	{
		if (dugme == 1)
		{
			if (s_secimFaz != 1)
				return Yaz(u, "Su an aday kaydi yok.");
			if (u->m_pUserData->m_bLevel < s_ayar.KralAdaySeviye)
				return Yaz(u, fmt::format("Aday olmak icin en az seviye {} olmalisin.", s_ayar.KralAdaySeviye));
			for (const Aday& a : s_adaylar[ulke])
				if (AyniAd(a.Ad, Ad(u)))
					return Yaz(u, "Zaten adaysin.");
			if (s_adaylar[ulke].size() >= 10)
				return Yaz(u, "En fazla 10 aday olabilir.");
			s_adaylar[ulke].push_back({ Ad(u), 0 });
			Duyur(main, fmt::format("[KRAL] {} kral adayi oldu.", Ad(u)), ulke);
			return KralPenceresi(u);
		}

		if (dugme >= 1000 && dugme < 1000 + s_adaylar[ulke].size())
		{
			if (s_secimFaz != 2)
				return Yaz(u, "Su an oylama yok.");
			if (u->m_pUserData->m_bLevel < s_ayar.KralOySeviye)
				return Yaz(u, fmt::format("Oy vermek icin en az seviye {} olmalisin.", s_ayar.KralOySeviye));
			const std::string hesap = Kucuk(u->m_strAccountID);
			if (s_oyVerenler.count(hesap) > 0)
				return Yaz(u, "Bu secimde zaten oy verdin (hesap basina bir oy).");
			s_oyVerenler.insert(hesap);
			Aday& a = s_adaylar[ulke][dugme - 1000];
			a.Oy++;
			Yaz(u, fmt::format("Oyun {} icin kaydedildi.", a.Ad));
			return KralPenceresi(u);
		}

		if (dugme == 90 && u->m_pUserData->m_bAuthority == AUTHORITY_MANAGER && s_secimFaz == 0)
		{
			SecimBaslat(main);
			return KralPenceresi(u);
		}

		if (dugme == 91 && u->m_pUserData->m_bAuthority == AUTHORITY_MANAGER && s_secimFaz != 0)
		{
			SecimAsamaBitir(main);
			return KralPenceresi(u);
		}

		if (!KralMi(u))
			return;

		Pencere p;
		p.Baslik = "Kral";
		if (dugme == 10)
		{
			p.No    = W_KRAL_DUYURU;
			p.Metin = "Ulkene duyuru yaz (en fazla 120 harf).";
			p.Giris = 2;
			p.Ipucu = "Duyuru";
			p.Dugme_(1, "Gonder");
			p.Dugme_(2, "Geri");
		}
		else if (dugme == 11)
		{
			p.No    = W_KRAL_EXP;
			p.Metin = fmt::format("Ulken icin 60 dakikalik exp etkinligi. Yuzde kac? (5 - {}). Etkinlikler arasi en "
								  "az {} saat olmali.",
				s_ayar.KralExpEnCok, s_ayar.KralExpBeklemeSaat);
			p.Giris = 1;
			p.Ipucu = "Yuzde";
			p.Dugme_(1, "Baslat");
			p.Dugme_(2, "Geri");
		}
		else if (dugme == 12)
		{
			p.No    = W_KRAL_HAVA;
			p.Metin = "Havayi degistir (10 dakikada bir).";
			p.Satir_(1, 0, "Acik hava");
			p.Satir_(2, 0, "Yagmur");
			p.Satir_(3, 0, "Kar");
			p.Dugme_(GERI, "Geri");
		}
		else if (dugme == 13)
		{
			p.No    = W_KRAL_ODUL;
			p.Metin = fmt::format("Hazineden bir oyuncuna gold odulu ver. Hazine: {} gold\nYaz: isim miktar  "
								  "(ornek: Ali 100000)",
				Para(k.Hazine));
			p.Giris = 2;
			p.Ipucu = "isim miktar";
			p.Dugme_(1, "Ver");
			p.Dugme_(2, "Geri");
		}
		else
		{
			return;
		}
		return PencereGonder(u, p);
	}

	if (!KralMi(u))
		return;

	if (pencere == W_KRAL_DUYURU)
	{
		if (dugme == 1)
		{
			std::string metin = Kirp(girdi, 120);
			if (metin.empty())
				return Yaz(u, "Duyuru bos olamaz.");
			if (t - k.SonDuyuru < 60)
				return Yaz(u, "Dakikada bir duyuru yapabilirsin.");
			k.SonDuyuru = t;
			Duyur(main, fmt::format("[KRAL {}] {}", Ad(u), metin), ulke);
		}
		return KralPenceresi(u);
	}

	if (pencere == W_KRAL_EXP)
	{
		if (dugme == 1)
		{
			const int64_t yuzde = Sayi(girdi, -1);
			if (yuzde < 5 || yuzde > s_ayar.KralExpEnCok)
				return Yaz(u, fmt::format("Yuzde 5 ile {} arasinda olmali.", s_ayar.KralExpEnCok));
			const int64_t bekle = static_cast<int64_t>(s_ayar.KralExpBeklemeSaat) * 3600;
			if (k.ExpSon > 0 && t - k.ExpSon < bekle)
				return Yaz(u, fmt::format("Yeni etkinlik icin {} beklemelisin.", Sure(bekle - (t - k.ExpSon))));
			k.ExpYuzde = static_cast<int>(yuzde);
			k.ExpBitis = t + 3600;
			k.ExpSon   = t;
			KralKaydet(ulke);
			Duyur(main, fmt::format("[KRAL] {} krali {} 60 dakikalik %{} exp etkinligi baslatti!", UlkeAdi(ulke),
							Ad(u), yuzde),
				ulke);
		}
		return KralPenceresi(u);
	}

	if (pencere == W_KRAL_HAVA)
	{
		if (dugme >= 1 && dugme <= 3)
		{
			if (t - k.SonHava < 600)
				return Yaz(u, "Havayi 10 dakikada bir degistirebilirsin.");
			k.SonHava          = t;
			const int tur      = dugme == 1 ? WEATHER_FINE : (dugme == 2 ? WEATHER_RAIN : WEATHER_SNOW);
			main->m_nWeather   = tur;
			main->m_nAmount    = tur == WEATHER_FINE ? 0 : 80;
			char buf[16] {};
			int idx = 0;
			SetByte(buf, WIZ_WEATHER, idx);
			SetByte(buf, static_cast<uint8_t>(main->m_nWeather), idx);
			SetShort(buf, static_cast<int16_t>(main->m_nAmount), idx);
			main->Send_All(buf, idx);
			const char* ad = dugme == 1 ? "havayi acti" : (dugme == 2 ? "yagmur yagdirdi" : "kar yagdirdi");
			Duyur(main, fmt::format("[KRAL] {} krali {} {}.", UlkeAdi(ulke), Ad(u), ad));
		}
		return KralPenceresi(u);
	}

	if (pencere == W_KRAL_ODUL)
	{
		if (dugme == 1)
		{
			const size_t bosluk = girdi.find_last_of(' ');
			if (bosluk == std::string::npos)
				return Yaz(u, "Yaz: isim miktar");
			std::string isim     = girdi.substr(0, bosluk);
			rtrim(isim);
			const int64_t miktar = Sayi(girdi.substr(bosluk + 1), -1);
			if (miktar <= 0 || miktar > GOLD_SINIR)
				return Yaz(u, "Miktar gecersiz.");
			if (miktar > k.Hazine)
				return Yaz(u, fmt::format("Hazinede yeterli gold yok ({}).", Para(k.Hazine)));
			auto hedef = OyuncuBul(main, isim);
			if (hedef == nullptr || hedef->m_pUserData->m_bNation != ulke)
				return Yaz(u, "Oyuncu bulunamadi (oyunda ve senin ulkenden olmali).");
			if (static_cast<int64_t>(hedef->m_pUserData->m_iGold) + miktar > GOLD_SINIR)
				return Yaz(u, "Oyuncunun parasi sinirda.");
			k.Hazine -= miktar;
			k.Kirli   = true;
			hedef->GoldGain(static_cast<int>(miktar));
			KralKaydet(ulke);
			Duyur(main, fmt::format("[KRAL] Kral {}, {} oyuncusuna {} gold odul verdi.", Ad(u), Ad(hedef.get()),
							Para(miktar)),
				ulke);
		}
		return KralPenceresi(u);
	}
}

void KralZamanlayici(EbenezerApp* main, const DateTime& now)
{
	const int64_t t = Simdi();

	if (s_secimFaz == 0 && s_ayar.KralAcik)
	{
		const int gun     = now.GetDayOfWeek();
		const int dakika  = now.GetHour() * 60 + now.GetMinute();
		const int bas     = s_ayar.KralSaat * 60;
		const int anahtar = now.GetYear() * 1000 + now.GetMonth() * 40 + now.GetDay();
		const bool bugun  = std::find(s_ayar.KralGunleri.begin(), s_ayar.KralGunleri.end(), gun)
						   != s_ayar.KralGunleri.end();
		if (bugun && dakika >= bas && dakika < bas + 2 && s_secimAnahtar != anahtar)
		{
			s_secimAnahtar = anahtar;
			SecimBaslat(main);
		}
	}
	else if (s_secimFaz != 0 && t >= s_secimFazBitis)
	{
		SecimAsamaBitir(main);
	}

	for (int ulke = 1; ulke <= 2; ulke++)
	{
		Kral& k = s_kral[ulke];
		if (k.ExpYuzde > 0 && k.ExpBitis > 0 && t >= k.ExpBitis)
		{
			k.ExpYuzde = 0;
			k.ExpBitis = 0;
			KralKaydet(ulke);
			Duyur(main, fmt::format("[KRAL] {} exp etkinligi bitti.", UlkeAdi(ulke)), ulke);
		}
	}
}

// ============================================================================================
// Kiralama pencereleri
// ============================================================================================

void KiraPenceresi(CUser* u)
{
	Pencere p;
	p.No     = W_KIRA;
	p.Baslik = "Esya Kiralama";
	p.Metin  = "Kiraya verilen esyalar. Bir esyaya tikla. Kiralanan esya sure bitince sahibine geri doner; "
			   "kiradayken satilamaz, takas edilemez, pazara / depoya konamaz, upgrade edilemez.";

	std::vector<const Kira*> ilanlar;
	for (auto& [id, k] : s_kiralar)
	{
		(void) id;
		if (k.Durum == 0)
			ilanlar.push_back(&k);
	}
	std::sort(ilanlar.begin(), ilanlar.end(), [](const Kira* a, const Kira* b) { return a->Id > b->Id; });
	for (const Kira* k : ilanlar)
	{
		if (p.Satirlar.size() >= 40)
			break;
		p.Satir_(KIRA_SATIR + static_cast<uint32_t>(k->Id), static_cast<uint32_t>(k->Esya),
			fmt::format("{} saat - {} gold - {}", k->Saat, Para(k->Fiyat), k->Sahip),
			AyniAd(k->Sahip, Ad(u)) ? C_SOLUK : C_ALTIN);
	}
	if (ilanlar.empty())
		p.Satir_(0, 0, "Su an kiralik esya yok.", C_SOLUK);

	p.Dugme_(1, "Kiraya ver");
	p.Dugme_(2, "Kiraladiklarim");
	p.Dugme_(3, "Verdiklerim");
	PencereGonder(u, p);
}

void KiraDetay(CUser* u, const Kira& k)
{
	Pencere p;
	p.No     = W_KIRA_DETAY;
	p.Baslik = "Kiralik esya";
	p.Metin  = fmt::format("Sahibi: {}\nSure: {} saat\nKira bedeli: {} gold\n\nKiralarsan esya hemen cantana gelir, "
						   "sure dolunca kendiliginden sahibine doner.",
		 k.Sahip, k.Saat, Para(k.Fiyat));
	p.Satir_(0, static_cast<uint32_t>(k.Esya), "");
	if (AyniAd(k.Sahip, Ad(u)))
		p.Dugme_(3, "Ilani kaldir");
	else
		p.Dugme_(1, fmt::format("Kirala ({})", Para(k.Fiyat)));
	p.Dugme_(2, "Geri");
	PencereGonder(u, p);
}

void KiraVerPenceresi(EbenezerApp* main, CUser* u)
{
	Pencere p;
	p.No     = W_KIRA_VER;
	p.Baslik = "Kiraya ver";
	p.Metin  = "Kiraya vermek istedigin esyaya tikla (sadece sayisiz esyalar: silah, zirh, taki).";
	for (int i = 0; i < HAVE_MAX; i++)
	{
		const _ITEM_DATA& d = u->m_pUserData->m_sItemArray[SLOT_MAX + i];
		if (d.nNum == 0)
			continue;
		model::Item* pTable = main->m_ItemTableMap.GetData(d.nNum);
		if (pTable == nullptr || pTable->Countable != 0 || d.nNum >= ITEM_NO_TRADE || KiradaMi(d.nSerialNum))
			continue;
		p.Satir_(SATIR_100 + static_cast<uint32_t>(i), static_cast<uint32_t>(d.nNum), "");
	}
	if (p.Satirlar.empty())
		p.Satir_(0, 0, "Cantanda kiraya verilecek esya yok.", C_SOLUK);
	p.Dugme_(GERI, "Geri");
	PencereGonder(u, p);
}

void KiraListem(CUser* u, bool aldiklarim)
{
	const int64_t t = Simdi();
	Pencere p;
	p.No     = aldiklarim ? W_KIRA_ALDIKLARIM : W_KIRA_VERDIKLERIM;
	p.Baslik = aldiklarim ? "Kiraladiklarim" : "Kiraya verdiklerim";
	p.Metin  = aldiklarim ? "Kiraladigin esyalar ve kalan sureleri."
						  : "Ilandakine tiklarsan ilan kalkar ve esya cantana doner. Geri donen esyaya tiklayip al.";
	for (auto& [id, k] : s_kiralar)
	{
		if (aldiklarim)
		{
			if (k.Durum == 1 && AyniAd(k.Kiraci, Ad(u)))
				p.Satir_(0, static_cast<uint32_t>(k.Esya), fmt::format("kalan {} - sahibi {}", Sure(k.Bitis - t), k.Sahip));
			continue;
		}

		if (!AyniAd(k.Sahip, Ad(u)) || k.Durum >= 3)
			continue;
		if (k.Durum == 0)
			p.Satir_(KIRA_SATIR + static_cast<uint32_t>(id), static_cast<uint32_t>(k.Esya),
				fmt::format("ilanda ({} saat, {} gold) - tikla: kaldir", k.Saat, Para(k.Fiyat)), C_ALTIN);
		else if (k.Durum == 1)
			p.Satir_(0, static_cast<uint32_t>(k.Esya), fmt::format("kirada: {} - kalan {}", k.Kiraci, Sure(k.Bitis - t)));
		else
			p.Satir_(KIRA_SATIR + static_cast<uint32_t>(id), static_cast<uint32_t>(k.Esya), "geri dondu - tikla: al", C_YESIL);
	}
	if (p.Satirlar.empty())
		p.Satir_(0, 0, "Kayit yok.", C_SOLUK);
	p.Dugme_(GERI, "Geri");
	PencereGonder(u, p);
}

// Sahibine geri ver (iade ya da ilan kaldirma). Basarirsa true.
bool SahibineVer(EbenezerApp* main, Kira& k)
{
	auto sahip = OyuncuBul(main, k.Sahip);
	if (sahip == nullptr)
		return false;
	if (!sahip->MykoEsyaVer(k.Esya, k.Dur, k.Serial))
	{
		Yaz(sahip.get(), "Kiraya verdigin esya geri dondu ama cantanda yer yok. Yer acip +kira > Verdiklerim'den al.");
		return false;
	}
	k.Durum = 3;
	KiraKaydet(k);
	Yaz(sahip.get(), "Kiraya verdigin esya cantana geri geldi.");
	return true;
}

void KiraTik(EbenezerApp* main, CUser* u, uint16_t pencere, uint32_t dugme, const std::string& girdi)
{
	if (!s_ayar.KiraAcik)
		return Yaz(u, "Kiralama bu sunucuda kapali.");
	if (u->m_sExchangeUser != -1 || u->m_bMykoPazar)
		return Yaz(u, "Ticaret yaparken ya da pazarin acikken kiralama yapilamaz.");

	Baglam& b = BaglamAl(u);

	if (pencere == W_KIRA)
	{
		if (dugme == 1)
			return KiraVerPenceresi(main, u);
		if (dugme == 2)
			return KiraListem(u, true);
		if (dugme == 3)
			return KiraListem(u, false);

		auto it = dugme > KIRA_SATIR ? s_kiralar.find(static_cast<int>(dugme - KIRA_SATIR)) : s_kiralar.end();
		if (it == s_kiralar.end() || it->second.Durum != 0)
			return KiraPenceresi(u);
		b.KiraSecili = it->first;
		return KiraDetay(u, it->second);
	}

	if (pencere == W_KIRA_DETAY)
	{
		auto it = s_kiralar.find(b.KiraSecili);
		if (dugme == 2 || it == s_kiralar.end() || it->second.Durum != 0)
			return KiraPenceresi(u);
		Kira& k = it->second;

		if (dugme == 3 && AyniAd(k.Sahip, Ad(u)))
		{
			if (!u->MykoEsyaVer(k.Esya, k.Dur, k.Serial))
				return Yaz(u, "Cantanda yer yok.");
			k.Durum = 3;
			KiraKaydet(k);
			if (k.Bekleyen <= 0)
				s_kiralar.erase(it);
			Yaz(u, "Ilan kaldirildi, esya cantana dondu.");
			return KiraPenceresi(u);
		}

		if (dugme != 1 || AyniAd(k.Sahip, Ad(u)))
			return;

		if (u->m_pUserData->m_iGold < k.Fiyat)
			return Yaz(u, "Yeterli paran yok.");
		if (u->GetEmptySlot(k.Esya, 0) < 0)
			return Yaz(u, "Cantanda yer yok.");

		if (!u->GoldLose(k.Fiyat))
			return Yaz(u, "Yeterli paran yok.");
		if (!u->MykoEsyaVer(k.Esya, k.Dur, k.Serial))
		{
			u->GoldGain(k.Fiyat);
			return Yaz(u, "Cantanda yer yok.");
		}

		k.Kiraci = Ad(u);
		k.Durum  = 1;
		k.Bitis  = Simdi() + static_cast<int64_t>(k.Saat) * 3600;

		auto sahip = OyuncuBul(main, k.Sahip);
		if (sahip != nullptr && static_cast<int64_t>(sahip->m_pUserData->m_iGold) + k.Fiyat <= GOLD_SINIR)
		{
			sahip->GoldGain(k.Fiyat);
			Yaz(sahip.get(), fmt::format("{} esyani {} saatligine kiraladi: +{} gold.", Ad(u), k.Saat, Para(k.Fiyat)));
		}
		else
		{
			k.Bekleyen += k.Fiyat;
		}
		KiraKaydet(k);
		Yaz(u, fmt::format("Esyayi {} saatligine kiraladin. Sure bitince sahibine doner.", k.Saat));
		PencereKapat(u);
		return;
	}

	if (pencere == W_KIRA_VER)
	{
		if (dugme < SATIR_100 || dugme >= SATIR_100 + HAVE_MAX)
			return KiraPenceresi(u);
		const int slot      = static_cast<int>(dugme - SATIR_100);
		const _ITEM_DATA& d = u->m_pUserData->m_sItemArray[SLOT_MAX + slot];
		if (d.nNum == 0)
			return KiraVerPenceresi(main, u);
		b.KiraSlot = slot;
		b.KiraEsya = d.nNum;

		Pencere p;
		p.No     = W_KIRA_FIYAT;
		p.Baslik = "Kiraya ver";
		p.Metin  = "Kira bedeli (gold, tum sure icin):";
		p.Satir_(0, static_cast<uint32_t>(d.nNum), "");
		p.Giris = 1;
		p.Ipucu = "gold";
		p.Dugme_(1, "Devam");
		p.Dugme_(2, "Iptal");
		return PencereGonder(u, p);
	}

	if (pencere == W_KIRA_FIYAT)
	{
		if (dugme != 1)
			return KiraPenceresi(u);
		const int64_t fiyat = Sayi(girdi, -1);
		if (fiyat < 1 || fiyat > GOLD_SINIR)
			return Yaz(u, "Gecersiz fiyat.");
		b.KiraFiyat = fiyat;

		Pencere p;
		p.No     = W_KIRA_SURE;
		p.Baslik = "Kiraya ver";
		p.Metin  = fmt::format("Kac saatligine? (1 - {})", s_ayar.KiraEnCokSaat);
		p.Satir_(0, static_cast<uint32_t>(b.KiraEsya), fmt::format("{} gold", Para(fiyat)));
		p.Giris = 1;
		p.Ipucu = "saat";
		p.Dugme_(1, "Ilana koy");
		p.Dugme_(2, "Iptal");
		return PencereGonder(u, p);
	}

	if (pencere == W_KIRA_SURE)
	{
		if (dugme != 1)
			return KiraPenceresi(u);
		const int64_t saat = Sayi(girdi, -1);
		if (saat < 1 || saat > s_ayar.KiraEnCokSaat)
			return Yaz(u, fmt::format("Sure 1 ile {} saat arasinda olmali.", s_ayar.KiraEnCokSaat));
		if (b.KiraSlot < 0 || b.KiraSlot >= HAVE_MAX || b.KiraFiyat <= 0)
			return KiraPenceresi(u);

		const int idx  = SLOT_MAX + b.KiraSlot;
		_ITEM_DATA& d  = u->m_pUserData->m_sItemArray[idx];
		model::Item* pTable = main->m_ItemTableMap.GetData(d.nNum);
		if (d.nNum != b.KiraEsya || pTable == nullptr || pTable->Countable != 0 || KiradaMi(d.nSerialNum))
			return Yaz(u, "Esya cantadaki yerinde degil.");

		if (d.nSerialNum == 0)
			d.nSerialNum = main->GenerateItemSerial();

		Kira k;
		k.Sahip  = Ad(u);
		k.Esya   = d.nNum;
		k.Dur    = d.sDuration;
		k.Serial = d.nSerialNum;
		k.Fiyat  = static_cast<int>(b.KiraFiyat);
		k.Saat   = static_cast<int>(saat);
		k.Durum  = 0;

		auto rows = Satirlar("INSERT INTO MYKO_KIRALIK (strSahip, strKiraci, nItem, sDur, nSerial, nFiyat, sSaat, "
							 "nBitis, bDurum, nBekleyenGold) OUTPUT INSERTED.nId VALUES (?, '', CAST(? AS int), "
							 "CAST(? AS smallint), CAST(? AS bigint), CAST(? AS int), CAST(? AS smallint), 0, 0, 0)",
			{ k.Sahip, S(k.Esya), S(k.Dur), S(k.Serial), S(k.Fiyat), S(k.Saat) }, 1);
		if (rows.empty() || Sayi(rows[0][0], 0) <= 0)
			return Yaz(u, "Kayit yapilamadi (veritabani).");
		k.Id = static_cast<int>(Sayi(rows[0][0], 0));

		u->MykoEsyaSil(idx);
		s_kiralar[k.Id] = k;
		b.KiraSlot      = -1;
		Yaz(u, fmt::format("Esya ilana kondu: {} saat, {} gold.", k.Saat, Para(k.Fiyat)));
		return KiraPenceresi(u);
	}

	if (pencere == W_KIRA_ALDIKLARIM)
		return KiraPenceresi(u);

	if (pencere == W_KIRA_VERDIKLERIM)
	{
		auto it = dugme > KIRA_SATIR ? s_kiralar.find(static_cast<int>(dugme - KIRA_SATIR)) : s_kiralar.end();
		if (it == s_kiralar.end() || !AyniAd(it->second.Sahip, Ad(u)))
			return KiraPenceresi(u);
		Kira& k = it->second;
		if (k.Durum == 0 || k.Durum == 2)
		{
			if (!u->MykoEsyaVer(k.Esya, k.Dur, k.Serial))
				return Yaz(u, "Cantanda yer yok.");
			k.Durum = 3;
			KiraKaydet(k);
			if (k.Bekleyen <= 0)
				s_kiralar.erase(it);
			Yaz(u, "Esya cantana geldi.");
		}
		return KiraListem(u, false);
	}
}

void KiraZamanlayici(EbenezerApp* main)
{
	const int64_t t = Simdi();
	std::vector<int> silinecek;
	for (auto& [id, k] : s_kiralar)
	{
		if (k.Durum == 1 && t >= k.Bitis)
		{
			auto kiraci = OyuncuBul(main, k.Kiraci);
			if (kiraci == nullptr)
				continue; // cevrimdisi: oyuna girince alinir

			const int yer = SeriBul(kiraci.get(), k.Esya, k.Serial);
			if (yer >= 0)
				kiraci->MykoEsyaSil(yer);
			Yaz(kiraci.get(), "Kiraladigin esyanin suresi doldu, sahibine geri dondu.");
			k.Durum = 2;
			KiraKaydet(k);
		}

		if (k.Durum == 2)
			SahibineVer(main, k);

		if (k.Bekleyen > 0)
		{
			auto sahip = OyuncuBul(main, k.Sahip);
			if (sahip != nullptr && static_cast<int64_t>(sahip->m_pUserData->m_iGold) + k.Bekleyen <= GOLD_SINIR)
			{
				sahip->GoldGain(k.Bekleyen);
				Yaz(sahip.get(), fmt::format("Sen yokken kiraya verdigin esyadan {} gold kazandin.", Para(k.Bekleyen)));
				k.Bekleyen = 0;
				KiraKaydet(k);
			}
		}

		if (k.Durum >= 3 && k.Bekleyen <= 0)
			silinecek.push_back(id);
	}

	for (int id : silinecek)
		s_kiralar.erase(id);
}

// ============================================================================================
// Kale (Delos kusatmasi)
// ============================================================================================

void MobCagir(EbenezerApp* main, int zone, int mob, float x, float z)
{
	char buf[64] {};
	int idx = 0;
	SetByte(buf, AG_MYKO_SUMMON, idx);
	SetShort(buf, -1, idx);
	SetShort(buf, static_cast<int16_t>(mob), idx);
	SetShort(buf, static_cast<int16_t>(zone), idx);
	SetFloat(buf, x, idx);
	SetFloat(buf, z, idx);
	SetByte(buf, 1, idx);
	main->Send_AIServer(zone, buf, idx);
}

void BolgeTemizle(EbenezerApp* main, int zone)
{
	char buf[16] {};
	int idx = 0;
	SetByte(buf, AG_MYKO_ZONE_TEMIZLE, idx);
	SetShort(buf, static_cast<int16_t>(zone), idx);
	main->Send_AIServer(zone, buf, idx);
}

void KaleBilgisiGonder(EbenezerApp* main, bool temizle)
{
	const int64_t kalan = std::max<int64_t>(0, s_kaleBitis - Simdi());
	std::string tutan   = KlanAdi(main, s_kaleTutan);
	std::string yazi    = temizle ? std::string()
								  : fmt::format("KALE KUSATMASI  kalan {:02}:{:02}   Kaleyi tutan: {}", kalan / 60,
									  kalan % 60, tutan.empty() ? "kimse" : tutan);
	for (auto& u : Oyuncular(main))
		if (u->m_pUserData->m_bZone == ZONE_DELOS || temizle)
			BilgiGonder(u.get(), yazi, C_MOR);
}

void KaleBaslat(EbenezerApp* main)
{
	if (main->GetZoneIndex(ZONE_DELOS) < 0)
	{
		spdlog::warn("MykoSistem: Delos (bolge 30) sunucuda yuklu degil, kale kusatmasi baslatilamadi.");
		Duyur(main, "[KALE] Delos haritasi sunucuda yuklu degil, kusatma yapilamadi.");
		return;
	}
	s_kaleFaz        = 1;
	s_kaleBitis      = Simdi() + static_cast<int64_t>(std::max(10, s_ayar.KaleSureDk)) * 60;
	s_kaleTutan      = s_kaleSahip;
	s_kaleBekciVar   = false;
	s_kaleBekciDogma = Simdi();
	Duyur(main, fmt::format("[KALE] Delos kale kusatmasi basladi! {} dakika surecek. Kale bekcisini son vuran "
						   "klan kaleyi alir; sure bitince kaleyi tutan klan kazanir. Girmek icin +kale",
					s_ayar.KaleSureDk));
	KaleBilgisiGonder(main, false);
}

void KaleBitir(EbenezerApp* main)
{
	s_kaleFaz      = 0;
	s_kaleBekciVar = false;
	BolgeTemizle(main, ZONE_DELOS);
	KaleBilgisiGonder(main, true);

	if (s_kaleTutan <= 0 || main->GetKnightsPtr(s_kaleTutan) == nullptr)
	{
		Duyur(main, "[KALE] Kusatma bitti. Kaleyi kimse tutamadi.");
		return;
	}

	const bool yeni   = s_kaleTutan != s_kaleSahip;
	s_kaleSahip       = s_kaleTutan;
	s_kaleSahipTarih  = Simdi();
	KaleKaydet();

	const std::string ad = KlanAdi(main, s_kaleSahip);
	Duyur(main, fmt::format("[KALE] Kusatma bitti! Delos kalesi {} klaninin{}.", ad, yeni ? " (yeni sahip)" : ""));

	for (auto& u : Oyuncular(main))
	{
		if (u->m_pUserData->m_bKnights != s_kaleSahip || u->m_pUserData->m_bZone != ZONE_DELOS)
			continue;
		if (s_ayar.KaleOdulGold > 0)
			u->GoldGain(s_ayar.KaleOdulGold);
		if (s_ayar.KaleOdulNp > 0)
			u->ChangeLoyalty(s_ayar.KaleOdulNp, false);
		Yaz(u.get(), fmt::format("Kale odulu: {} gold, {} ulusal puan.", Para(s_ayar.KaleOdulGold), s_ayar.KaleOdulNp));
	}
	UnvanGonder(main, nullptr);
}

void KaleZamanlayici(EbenezerApp* main, const DateTime& now)
{
	const int64_t t = Simdi();
	if (s_kaleFaz == 0)
	{
		if (!s_ayar.KaleAcik)
			return;
		const int gun     = now.GetDayOfWeek();
		const int dakika  = now.GetHour() * 60 + now.GetMinute();
		const int bas     = s_ayar.KaleSaat * 60 + s_ayar.KaleDakika;
		const int anahtar = now.GetYear() * 1000 + now.GetMonth() * 40 + now.GetDay();
		const bool bugun  = std::find(s_ayar.KaleGunleri.begin(), s_ayar.KaleGunleri.end(), gun)
						   != s_ayar.KaleGunleri.end();
		if (bugun && dakika >= bas && dakika < bas + 2 && s_kaleAnahtar != anahtar)
		{
			s_kaleAnahtar = anahtar;
			KaleBaslat(main);
		}
		return;
	}

	if (t >= s_kaleBitis)
	{
		KaleBitir(main);
		return;
	}

	if (!s_kaleBekciVar && t >= s_kaleBekciDogma)
	{
		s_kaleBekciVar = true;
		MobCagir(main, ZONE_DELOS, s_ayar.KaleBekciMob, static_cast<float>(s_ayar.KaleX),
			static_cast<float>(s_ayar.KaleZ));
	}

	KaleBilgisiGonder(main, false);
}

void KalePenceresi(EbenezerApp* main, CUser* u)
{
	Pencere p;
	p.No     = W_KALE;
	p.Baslik = "Delos Kalesi";

	std::string sahip = KlanAdi(main, s_kaleSahip);
	std::string m     = fmt::format("Kale sahibi: {}\n", sahip.empty() ? "yok" : sahip);
	if (s_kaleFaz == 1)
	{
		std::string tutan = KlanAdi(main, s_kaleTutan);
		m += fmt::format("\nKUSATMA SURUYOR (kalan {}). Kaleyi tutan: {}\nKale bekcisini son vuran klan kaleyi "
						 "alir. Bekci {} saniye sonra yeniden dogar. Sure bitince kaleyi tutan klan kazanir ve "
						 "Delos'taki uyeleri {} gold + {} NP alir.",
			Sure(s_kaleBitis - Simdi()), tutan.empty() ? "kimse" : tutan, s_ayar.KaleBekciSn,
			Para(s_ayar.KaleOdulGold), s_ayar.KaleOdulNp);
		p.Dugme_(1, "Delos'a git");
	}
	else
	{
		m += s_ayar.KaleAcik ? fmt::format("\nKusatma: {} {:02}:{:02} ({} dk). Seviye {} ve bir klanin uyesi "
										   "olmalisin.",
								   Gunler(s_ayar.KaleGunleri), s_ayar.KaleSaat, s_ayar.KaleDakika,
								   s_ayar.KaleSureDk, s_ayar.KaleSeviye)
							 : "\nOtomatik kusatma kapali (GM baslatabilir).";
	}
	p.Metin = m;

	if (u->m_pUserData->m_bAuthority == AUTHORITY_MANAGER)
	{
		if (s_kaleFaz == 0)
			p.Dugme_(90, "Kusatmayi baslat (GM)");
		else
			p.Dugme_(91, "Kusatmayi bitir (GM)");
	}
	PencereGonder(u, p);
}

void KaleTik(EbenezerApp* main, CUser* u, uint32_t dugme)
{
	if (dugme == 1)
	{
		if (s_kaleFaz != 1)
			return Yaz(u, "Su an kusatma yok.");
		if (u->m_pUserData->m_bLevel < s_ayar.KaleSeviye)
			return Yaz(u, fmt::format("Kusatmaya katilmak icin en az seviye {} olmalisin.", s_ayar.KaleSeviye));
		if (u->m_pUserData->m_bKnights <= 0)
			return Yaz(u, "Kusatmaya katilmak icin bir klanin uyesi olmalisin.");
		if (u->m_bResHpType == USER_DEAD || u->m_sExchangeUser != -1 || u->m_bMykoPazar)
			return Yaz(u, "Simdi gidemezsin.");
		PencereKapat(u);
		u->ZoneChange(ZONE_DELOS, static_cast<float>(s_ayar.KaleGirisX), static_cast<float>(s_ayar.KaleGirisZ));
		return;
	}

	if (u->m_pUserData->m_bAuthority != AUTHORITY_MANAGER)
		return;
	if (dugme == 90 && s_kaleFaz == 0)
		KaleBaslat(main);
	else if (dugme == 91 && s_kaleFaz == 1)
		KaleBitir(main);
	KalePenceresi(main, u);
}

// ============================================================================================
// Klan: pelerin + ittifak
// ============================================================================================

bool KlanLideri(CUser* u)
{
	return u->m_pUserData->m_bKnights > 0 && u->m_pUserData->m_bFame == KNIGHTS_DUTY_CHIEF;
}

void KlanUyelerineYaz(EbenezerApp* main, int16_t klan, const std::string& metin)
{
	for (auto& u : Oyuncular(main))
		if (u->m_pUserData->m_bKnights == klan)
			Yaz(u.get(), metin);
}

// ---- Knight Clerk + Sarvice [Cape Merchant] ----
std::map<int, int16_t> s_klanNpc;   // oyuncu soket -> son tiklanan pelerin NPC'si (Sarvice / Knight Clerk)
std::set<int> s_klerkKok;           // Knight Clerk'e yeni tiklandi: ilk menuye secenek eklenecek

// Myko menu secimleri (CUser::m_iSelMsgEvent; EVT olaylariyla karismasin diye buyuk sayilar)
enum : int
{
	E_KLERK_ANAHTAR  = 9000001, // Knight Clerk: Exchanging the cape key
	E_SARVICE_CAPE   = 9000010,
	E_SARVICE_SIMGE  = 9000011,
	E_SARVICE_CIK    = 9000012,
	E_RENK           = 9000100, // + renk (1..7)
	E_ALIS           = 9001000, // + pelerin kodu
};

constexpr int MENU_ANAHTAR = 90000001; // istemci: "Exchanging the cape key" (UIQuestMenu.h)

const char* const SARVICE_METIN = "Welcome to the cape market. You can obtain the cape you desire, provided you meet the "
								  "necessary requirements.";

bool KlanNpcYakin(EbenezerApp* main, CUser* u)
{
	auto it = s_klanNpc.find(u->GetSocketID());
	if (it == s_klanNpc.end())
		return false;
	CNpc* n = main->m_NpcMap.GetData(it->second);
	if (n == nullptr || (n->m_tNpcType != NPC_CLAN && n->m_tNpcType != NPC_MARK)
		|| n->m_sCurZone != u->m_pUserData->m_bZone)
		return false;
	return u->GetDistance2D(n->m_fCurX, n->m_fCurZ) <= static_cast<float>(s_ayar.NpcMesafe);
}

std::string EsyaAdi(int esya)
{
	if (esya == 910045000)
		return "Brain of Centaur";
	return fmt::format("item {}", esya);
}

// sartlar; eksik bos donerse tamam
std::string SartEksik(EbenezerApp* main, CUser* u, int grade, bool knights, int esya, int adet, int fiyat)
{
	CKnights* pK = main->GetKnightsPtr(u->m_pUserData->m_bKnights);
	if (pK == nullptr)
		return "You are not in a clan.";
	if (!KlanLideri(u))
		return "Only the clan leader can do this.";
	if (!KlanNpcYakin(main, u))
		return "You are too far from the NPC.";
	if (knights && pK->m_byFlag < 2)
		return "Your clan must be an accredited Knights clan.";
	if (grade > 0 && pK->m_byGrade > grade)
		return fmt::format("Your clan must be grade {} or higher (now grade {}).", grade, pK->m_byGrade);
	if (esya > 0 && !u->CheckExistItem(esya, static_cast<int16_t>(adet)))
		return fmt::format("You need {} x{}.", EsyaAdi(esya), adet);
	if (fiyat > 0 && u->m_pUserData->m_iGold < fiyat)
		return fmt::format("You need {} coins.", Para(fiyat));
	return {};
}

bool SartOde(CUser* u, int esya, int adet, int fiyat)
{
	if (esya > 0 && !u->RobItem(esya, static_cast<int16_t>(adet)))
		return false;
	if (fiyat > 0 && !u->GoldLose(fiyat))
		return false;
	return true;
}

void SartSatirlari(Pencere& p, int grade, bool knights, int esya, int adet, int fiyat)
{
	if (esya > 0)
		p.Satir_(0, static_cast<uint32_t>(esya), fmt::format("Gerekli: {} x{} (harcanir)", EsyaAdi(esya), adet),
			C_ALTIN);
	if (fiyat > 0)
		p.Satir_(0, 0, fmt::format("Ucret: {} gold", Para(fiyat)), C_ALTIN);
	if (grade > 0)
		p.Satir_(0, 0, fmt::format("Klan grade en az {}", grade), C_SOLUK);
	if (knights)
		p.Satir_(0, 0, "Sadece Knights (onayli) klanlar", C_SOLUK);
}

// NPC konusma menusu (Priest Minerva'daki pencere). secenekler: (yazi, olay)
void SecimGonder(CUser* u, const std::string& baslik, const std::vector<std::pair<std::string, int>>& secenekler)
{
	auto it = s_klanNpc.find(u->GetSocketID());
	if (it == s_klanNpc.end())
		return;
	for (int i = 0; i < MAX_MESSAGE_EVENT; i++)
		u->m_iSelMsgEvent[i] = i < static_cast<int>(secenekler.size()) ? secenekler[i].second : -1;

	std::vector<char> buf(64 + baslik.size() + secenekler.size() * 64, 0);
	int idx = 0;
	SetByte(buf.data(), WIZ_MYKO_PENCERE, idx);
	SetByte(buf.data(), P_SECIM, idx);
	SetShort(buf.data(), it->second, idx);
	SetString2(buf.data(), Kirp(baslik, 600), idx);
	const int n = std::min(static_cast<int>(secenekler.size()), MAX_MESSAGE_EVENT);
	SetByte(buf.data(), static_cast<uint8_t>(n), idx);
	for (int i = 0; i < n; i++)
	{
		SetString2(buf.data(), Kirp(secenekler[i].first, 60), idx);
	}
	u->Send(buf.data(), idx);
}

void SarviceMenu(CUser* u)
{
	SecimGonder(u, SARVICE_METIN,
		{ { "Cape", E_SARVICE_CAPE }, { "Register Knights Symbol", E_SARVICE_SIMGE }, { "Walk away", E_SARVICE_CIK } });
}

void DesenMenu(CUser* u, int renk)
{
	const PelerinRenk* r = RenkBul(renk);
	if (r == nullptr)
		return;
	std::vector<std::pair<std::string, int>> v;
	const int duz = PelerinFiyati(renk), des = PelerinFiyati(renk + DESEN);
	if (duz > 0)
		v.emplace_back(fmt::format("No pattern ({} coins)", Para(duz)), E_ALIS + renk);
	if (des > 0)
		for (int d = 1; d <= DESEN_SAYISI; d++)
			v.emplace_back(fmt::format("Pattern {} ({} coins)", d, Para(des)), E_ALIS + d * DESEN + renk);
	v.emplace_back("Back", E_SARVICE_CAPE);
	v.emplace_back("Walk away", E_SARVICE_CIK);
	SecimGonder(u, fmt::format("{} cape. Choose a pattern.", r->Ad), v);
}

void DukkanGonder(EbenezerApp* main, CUser* u);

void PelerinAl(EbenezerApp* main, CUser* u, int kod)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	Klan& k          = s_klanlar[id];
	if (!PelerinGecerli(kod) || PelerinFiyati(kod) <= 0)
		return;
	if (!k.Anahtar && k.Pelerin <= 0)
		return Yaz(u, "First exchange the cape key at the Knight Clerk.");
	if (kod == k.Pelerin)
		return Yaz(u, "Your clan already has this cape.");
	const int fiyat         = PelerinFiyati(kod);
	const std::string eksik = SartEksik(main, u, s_ayar.PelerinGrade, s_ayar.PelerinSadeceKnights, 0, 0, fiyat);
	if (!eksik.empty())
		return Yaz(u, eksik);
	if (!SartOde(u, 0, 0, fiyat))
		return Yaz(u, "Payment failed.");
	k.Pelerin = static_cast<int16_t>(kod);
	k.Anahtar = true;
	KlanKaydet(id);
	PelerinListesiGonder(main, nullptr);
	KlanUyelerineYaz(main, id, fmt::format("Your clan's new cape: {}", PelerinAdi(kod)));
	DukkanGonder(main, u);
}

void AnahtarDegistir(EbenezerApp* main, CUser* u)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	if (id <= 0)
		return Yaz(u, "You are not in a clan.");
	Klan& k = s_klanlar[id];
	if (k.Anahtar || k.Pelerin > 0)
		return Yaz(u, "Your clan already has a cape. Visit Sarvice [Cape Merchant] to change it.");
	const std::string eksik = SartEksik(main, u, s_ayar.PelerinGrade, s_ayar.PelerinSadeceKnights,
		s_ayar.AnahtarEsya, s_ayar.AnahtarEsyaAdet, s_ayar.AnahtarFiyat);
	if (!eksik.empty())
		return Yaz(u, eksik);
	if (!SartOde(u, s_ayar.AnahtarEsya, s_ayar.AnahtarEsyaAdet, s_ayar.AnahtarFiyat))
		return Yaz(u, "Payment failed.");
	k.Pelerin = PELERIN_BASLANGIC;
	k.Anahtar = true;
	KlanKaydet(id);
	PelerinListesiGonder(main, nullptr);
	KlanUyelerineYaz(main, id, "Your clan received the starting cape.");
	auto itN = s_klanNpc.find(u->GetSocketID());
	CNpc* n  = itN != s_klanNpc.end() ? main->m_NpcMap.GetData(itN->second) : nullptr;
	if (n != nullptr && n->m_tNpcType == NPC_MARK)
		DukkanGonder(main, u); // magazadaki Ticket Exchange ile alindiysa ekran yenilenir
}

void SimgePenceresi(EbenezerApp* main, CUser* u)
{
	(void) main;
	const Klan& k = s_klanlar[u->m_pUserData->m_bKnights];
	Pencere p;
	p.No     = W_KLAN_SIMGE;
	p.Baslik = "Register Knights Symbol";
	p.Metin  = fmt::format("Simge pelerinin ustunde gorunur. Oyun klasorune (KnightOnLine.exe'nin yanina) "
						   "simge.bmp koy: 24 ya da 32 bit BMP, en iyisi 32x32. Mor (255,0,255) renk saydam olur. "
						   "Sonra 'Yukle'.\nSimdiki simge: {}",
		 k.Simge.empty() ? "yok" : "var");
	SartSatirlari(p, s_ayar.SimgeGrade, s_ayar.SimgeSadeceKnights, s_ayar.SimgeEsya, s_ayar.SimgeEsyaAdet,
		s_ayar.SimgeFiyat);
	p.Dugme_(1, "Yukle");
	if (!k.Simge.empty())
		p.Dugme_(2, "Simgeyi kaldir");
	p.Dugme_(GERI, "Kapat");
	PencereGonder(u, p);
}

// Sarvice > Cape: orijinal pelerin magazasi ekrani (istemci co_KnightsMantleShop_us.uif)
void DukkanGonder(EbenezerApp* main, CUser* u)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	CKnights* pK     = id > 0 ? main->GetKnightsPtr(id) : nullptr;
	if (pK == nullptr)
		return Yaz(u, "You are not in a clan.");
	const Klan& k = s_klanlar[id];
	std::vector<char> buf(1024, 0);
	int idx = 0;
	SetByte(buf.data(), WIZ_MYKO_PENCERE, idx);
	SetByte(buf.data(), P_DUKKAN, idx);
	SetByte(buf.data(), 1, idx);
	SetByte(buf.data(), static_cast<uint8_t>(pK->m_byGrade), idx);
	SetByte(buf.data(), static_cast<uint8_t>(s_ayar.PelerinGrade), idx);
	SetByte(buf.data(), KlanLideri(u) ? 1 : 0, idx);
	SetByte(buf.data(), (k.Anahtar || k.Pelerin > 0) ? 1 : 0, idx);
	SetShort(buf.data(), k.Pelerin, idx);
	SetDWORD(buf.data(), static_cast<uint32_t>(s_ayar.AnahtarFiyat), idx);
	SetDWORD(buf.data(), static_cast<uint32_t>(s_ayar.AnahtarEsya), idx);
	SetByte(buf.data(), static_cast<uint8_t>(std::size(PELERIN_RENKLERI)), idx);
	for (const auto& r : PELERIN_RENKLERI)
	{
		SetByte(buf.data(), static_cast<uint8_t>(r.Renk), idx);
		SetString2(buf.data(), r.Ad, idx);
		SetDWORD(buf.data(), static_cast<uint32_t>(PelerinFiyati(r.Renk)), idx);
		SetDWORD(buf.data(), static_cast<uint32_t>(PelerinFiyati(r.Renk + DESEN)), idx);
	}
	SetByte(buf.data(), static_cast<uint8_t>(DESEN_SAYISI), idx);
	u->Send(buf.data(), idx);
}

// Sarvice > Register Knights Symbol: orijinal simge ekrani (istemci co_knights_crest_us.uif)
void SimgeEkrani(EbenezerApp* main, CUser* u)
{
	(void) main;
	const Klan& k = s_klanlar[u->m_pUserData->m_bKnights];
	char buf[64] {};
	int idx = 0;
	SetByte(buf, WIZ_MYKO_PENCERE, idx);
	SetByte(buf, P_DUKKAN, idx);
	SetByte(buf, 2, idx);
	SetDWORD(buf, static_cast<uint32_t>(s_ayar.SimgeFiyat), idx);
	SetByte(buf, k.Simge.empty() ? 0 : 1, idx);
	u->Send(buf, idx);
}

void SimgeAl(EbenezerApp* main, CUser* u, const std::string& veri)
{
	const std::string eksik = SartEksik(main, u, s_ayar.SimgeGrade, s_ayar.SimgeSadeceKnights, s_ayar.SimgeEsya,
		s_ayar.SimgeEsyaAdet, s_ayar.SimgeFiyat);
	if (!eksik.empty())
		return Yaz(u, eksik);
	if (veri.size() != SIMGE_BAYT)
		return Yaz(u, "The symbol could not be read.");
	if (!SartOde(u, s_ayar.SimgeEsya, s_ayar.SimgeEsyaAdet, s_ayar.SimgeFiyat))
		return Yaz(u, "Payment failed.");
	const int16_t id    = u->m_pUserData->m_bKnights;
	s_klanlar[id].Simge = veri;
	SimgeKaydet(id);
	SimgeGonder(main, nullptr, id);
	KlanUyelerineYaz(main, id, "Your clan's Knights symbol has been registered.");
}

void KlanPenceresi(EbenezerApp* main, CUser* u)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	CKnights* pK     = id > 0 ? main->GetKnightsPtr(id) : nullptr;
	if (pK == nullptr)
		return Yaz(u, "Bir klanin uyesi degilsin.");

	const Klan& k = s_klanlar[id];
	Pencere p;
	p.No     = W_KLAN;
	p.Baslik = fmt::format("Klan: {}", pK->m_strName);

	const int16_t etkin = EtkinPelerin(id);
	std::string m = fmt::format("Pelerin: {}{}\nSimge: {}\n", PelerinAdi(etkin),
		(etkin > 0 && etkin != k.Pelerin) ? " (ittifak lideri pelerini)" : "", k.Simge.empty() ? "yok" : "var");

	if (k.Ittifak > 0)
	{
		m += fmt::format("Ittifak lideri: {}\nIttifak sohbeti: +ic mesaj\n", KlanAdi(main, k.Ittifak));
		for (int16_t uye : IttifakUyeleri(k.Ittifak))
			p.Satir_(0, 0, KlanAdi(main, uye), uye == k.Ittifak ? C_ALTIN : C_YAZI);
	}
	else
	{
		m += "Ittifak: yok\n";
	}

	auto davet = s_davetler.find(id);
	const bool davetVar = davet != s_davetler.end() && Simdi() - davet->second.second < 600;
	if (davetVar)
		m += fmt::format("\n{} klani sizi ittifaka davet ediyor.", KlanAdi(main, davet->second.first));

	if (KlanLideri(u))
	{
		m += "\nPelerin: Knight Clerk (Exchanging the cape key) ve Sarvice [Cape Merchant].\n";
		if (k.Ittifak == 0 || k.Ittifak == id)
			p.Dugme_(2, "Ittifaka davet et");
		if (k.Ittifak > 0 && k.Ittifak != id)
			p.Dugme_(3, "Ittifaktan ayril");
		if (k.Ittifak == id)
			p.Dugme_(4, "Ittifaki dagit");
		if (davetVar && k.Ittifak == 0)
		{
			p.Dugme_(5, "Daveti kabul et");
			p.Dugme_(6, "Reddet");
		}
	}
	else
	{
		m += "\nPelerin ve ittifak islerini klan lideri yapar.";
	}

	p.Metin = m;
	PencereGonder(u, p);
}

void KlanTik(EbenezerApp* main, CUser* u, uint16_t pencere, uint32_t dugme, const std::string& girdi)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	CKnights* pK     = id > 0 ? main->GetKnightsPtr(id) : nullptr;
	if (pK == nullptr || !KlanLideri(u))
		return;
	Klan& k = s_klanlar[id];

	if (pencere == W_KLAN_SIMGE)
	{
		if (dugme == 2 && !k.Simge.empty())
		{
			if (!KlanNpcYakin(main, u))
				return Yaz(u, "You are too far from the NPC.");
			k.Simge.clear();
			SimgeKaydet(id);
			SimgeGonder(main, nullptr, id);
			return SimgePenceresi(main, u);
		}
		if (dugme == GERI)
			return PencereKapat(u);
		return;
	}

	if (pencere == W_KLAN)
	{
		if (dugme == 2)
		{
			Pencere p;
			p.No     = W_KLAN_DAVET;
			p.Baslik = "Ittifak daveti";
			p.Metin  = fmt::format("Davet edilecek klanin adini yaz. Ayni ulkeden olmali; ittifak en fazla {} klan.",
				 s_ayar.IttifakEnCok);
			p.Giris  = 2;
			p.Ipucu  = "klan adi";
			p.Dugme_(1, "Davet et");
			p.Dugme_(2, "Geri");
			return PencereGonder(u, p);
		}

		if (dugme == 3 && k.Ittifak > 0 && k.Ittifak != id)
		{
			const int16_t lider = k.Ittifak;
			k.Ittifak           = 0;
			KlanKaydet(id);
			if (IttifakUyeleri(lider).size() <= 1)
			{
				s_klanlar[lider].Ittifak = 0;
				KlanKaydet(lider);
			}
			KlanUyelerineYaz(main, id, "Klanin ittifaktan ayrildi.");
			KlanUyelerineYaz(main, lider, fmt::format("{} klani ittifaktan ayrildi.", pK->m_strName));
			PelerinListesiGonder(main, nullptr);
			return KlanPenceresi(main, u);
		}

		if (dugme == 4 && k.Ittifak == id)
		{
			for (int16_t uye : IttifakUyeleri(id))
			{
				s_klanlar[uye].Ittifak = 0;
				KlanKaydet(uye);
				KlanUyelerineYaz(main, uye, "Ittifak dagitildi.");
			}
			PelerinListesiGonder(main, nullptr);
			return KlanPenceresi(main, u);
		}

		if ((dugme == 5 || dugme == 6) && k.Ittifak == 0)
		{
			auto davet = s_davetler.find(id);
			if (davet == s_davetler.end())
				return KlanPenceresi(main, u);
			const int16_t lider = davet->second.first;
			s_davetler.erase(davet);
			if (dugme == 6)
			{
				KlanUyelerineYaz(main, lider, fmt::format("{} klani ittifak davetini reddetti.", pK->m_strName));
				return KlanPenceresi(main, u);
			}

			CKnights* pL = main->GetKnightsPtr(lider);
			Klan& l      = s_klanlar[lider];
			if (pL == nullptr || (l.Ittifak != 0 && l.Ittifak != lider) || pL->m_byNation != pK->m_byNation)
				return Yaz(u, "Davet artik gecerli degil.");
			if (static_cast<int>(IttifakUyeleri(lider).size()) >= std::max(2, s_ayar.IttifakEnCok))
				return Yaz(u, "Ittifak dolu.");

			l.Ittifak = lider;
			k.Ittifak = lider;
			KlanKaydet(lider);
			KlanKaydet(id);
			for (int16_t uye : IttifakUyeleri(lider))
				KlanUyelerineYaz(main, uye, fmt::format("{} klani ittifaka katildi.", pK->m_strName));
			PelerinListesiGonder(main, nullptr);
			return KlanPenceresi(main, u);
		}
		return;
	}

	if (pencere == W_KLAN_DAVET)
	{
		if (dugme != 1)
			return KlanPenceresi(main, u);
		if (k.Ittifak != 0 && k.Ittifak != id)
			return Yaz(u, "Sadece ittifak lideri davet edebilir.");

		std::string ad = girdi;
		rtrim(ad);
		CKnights* pH = nullptr;
		for (auto& [kid, pKn] : main->m_KnightsMap.m_UserTypeMap)
		{
			(void) kid;
			if (pKn != nullptr && AyniAd(pKn->m_strName, ad))
			{
				pH = pKn;
				break;
			}
		}
		if (pH == nullptr)
			return Yaz(u, "Bu isimde klan yok.");
		if (pH->m_sIndex == id)
			return Yaz(u, "Kendi klanini davet edemezsin.");
		if (pH->m_byNation != pK->m_byNation)
			return Yaz(u, "Sadece kendi ulkenden bir klani davet edebilirsin.");
		if (s_klanlar[pH->m_sIndex].Ittifak != 0)
			return Yaz(u, "Bu klan zaten bir ittifakta.");
		if (static_cast<int>(IttifakUyeleri(id).size()) >= std::max(2, s_ayar.IttifakEnCok))
			return Yaz(u, "Ittifak dolu.");

		s_davetler[pH->m_sIndex] = { id, Simdi() };
		KlanUyelerineYaz(main, pH->m_sIndex,
			fmt::format("{} klani sizi ittifaka davet etti. Klan lideri +klan yazip kabul edebilir (10 dk).",
				pK->m_strName));
		Yaz(u, fmt::format("{} klanina ittifak daveti gonderildi.", pH->m_strName));
		return KlanPenceresi(main, u);
	}
}

void IttifakSohbet(EbenezerApp* main, CUser* u, const std::string& metin)
{
	const int16_t id = u->m_pUserData->m_bKnights;
	auto it          = s_klanlar.find(id);
	if (id <= 0 || it == s_klanlar.end() || it->second.Ittifak <= 0)
		return Yaz(u, "Klanin bir ittifakta degil.");
	if (metin.empty())
		return Yaz(u, "Kullanim: +ic mesaj");

	const int16_t lider = it->second.Ittifak;
	const std::string ad = fmt::format("[Ittifak] {}", Ad(u));
	for (auto& o : Oyuncular(main))
	{
		auto ok = s_klanlar.find(o->m_pUserData->m_bKnights);
		if (ok != s_klanlar.end() && ok->second.Ittifak == lider)
			SohbetGonder(main, KNIGHTS_CHAT, ad, metin, 0, o.get());
	}
}

// ============================================================================================
// Donusum
// ============================================================================================

void DonusumPenceresi(CUser* u)
{
	Pencere p;
	p.No     = W_DONUSUM;
	p.Baslik = "Donusum";
	p.Metin  = fmt::format("Bir yaratigin kiligina girersin; moblar sana saldirmaz. Saldirinca, olunce ya da sure "
						   "bitince biter.\nBedel: 1 Transformation Gem{}.",
		 s_ayar.DonusumGold > 0 ? fmt::format(" (yoksa {} gold)", Para(s_ayar.DonusumGold)) : std::string());

	uint32_t i = SATIR_100;
	for (const Donusum& d : s_donusumler)
	{
		const bool olur = u->m_pUserData->m_bLevel >= d.Seviye;
		p.Satir_(i, 0, fmt::format("{}  (seviye {}, {})", d.Ad, d.Seviye, Sure(d.Sure)), olur ? C_ALTIN : C_SOLUK);
		i++;
		if (p.Satirlar.size() >= 40)
			break;
	}
	if (s_donusumler.empty())
		p.Satir_(0, 0, "MAGIC_TYPE6 tablosunda donusum yok.", C_SOLUK);
	if (u->m_sMykoDonusum != 0)
		p.Dugme_(1, "Donusumu bitir");
	PencereGonder(u, p);
}

void DonusumTik(CUser* u, uint32_t dugme)
{
	if (dugme == 1 && u->m_sMykoDonusum != 0)
	{
		u->MykoDonusumBitir();
		PencereKapat(u);
		return;
	}

	if (dugme < SATIR_100 || static_cast<size_t>(dugme - SATIR_100) >= s_donusumler.size())
		return;
	const size_t sira = static_cast<size_t>(dugme - SATIR_100);

	const Donusum& d = s_donusumler[sira];
	if (u->m_pUserData->m_bLevel < d.Seviye)
		return Yaz(u, fmt::format("Bu donusum icin en az seviye {} olmalisin.", d.Seviye));
	if (u->m_bResHpType == USER_DEAD || u->m_pUserData->m_sHp <= 0)
		return;
	if (u->m_bMykoPazar)
		return Yaz(u, "Pazar acikken donusulemez.");

	if (u->CheckExistItem(TRANSFORMATION_GEM, 1))
	{
		if (!u->RobItem(TRANSFORMATION_GEM, 1))
			return Yaz(u, "Transformation Gem alinamadi.");
	}
	else if (s_ayar.DonusumGold > 0)
	{
		if (!u->GoldLose(s_ayar.DonusumGold))
			return Yaz(u, "Transformation Gem ya da yeterli gold yok.");
	}
	else
	{
		return Yaz(u, "Transformation Gem gerekli.");
	}

	const bool yeni         = u->m_sMykoDonusum == 0;
	u->m_sMykoDonusum       = static_cast<int16_t>(d.Resim);
	u->m_sMykoDonusumBoy    = static_cast<int16_t>(std::clamp(d.Boy, 30, 250));
	u->m_fMykoDonusumBitis  = TimeGet() + std::max(60, d.Sure);
	u->MykoDonusumGonder(nullptr);
	if (yeni)
		u->Send2AI_UserUpdateInfo();
	Yaz(u, fmt::format("{} kiligina girdin ({}).", d.Ad, Sure(d.Sure)));
	PencereKapat(u);
}

void DonusumleriYukle()
{
	s_donusumler.clear();
	auto rows = Satirlar("SELECT t.iNum, t.Name, t.Size, t.TransformID, t.Duration, m.SkillLevel FROM MAGIC_TYPE6 t "
						 "JOIN MAGIC m ON m.MagicNum = t.iNum WHERE t.UserSkillUse = 1 AND t.TransformID > 0 ORDER BY "
						 "m.SkillLevel, t.iNum",
		{}, 6);
	for (auto& r : rows)
	{
		Donusum d;
		d.Magic  = static_cast<int>(Sayi(r[0]));
		d.Ad     = r[1].empty() ? fmt::format("Donusum {}", d.Magic) : r[1];
		d.Boy    = static_cast<int>(Sayi(r[2], 100));
		d.Resim  = static_cast<int>(Sayi(r[3]));
		d.Sure   = static_cast<int>(Sayi(r[4], 3600));
		d.Seviye = std::max(1, static_cast<int>(Sayi(r[5], 1)));
		if (d.Sure <= 0)
			d.Sure = 3600;
		if (d.Resim > 0)
			s_donusumler.push_back(d);
	}
}

} // namespace

// ============================================================================================
// Disariya acik
// ============================================================================================

void Init(EbenezerApp* main)
{
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	s_main = main;

	const std::string tablolar = R"SQL(
IF OBJECT_ID('dbo.MYKO_KRAL', 'U') IS NULL
CREATE TABLE dbo.MYKO_KRAL (
	bNation tinyint NOT NULL PRIMARY KEY,
	strKral varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NULL,
	nHazine bigint NOT NULL DEFAULT 0,
	nExpYuzde int NOT NULL DEFAULT 0,
	nExpBitis bigint NOT NULL DEFAULT 0,
	nExpSon bigint NOT NULL DEFAULT 0
);
IF OBJECT_ID('dbo.MYKO_KIRALIK', 'U') IS NULL
CREATE TABLE dbo.MYKO_KIRALIK (
	nId int IDENTITY(1,1) NOT NULL PRIMARY KEY,
	strSahip varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	strKiraci varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NULL,
	nItem int NOT NULL,
	sDur smallint NOT NULL,
	nSerial bigint NOT NULL,
	nFiyat int NOT NULL,
	sSaat smallint NOT NULL,
	nBitis bigint NOT NULL DEFAULT 0,
	bDurum tinyint NOT NULL DEFAULT 0,
	nBekleyenGold int NOT NULL DEFAULT 0
);
IF OBJECT_ID('dbo.MYKO_KALE', 'U') IS NULL
CREATE TABLE dbo.MYKO_KALE (
	nId int NOT NULL PRIMARY KEY,
	sKlan smallint NOT NULL DEFAULT 0,
	nTarih bigint NOT NULL DEFAULT 0
);
IF OBJECT_ID('dbo.MYKO_KLAN', 'U') IS NULL
CREATE TABLE dbo.MYKO_KLAN (
	IDNum smallint NOT NULL PRIMARY KEY,
	sPelerin smallint NOT NULL DEFAULT 0,
	sIttifak smallint NOT NULL DEFAULT 0
);
)SQL";

	s_dbHazir = Calistir(tablolar, {});
	if (!s_dbHazir)
	{
		spdlog::error("MykoSistem::Init: MYKO_KRAL / MYKO_KIRALIK / MYKO_KALE / MYKO_KLAN tablolari "
					  "olusturulamadi. Kral, kiralama, kale ve pelerin kayitlari tutulamayacak.");
	}
	else
	{
		for (auto& r : Satirlar("SELECT bNation, ISNULL(strKral, ''), nHazine, nExpYuzde, nExpBitis, nExpSon FROM "
								"MYKO_KRAL",
				 {}, 6))
		{
			const int ulke = static_cast<int>(Sayi(r[0]));
			if (!UlkeGecerli(ulke))
				continue;
			Kral& k    = s_kral[ulke];
			k.Ad       = r[1];
			k.Hazine   = Sayi(r[2]);
			k.ExpYuzde = static_cast<int>(Sayi(r[3]));
			k.ExpBitis = Sayi(r[4]);
			k.ExpSon   = Sayi(r[5]);
		}

		for (auto& r : Satirlar("SELECT nId, strSahip, ISNULL(strKiraci, ''), nItem, sDur, nSerial, nFiyat, sSaat, "
								"nBitis, bDurum, nBekleyenGold FROM MYKO_KIRALIK WHERE bDurum < 3 OR nBekleyenGold > 0",
				 {}, 11))
		{
			Kira k;
			k.Id       = static_cast<int>(Sayi(r[0]));
			k.Sahip    = r[1];
			k.Kiraci   = r[2];
			k.Esya     = static_cast<int>(Sayi(r[3]));
			k.Dur      = static_cast<int16_t>(Sayi(r[4]));
			k.Serial   = Sayi(r[5]);
			k.Fiyat    = static_cast<int>(Sayi(r[6]));
			k.Saat     = static_cast<int>(Sayi(r[7]));
			k.Bitis    = Sayi(r[8]);
			k.Durum    = static_cast<int>(Sayi(r[9]));
			k.Bekleyen = static_cast<int>(Sayi(r[10]));
			if (k.Id > 0)
				s_kiralar[k.Id] = k;
		}

		for (auto& r : Satirlar("SELECT sKlan, nTarih FROM MYKO_KALE WHERE nId = 1", {}, 2))
		{
			s_kaleSahip      = static_cast<int16_t>(Sayi(r[0]));
			s_kaleSahipTarih = Sayi(r[1]);
		}

		for (auto& r : Satirlar("SELECT IDNum, sPelerin, sIttifak FROM MYKO_KLAN", {}, 3))
		{
			Klan k;
			k.Pelerin = static_cast<int16_t>(Sayi(r[1]));
			if (!PelerinGecerli(k.Pelerin))
				k.Pelerin = 0;
			k.Ittifak = static_cast<int16_t>(Sayi(r[2]));
			s_klanlar[static_cast<int16_t>(Sayi(r[0]))] = k;
		}

		Calistir("UPDATE K_NPC SET strName = 'Sarvice [Cape Merchant]' WHERE LOWER(strName) LIKE '%[[]mantle]%'", {});

		// orijinal pelerin sistemi: bAnahtar sutunu. Ilk eklendiginde eski (kendi cizdigimiz) pelerinler silinir.
		if (Calistir("IF COL_LENGTH('dbo.MYKO_KLAN', 'bAnahtar') IS NULL BEGIN ALTER TABLE dbo.MYKO_KLAN ADD bAnahtar "
					 "tinyint NOT NULL CONSTRAINT DF_MYKO_KLAN_bAnahtar DEFAULT 0; EXEC('UPDATE dbo.MYKO_KLAN SET "
					 "sPelerin = 0') END",
				{}))
		{
			for (auto& r : Satirlar("SELECT IDNum, sPelerin, bAnahtar FROM MYKO_KLAN", {}, 3))
			{
				Klan& k   = s_klanlar[static_cast<int16_t>(Sayi(r[0]))];
				k.Pelerin = static_cast<int16_t>(Sayi(r[1]));
				if (!PelerinGecerli(k.Pelerin))
					k.Pelerin = 0;
				k.Anahtar = Sayi(r[2]) != 0;
			}
		}

		// klan simgesi (sonradan eklenen sutun)
		if (Calistir("IF COL_LENGTH('dbo.MYKO_KLAN', 'strSimge') IS NULL ALTER TABLE dbo.MYKO_KLAN ADD strSimge "
					 "varchar(4200) NULL",
				{}))
		{
			for (auto& r : Satirlar("SELECT IDNum, ISNULL(strSimge, '') FROM MYKO_KLAN", {}, 2))
			{
				std::string b = HexCoz(r[1]);
				if (b.size() == SIMGE_BAYT)
					s_klanlar[static_cast<int16_t>(Sayi(r[0]))].Simge = b;
			}
		}
	}

	DonusumleriYukle();

	spdlog::info("MykoSistem: kral K={} E={}, {} kiralik kaydi, kale sahibi {}, {} klan kaydi, {} donusum",
		s_kral[1].Ad, s_kral[2].Ad, s_kiralar.size(), s_kaleSahip, s_klanlar.size(), s_donusumler.size());
}

void LoadAyarlar(::CIni& ini)
{
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	Ayar a;
	a.KralAcik           = ini.GetInt("MYKO", "KRAL_SECIM_OTOMATIK", 1) != 0;
	a.KralGunleri        = GunListesi(ini.GetString("MYKO", "KRAL_SECIM_GUNLERI", "0"));
	a.KralSaat           = std::clamp(ini.GetInt("MYKO", "KRAL_SECIM_SAAT", 19), 0, 23);
	a.KralAdayDk         = std::clamp(ini.GetInt("MYKO", "KRAL_ADAY_DK", 60), 1, 1440);
	a.KralOyDk           = std::clamp(ini.GetInt("MYKO", "KRAL_OY_DK", 60), 1, 1440);
	a.KralAdaySeviye     = std::clamp(ini.GetInt("MYKO", "KRAL_ADAY_SEVIYE", 30), 1, 83);
	a.KralOySeviye       = std::clamp(ini.GetInt("MYKO", "KRAL_OY_SEVIYE", 10), 1, 83);
	a.KralVergi          = std::clamp(ini.GetInt("MYKO", "KRAL_VERGI_YUZDE", 10), 0, 50);
	a.KralExpEnCok       = std::clamp(ini.GetInt("MYKO", "KRAL_EXP_EN_COK", 50), 5, 200);
	a.KralExpBeklemeSaat = std::clamp(ini.GetInt("MYKO", "KRAL_EXP_BEKLEME_SAAT", 6), 0, 168);

	a.KiraAcik           = ini.GetInt("MYKO", "KIRA_ACIK", 1) != 0;
	a.KiraEnCokSaat      = std::clamp(ini.GetInt("MYKO", "KIRA_EN_COK_SAAT", 168), 1, 720);

	a.KaleAcik           = ini.GetInt("MYKO", "KALE_OTOMATIK", 1) != 0;
	a.KaleGunleri        = GunListesi(ini.GetString("MYKO", "KALE_GUNLERI", "0"));
	a.KaleSaat           = std::clamp(ini.GetInt("MYKO", "KALE_SAAT", 21), 0, 23);
	a.KaleDakika         = std::clamp(ini.GetInt("MYKO", "KALE_DAKIKA", 0), 0, 59);
	a.KaleSureDk         = std::clamp(ini.GetInt("MYKO", "KALE_SURE_DK", 60), 10, 600);
	a.KaleBekciMob       = ini.GetInt("MYKO", "KALE_BEKCI_MOB", 2423);
	a.KaleX              = std::clamp(ini.GetInt("MYKO", "KALE_X", 512), 1, 4096);
	a.KaleZ              = std::clamp(ini.GetInt("MYKO", "KALE_Z", 512), 1, 4096);
	a.KaleGirisX         = std::clamp(ini.GetInt("MYKO", "KALE_GIRIS_X", a.KaleX), 1, 4096);
	a.KaleGirisZ         = std::clamp(ini.GetInt("MYKO", "KALE_GIRIS_Z", a.KaleZ - 30), 1, 4096);
	a.KaleBekciSn        = std::clamp(ini.GetInt("MYKO", "KALE_BEKCI_DOGMA_SN", 60), 5, 3600);
	a.KaleOdulGold       = std::clamp(ini.GetInt("MYKO", "KALE_ODUL_GOLD", 1000000), 0, 100000000);
	a.KaleOdulNp         = std::clamp(ini.GetInt("MYKO", "KALE_ODUL_NP", 500), 0, 100000);
	a.KaleSeviye         = std::clamp(ini.GetInt("MYKO", "KALE_SEVIYE", 30), 1, 83);

	a.AnahtarFiyat       = std::clamp(ini.GetInt("MYKO", "PELERIN_ANAHTAR_FIYAT", 10000000), 0, 2000000000);
	a.AnahtarEsya        = std::max(0, ini.GetInt("MYKO", "PELERIN_ANAHTAR_ESYA", 910045000));
	a.AnahtarEsyaAdet    = std::clamp(ini.GetInt("MYKO", "PELERIN_ANAHTAR_ESYA_ADET", 1), 1, 9999);
	a.PelerinGrade       = std::clamp(ini.GetInt("MYKO", "PELERIN_GRADE", 3), 0, 5);
	for (int kod : { 1, 2, 3, 4, 5, 7, 8, 101, 102, 103, 104, 105, 107, 108 })
	{
		const int f = ini.GetInt("MYKO", fmt::format("PELERIN_FIYAT_{}", kod).c_str(), -1);
		if (f >= 0)
			a.PelerinFiyatlari[kod] = std::min(f, 2000000000);
	}
	a.PelerinSadeceKnights = ini.GetInt("MYKO", "PELERIN_SADECE_KNIGHTS", 0) != 0;
	a.SimgeFiyat         = std::clamp(ini.GetInt("MYKO", "SIMGE_FIYAT", 5000000), 0, 2000000000);
	a.SimgeEsya          = std::max(0, ini.GetInt("MYKO", "SIMGE_ESYA", 0));
	a.SimgeEsyaAdet      = std::clamp(ini.GetInt("MYKO", "SIMGE_ESYA_ADET", 1), 1, 9999);
	a.SimgeGrade         = std::clamp(ini.GetInt("MYKO", "SIMGE_GRADE", 0), 0, 5);
	a.SimgeSadeceKnights = ini.GetInt("MYKO", "SIMGE_SADECE_KNIGHTS", 0) != 0;
	a.NpcMesafe          = std::clamp(ini.GetInt("MYKO", "KLAN_NPC_MESAFE", 15), 3, 100);
	a.IttifakEnCok       = std::clamp(ini.GetInt("MYKO", "ITTIFAK_EN_COK", 4), 2, 10);

	a.DonusumAcik        = ini.GetInt("MYKO", "DONUSUM_ACIK", 1) != 0;
	a.DonusumGold        = std::clamp(ini.GetInt("MYKO", "DONUSUM_GOLD", 50000), 0, 100000000);
	s_ayar               = a;
}

// ---- klan grade (1299): klan puani = uyelerin toplam NP'si, grade = puan / 24 esiklerine gore (EbenezerApp::GetKnightsGrade).
// Resmi sunucuda bunu SQL isi yapardi; burada 10 dakikada bir (ilki acilistan 1 dk sonra) KNIGHTS.Points ve
// ulke ici siralama (Ranking) guncellenir, degisen klanlarin grade'i herkese gider (KNIGHTS_ALLLIST_REQ, ilk 5 = siralama efekti).
void KlanGradeGuncelle(EbenezerApp* main)
{
	const std::string guncelle = R"SQL(
UPDATE K SET Points = CAST(CASE WHEN T.Toplam > 2000000000 THEN 2000000000 ELSE T.Toplam END AS int)
FROM KNIGHTS K
CROSS APPLY (SELECT ISNULL(SUM(CAST(U.Loyalty AS bigint)), 0) AS Toplam FROM USERDATA U WHERE U.Knights = K.IDNum) T
WHERE K.Points <> CAST(CASE WHEN T.Toplam > 2000000000 THEN 2000000000 ELSE T.Toplam END AS int);
;WITH R AS (SELECT IDNum, ROW_NUMBER() OVER (PARTITION BY Nation ORDER BY Points DESC, IDNum) AS Sira FROM KNIGHTS WHERE Points > 0)
UPDATE K SET Ranking = CASE WHEN R.Sira IS NULL OR R.Sira > 255 THEN 0 ELSE R.Sira END
FROM KNIGHTS K LEFT JOIN R ON R.IDNum = K.IDNum
WHERE K.Ranking <> CASE WHEN R.Sira IS NULL OR R.Sira > 255 THEN 0 ELSE R.Sira END;
)SQL";
	if (!Calistir(guncelle, {}))
		return;

	auto satirlar = Satirlar("SELECT IDNum, Points, Ranking FROM KNIGHTS", {}, 3);

	// KnightsManager::RecvKnightsAllList bicimi: uint8 adet, adet x (int16 klan, uint32 puan, uint8 sira)
	size_t i = 0;
	while (i < satirlar.size())
	{
		char buf[512] {};
		int idx      = 0;
		int adetYeri = idx;
		SetByte(buf, 0, idx);
		int adet = 0;
		for (; i < satirlar.size() && adet < 60; i++)
		{
			const auto& r = satirlar[i];
			const int id  = std::atoi(r[0].c_str());
			if (id <= 0 || main->m_KnightsMap.GetData(id) == nullptr)
				continue;
			SetShort(buf, static_cast<int16_t>(id), idx);
			SetDWORD(buf, static_cast<uint32_t>(std::max(0, std::atoi(r[1].c_str()))), idx);
			SetByte(buf, static_cast<uint8_t>(std::clamp(std::atoi(r[2].c_str()), 0, 255)), idx);
			adet++;
		}
		if (adet == 0)
			continue;
		int t = adetYeri;
		SetByte(buf, static_cast<uint8_t>(adet), t);
		main->m_KnightsManager.RecvKnightsAllList(buf);
	}
}

void Tick(EbenezerApp* main)
{
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	const DateTime now = DateTime::GetNow();

	KralZamanlayici(main, now);
	KaleZamanlayici(main, now);

	static int64_t s_son = 0;
	const int64_t t      = Simdi();
	if (t - s_son >= 60)
	{
		s_son = t;
		KiraZamanlayici(main);
		static int64_t s_klanSon = 0;
		if (s_klanSon == 0)
			s_klanSon = t - 540; // ilk guncelleme acilistan ~1 dk sonra
		else if (t - s_klanSon >= 600)
		{
			s_klanSon = t;
			KlanGradeGuncelle(main);
			PelerinListesiGonder(main, nullptr); // grade 4-5: pelerin gizlenir, 3+: geri gelir
		}
		for (int ulke = 1; ulke <= 2; ulke++)
			if (s_kral[ulke].Kirli)
				KralKaydet(ulke);
	}
}

bool OyuncuKomutu(EbenezerApp* main, CUser* u, std::string_view text)
{
	if (u == nullptr || text.empty() || text[0] != '+')
		return false;

	std::string s(text.substr(1));
	const size_t bosluk = s.find(' ');
	const std::string komut = Kucuk(s.substr(0, bosluk));
	std::string kalan       = bosluk == std::string::npos ? std::string() : s.substr(bosluk + 1);
	rtrim(kalan);

	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	if (komut == "kral")
	{
		KralPenceresi(u);
		return true;
	}
	if (komut == "kira" || komut == "kiralik")
	{
		if (!s_ayar.KiraAcik)
			Yaz(u, "Kiralama bu sunucuda kapali.");
		else
			KiraPenceresi(u);
		return true;
	}
	if (komut == "kale" || komut == "delos" || komut == "csw")
	{
		KalePenceresi(main, u);
		return true;
	}
	if (komut == "klan" || komut == "pelerin" || komut == "ittifak")
	{
		KlanPenceresi(main, u);
		return true;
	}
	if (komut == "ic")
	{
		IttifakSohbet(main, u, kalan);
		return true;
	}
	if (komut == "donusum" || komut == "transform")
	{
		if (!s_ayar.DonusumAcik)
			Yaz(u, "Donusum bu sunucuda kapali.");
		else
			DonusumPenceresi(u);
		return true;
	}
	return false;
}

void KnightClerk(CUser* u, int16_t nid)
{
	if (u == nullptr)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	s_klanNpc[u->GetSocketID()] = nid;
	s_klerkKok.insert(u->GetSocketID());
}

bool KnightClerkMenuEk(CUser* u, int32_t* mesajlar, int32_t* olaylar, int n)
{
	if (u == nullptr)
		return false;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	if (s_klerkKok.erase(u->GetSocketID()) == 0)
		return false;
	auto it = s_klanNpc.find(u->GetSocketID());
	if (it == s_klanNpc.end() || it->second != u->m_sEventNid)
		return false;
	for (int i = 0; i < n; i++)
	{
		if (mesajlar[i] < 0)
		{
			mesajlar[i] = MENU_ANAHTAR;
			olaylar[i]  = E_KLERK_ANAHTAR;
			return true;
		}
	}
	return false;
}

void PelerinNpc(EbenezerApp* main, CUser* u, int16_t nid)
{
	(void) main;
	if (u == nullptr)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	s_klanNpc[u->GetSocketID()] = nid;
	s_klerkKok.erase(u->GetSocketID());
	u->m_sEventNid = nid;
	SarviceMenu(u);
}

bool SecimAl(EbenezerApp* main, CUser* u, int olay)
{
	if (u == nullptr || olay < E_KLERK_ANAHTAR || olay >= E_ALIS + 1000)
		return false;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	for (int i = 0; i < MAX_MESSAGE_EVENT; i++)
		u->m_iSelMsgEvent[i] = -1;

	if (olay == E_KLERK_ANAHTAR)
		AnahtarDegistir(main, u);
	else if (olay == E_SARVICE_CIK)
	{
	}
	else if (olay == E_SARVICE_CAPE)
	{
		// orijinal pelerin magazasi ekrani; sartlar ekranin sag altinda yazar, Buy'da kontrol edilir
		DukkanGonder(main, u);
	}
	else if (olay == E_SARVICE_SIMGE)
	{
		CKnights* pK = main->GetKnightsPtr(u->m_pUserData->m_bKnights);
		if (pK == nullptr || !KlanLideri(u))
			Yaz(u, "Only the clan leader can do this.");
		else
			SimgeEkrani(main, u);
	}
	else if (olay > E_RENK && olay < E_RENK + 100)
		DesenMenu(u, olay - E_RENK);
	else if (olay > E_ALIS && olay < E_ALIS + 1000)
		PelerinAl(main, u, olay - E_ALIS);
	return true;
}

void NpcAdiDuzelt(char* ad, size_t boyut)
{
	if (ad == nullptr || boyut < 2)
		return;
	if (Kucuk(ad).find("[mantle]") == std::string::npos)
		return;
	const std::string yeni = "Sarvice [Cape Merchant]";
	const size_t n         = std::min(yeni.size(), boyut - 1);
	memcpy(ad, yeni.data(), n);
	ad[n] = '\0';
}

void KlanSifirla(EbenezerApp* main, int16_t id)
{
	if (id <= 0)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	// klan bozuldu / ayni numarayla yeniden kuruldu: pelerin, anahtar (Brain of Centaur) ve simge sifirlanir
	Klan& k   = s_klanlar[id];
	const bool bVardi = k.Pelerin != 0 || k.Anahtar || !k.Simge.empty() || k.Ittifak != 0;
	k.Pelerin = 0;
	k.Anahtar = false;
	k.Ittifak = 0;
	k.Simge.clear();
	for (auto& [diger, dk] : s_klanlar)
	{
		if (diger != id && dk.Ittifak == id)
		{
			dk.Ittifak = 0;
			KlanKaydet(diger);
		}
	}
	SimgeKaydet(id);
	if (bVardi && main != nullptr)
	{
		SimgeGonder(main, nullptr, id);
		PelerinListesiGonder(main, nullptr);
	}
}

void KlanGradeDegisti(EbenezerApp* main)
{
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	PelerinListesiGonder(main, nullptr);
}

void PaketAl(EbenezerApp* main, CUser* u, char* pBuf)
{
	if (u == nullptr || u->GetState() != CONNECTION_STATE_GAMESTART)
		return;

	int index         = 0;
	const uint8_t sub = GetByte(pBuf, index);
	if (sub == P_SIMGE_YUKLE)
	{
		const int kenar = GetShort(pBuf, index);
		if (kenar != SIMGE_KENAR)
			return Yaz(u, "Simge 32x32 olmali.");
		std::string veri(pBuf + index, SIMGE_BAYT);
		std::lock_guard<std::recursive_mutex> lock(s_kilit);
		SimgeAl(main, u, veri);
		return;
	}
	if (sub == P_PELERIN_AL)
	{
		const int kod = GetShort(pBuf, index);
		std::lock_guard<std::recursive_mutex> lock(s_kilit);
		PelerinAl(main, u, kod);
		return;
	}
	if (sub == P_ANAHTAR_AL)
	{
		std::lock_guard<std::recursive_mutex> lock(s_kilit);
		AnahtarDegistir(main, u);
		return;
	}
	if (sub != P_TIK)
		return;

	const uint16_t pencere = static_cast<uint16_t>(GetShort(pBuf, index));
	const uint32_t dugme   = GetDWORD(pBuf, index);
	const int len          = GetShort(pBuf, index);
	std::string girdi;
	if (len > 0 && len < 200)
	{
		char tmp[256] {};
		GetString(tmp, pBuf, len, index);
		girdi.assign(tmp, static_cast<size_t>(len));
		girdi = girdi.c_str();
		rtrim(girdi);
	}

	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	if (pencere >= W_KRAL && pencere <= W_KRAL_ODUL)
		KralTik(main, u, pencere, dugme, girdi);
	else if (pencere >= W_KIRA && pencere <= W_KIRA_VERDIKLERIM)
		KiraTik(main, u, pencere, dugme, girdi);
	else if (pencere == W_KALE)
		KaleTik(main, u, dugme);
	else if (pencere >= W_KLAN && pencere <= W_KLAN_SIMGE)
		KlanTik(main, u, pencere, dugme, girdi);
	else if (pencere == W_DONUSUM && s_ayar.DonusumAcik)
		DonusumTik(u, dugme);
}

void OyunaGirdi(EbenezerApp* main, CUser* u)
{
	if (u == nullptr)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	UnvanGonder(main, u);
	PelerinListesiGonder(main, u);
	for (auto& [id, k] : s_klanlar)
		if (!k.Simge.empty() && main->GetKnightsPtr(id) != nullptr)
			SimgeGonder(main, u, id);

	const int64_t t = Simdi();
	for (auto& [id, k] : s_kiralar)
	{
		(void) id;
		if (k.Durum == 1 && AyniAd(k.Kiraci, Ad(u)))
			Yaz(u, fmt::format("Kiraladigin bir esyanin kalan suresi: {}", Sure(k.Bitis - t)));
	}

	const int ulke = u->m_pUserData->m_bNation;
	if (UlkeGecerli(ulke) && s_kral[ulke].ExpBitis > t && s_kral[ulke].ExpYuzde > 0)
		Yaz(u, fmt::format("Kralin exp etkinligi suruyor: %{} (kalan {})", s_kral[ulke].ExpYuzde,
				   Sure(s_kral[ulke].ExpBitis - t)));
	if (s_kaleFaz == 1)
		Yaz(u, "Delos kale kusatmasi suruyor! Katilmak icin +kale");
}

void NpcOldu(EbenezerApp* main, CNpc* npc, CUser* katil)
{
	if (npc == nullptr)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	if (s_kaleFaz != 1 || npc->m_sCurZone != ZONE_DELOS || npc->m_sSid != s_ayar.KaleBekciMob)
		return;

	s_kaleBekciVar   = false;
	s_kaleBekciDogma = Simdi() + s_ayar.KaleBekciSn;

	if (katil == nullptr || katil->m_pUserData->m_bKnights <= 0)
	{
		Duyur(main, "[KALE] Kale bekcisi dustu ama vuranin klani yok; kale el degistirmedi.");
		return;
	}

	const int16_t klan = katil->m_pUserData->m_bKnights;
	if (klan == s_kaleTutan)
	{
		Duyur(main, fmt::format("[KALE] {} klani kaleyi korudu (bekciyi {} dusurdu).", KlanAdi(main, klan),
						Ad(katil)));
		return;
	}

	s_kaleTutan = klan;
	Duyur(main, fmt::format("[KALE] {} klani kaleyi ele gecirdi! (bekciyi {} dusurdu)", KlanAdi(main, klan),
					Ad(katil)));
	KaleBilgisiGonder(main, false);
}

int ExpBonus(CUser* u, int exp)
{
	if (u == nullptr || exp <= 0)
		return exp;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	const int ulke = u->m_pUserData->m_bNation;
	if (!UlkeGecerli(ulke))
		return exp;
	const Kral& k = s_kral[ulke];
	if (k.ExpYuzde <= 0 || k.ExpBitis <= Simdi())
		return exp;
	const int64_t yeni = static_cast<int64_t>(exp) + static_cast<int64_t>(exp) * k.ExpYuzde / 100;
	return static_cast<int>(std::min<int64_t>(yeni, 2000000000));
}

void NpcAlisVergisi(CUser* u, int64_t tutar)
{
	if (u == nullptr || tutar <= 0)
		return;
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	const int ulke = u->m_pUserData->m_bNation;
	if (!UlkeGecerli(ulke) || s_kral[ulke].Ad.empty() || s_ayar.KralVergi <= 0)
		return;
	s_kral[ulke].Hazine += tutar * s_ayar.KralVergi / 100;
	s_kral[ulke].Kirli   = true;
}

bool KiralikMi(int64_t serial)
{
	std::lock_guard<std::recursive_mutex> lock(s_kilit);
	return KiradaMi(serial);
}

void KiralikUyari(CUser* user)
{
	if (user != nullptr)
		user->SendGmFeedback("Bu esya kiralik: satilamaz, takas edilemez, pazara / depoya konamaz, upgrade edilemez.");
}

} // namespace MykoSistem

} // namespace Ebenezer
