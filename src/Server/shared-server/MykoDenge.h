#ifndef SERVER_SHAREDSERVER_MYKODENGE_H
#define SERVER_SHAREDSERVER_MYKODENGE_H

#pragma once

// Myko denge ayarlarinin sunucu tarafi (Ebenezer + AIServer ortak, sadece baslik dosyasi).
// Liste ve varsayilanlar: shared/MykoDengeTanim.h. Veritabani: MYKO_DENGE tablosu.

#include <shared/MykoDengeTanim.h>

#include <db-library/ConnectionManager.h>
#include <db-library/PoolConnection.h>
#include <db-library/utils.h>
#include <nanodbc/nanodbc.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <unordered_map>

namespace MykoDenge
{

namespace detay
{
inline std::array<std::atomic<double>, ADET>& Degerler()
{
	static std::array<std::atomic<double>, ADET>* dizi = []
	{
		auto* p = new std::array<std::atomic<double>, ADET>();
		for (int i = 0; i < ADET; i++)
			(*p)[i].store(TanimAl(i).Varsayilan, std::memory_order_relaxed);
		return p;
	}();
	return *dizi;
}
} // namespace detay

// Guncel deger (veritabani okunamazsa varsayilan).
inline double Al(Anahtar a)
{
	if (a < 0 || a >= ADET)
		return 0.0;
	return detay::Degerler()[a].load(std::memory_order_relaxed);
}

inline int AlInt(Anahtar a)
{
	return static_cast<int>(std::lround(Al(a)));
}

// Myko: rogue ates / zehir oklari (Fire Arrow 505, Poison Arrow 510, Fire Shot 530, Poison Shot 535,
// Explosive Shot 545, Viper 550). Doner: 0 = degil, 1..3 = kademe (OK_ELEMENT_BONUS_n); element 1 = ates, 4 = zehir.
inline int OkElementKademe(int magicid, int* element = nullptr)
{
	const int sinif = (magicid / 1000) % 100;
	if (magicid < 100000 || magicid >= 300000 || (sinif != 2 && sinif != 7 && sinif != 8))
		return 0;
	int kademe = 0, el = 0;
	switch (magicid % 1000)
	{
		case 505: kademe = 1; el = 1; break;
		case 510: kademe = 1; el = 4; break;
		case 530: kademe = 2; el = 1; break;
		case 535: kademe = 2; el = 4; break;
		case 545: kademe = 3; el = 1; break;
		case 550: kademe = 3; el = 4; break;
		default: return 0;
	}
	if (element != nullptr)
		*element = el;
	return kademe;
}

// Myko: ates / zehir oku sureli hasar suresi (sn). Eski varsayilan 4 -> 5 sn (kullanici istegi 06.12). 0 = kapali.
inline int OkDotSure()
{
	int s = AlInt(OK_ELEMENT_SURE);
	if (s == 4)
		s = 5;
	return s <= 0 ? 0 : (s > 30 ? 30 : s);
}

// Myko: skilin kendi sureli hasari yoksa saniyelik taban hasar = ilk vurusun %10'u
inline int OkDotTaban(int ilkHasar)
{
	return ilkHasar > 0 ? (ilkHasar + 9) / 10 : 0;
}

// silahin ates / zehir hasarina gore saniyelik ek hasar (her 10 element hasari icin OK_ELEMENT_BONUS_n)
inline int OkElementBonus(int kademe, int elementHasari)
{
	if (kademe < 1 || kademe > 3 || elementHasari <= 0)
		return 0;
	const Anahtar a = kademe == 1 ? OK_ELEMENT_BONUS_1 : kademe == 2 ? OK_ELEMENT_BONUS_2 : OK_ELEMENT_BONUS_3;
	return std::min(30000, (elementHasari / 10) * AlInt(a));
}

// yuzde -> carpan (100 -> 1.0)
inline double Carpan(Anahtar a)
{
	return Al(a) / 100.0;
}

inline bool Acik(Anahtar a)
{
	return Al(a) >= 0.5;
}

// Isabet tablosu sonucu: 1 buyuk basari, 2 basari, 3 normal, 4 iska
inline int Isabet(float rate, int random)
{
	return IsabetSonucu(rate, random, [](Anahtar a) { return Al(a); });
}

// Hasari (int) carpan + en az / en cok sinirlariyla duzeltir. damage <= 0 ise dokunmaz (iska / iyilesme).
inline int Uygula(int damage, double carpan, Anahtar enAz, Anahtar enCok)
{
	if (damage <= 0)
		return damage;

	double d = damage * carpan;
	int sonuc = static_cast<int>(d + 0.5);
	const int mn = AlInt(enAz), mx = AlInt(enCok);
	if (mn > 0 && sonuc < mn)
		sonuc = mn;
	if (mx > 0 && sonuc > mx)
		sonuc = mx;
	return std::clamp(sonuc, 0, 30000);
}

// Veritabanindan okur. ilk = true: tabloyu olusturur, eksik satirlari ekler, aciklamalari gunceller.
// Donus: istemciye giden degerlerden biri degisti mi.
inline bool Yukle(bool ilk, const char* kaynak)
{
	bool istemciDegisti = false;
	try
	{
		auto conn = db::ConnectionManager::CreatePoolConnection(modelUtil::DbType::GAME, 10);
		if (conn == nullptr)
			return false;

		if (ilk)
		{
			conn->CreateStatement(R"SQL(
IF OBJECT_ID('dbo.MYKO_DENGE', 'U') IS NULL
CREATE TABLE dbo.MYKO_DENGE (
	strAnahtar varchar(50) NOT NULL PRIMARY KEY,
	fDeger float NOT NULL,
	fVarsayilan float NOT NULL,
	fEnAz float NOT NULL,
	fEnCok float NOT NULL,
	nSira int NOT NULL,
	bIstemci tinyint NOT NULL,
	strKategori varchar(60) NOT NULL,
	strAd varchar(120) NOT NULL,
	strAciklama varchar(600) NOT NULL
);
)SQL")
				.execute();

			for (int i = 0; i < ADET; i++)
			{
				const Tanim& t = TanimAl(i);
				nanodbc::statement st = conn->CreateStatement(R"SQL(
IF EXISTS (SELECT 1 FROM dbo.MYKO_DENGE WHERE strAnahtar = ?)
	UPDATE dbo.MYKO_DENGE SET fVarsayilan = ?, fEnAz = ?, fEnCok = ?, nSira = ?, bIstemci = ?,
		strKategori = ?, strAd = ?, strAciklama = ? WHERE strAnahtar = ?
ELSE
	INSERT INTO dbo.MYKO_DENGE (strAnahtar, fDeger, fVarsayilan, fEnAz, fEnCok, nSira, bIstemci, strKategori, strAd, strAciklama)
	VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
)SQL");
				const std::string anahtar  = t.Anahtar;
				const std::string kategori = t.Kategori;
				const std::string ad       = t.Ad;
				const std::string aciklama = t.Aciklama;
				const double vars = t.Varsayilan, enaz = t.EnAz, encok = t.EnCok;
				const int sira = i, istemci = t.Istemci ? 1 : 0;
				short p        = 0;
				st.bind(p++, anahtar.c_str());
				st.bind(p++, &vars);
				st.bind(p++, &enaz);
				st.bind(p++, &encok);
				st.bind(p++, &sira);
				st.bind(p++, &istemci);
				st.bind(p++, kategori.c_str());
				st.bind(p++, ad.c_str());
				st.bind(p++, aciklama.c_str());
				st.bind(p++, anahtar.c_str());
				st.bind(p++, anahtar.c_str());
				st.bind(p++, &vars);
				st.bind(p++, &vars);
				st.bind(p++, &enaz);
				st.bind(p++, &encok);
				st.bind(p++, &sira);
				st.bind(p++, &istemci);
				st.bind(p++, kategori.c_str());
				st.bind(p++, ad.c_str());
				st.bind(p++, aciklama.c_str());
				st.execute();
			}
		}

		std::unordered_map<std::string, int> index;
		index.reserve(ADET);
		for (int i = 0; i < ADET; i++)
			index.emplace(TanimAl(i).Anahtar, i);

		int okunan       = 0;
		nanodbc::result r = conn->CreateStatement("SELECT strAnahtar, fDeger FROM dbo.MYKO_DENGE").execute();
		while (r.next())
		{
			std::string anahtar = r.get<std::string>(0, std::string());
			while (!anahtar.empty() && anahtar.back() == ' ')
				anahtar.pop_back();

			auto it = index.find(anahtar);
			if (it == index.end())
				continue;

			const Tanim& t = TanimAl(it->second);
			double v       = r.get<double>(1, t.Varsayilan);
			if (!std::isfinite(v))
				v = t.Varsayilan;
			v = std::clamp(v, t.EnAz, t.EnCok);

			auto& hucre  = detay::Degerler()[it->second];
			double eski  = hucre.exchange(v, std::memory_order_relaxed);
			if (t.Istemci && eski != v)
				istemciDegisti = true;
			okunan++;
		}

		if (ilk)
			spdlog::info("MykoDenge ({}): {} denge ayari yuklendi (MYKO_DENGE)", kaynak, okunan);
	}
	catch (const nanodbc::database_error& err)
	{
		db::utils::LogDatabaseError(err, "MykoDenge::Yukle");
	}
	catch (const std::exception& ex)
	{
		spdlog::error("MykoDenge::Yukle ({}): {}", kaynak, ex.what());
	}

	return istemciDegisti;
}

} // namespace MykoDenge

#endif // SERVER_SHAREDSERVER_MYKODENGE_H
