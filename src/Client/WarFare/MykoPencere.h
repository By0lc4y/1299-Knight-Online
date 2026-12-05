// MykoPencere.h: sunucunun tarif ettigi pencere (Kral, esya kiralama, Delos kale kusatmasi,
// klan pelerini + ittifak, donusum) ve bunlarin oyundaki gorunumleri.
//
// 1299 istemcisinin veri dosyalarinda bu sistemlerin penceresi yoktur. Pencere kodla cizilir
// (oyunun kendi esya ikonlari + yazi tipi), icerigini sunucu gonderir. Paket bicimi:
// src/Server/Ebenezer/MykoSistem.cpp basinda.
//
//   Pencere : sohbete +kral / +kira / +kale / +klan / +donusum yazinca acilir. Esc ya da X kapatir.
//   Bilgi   : ekranin ustunde kalan yazi (kale kusatmasi sayaci).
//   Unvan   : nickin ustunde [Karus Krali] / [Delos Lordu].
//   Pelerin : klanin sectigi pelerin karakterin sirtinda kodla cizilir (12 desen, veri dosyasi gerekmez).
//   Donusum : oyuncu, NPC tablosundaki bir yaratigin modeliyle cizilir (CPlayerBase::MykoDonusumAyarla).

#pragma once

#include <N3Base/My_3DStruct.h>

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

class CDFont;
class CN3Texture;
class Packet;

class CMykoPencere
{
public:
	CMykoPencere();
	~CMykoPencere();

	void Release();

	bool Acik() const
	{
		return m_bAcik;
	}

	bool YaziGirisiAcik() const
	{
		return m_bAcik && m_iGiris != 0;
	}

	void Kapat();

	/// WIZ_MYKO_PENCERE
	void MsgRecv(Packet& pkt);

	/// UI'dan once: pencere aciksa uzerindeki tiklari yutar. Silinmesi gereken fare bayraklarini doner.
	uint32_t FareYakala(uint32_t dwMouseFlags, const POINT& ptCur);

	/// Pencere aciksa klavye (yazi kutusu, Enter, Esc). true -> oyun bu karede klavyeyi islemesin.
	bool KlavyeIsle();

	/// Her kare: bekleyen donusumleri uygular.
	void Tick();

	void Render(const POINT& ptCur);
	void RenderBilgi();

private:
	struct __Satir
	{
		uint32_t dwId   = 0;
		uint32_t dwEsya = 0;
		std::string szYazi;
		D3DCOLOR crRenk = 0xffe8e0d0;
		std::string szIkon; // esya ikonu (varsa)
		std::string szAd;   // esya adi (varsa)
	};

	struct __Dugme
	{
		uint32_t dwId = 0;
		std::string szEtiket;
		RECT rc {};
	};

	void Yerlesim();
	void TikGonder(uint32_t dwId);
	void YaziKlavye();

	CDFont* Yazi(int iSize, const std::string& szText);
	SIZE YaziBoyu(int iSize, const std::string& szText);
	void YaziCiz(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bOrta = false);
	CN3Texture* Ikon(const std::string& szFN);
	std::vector<std::string> Sar(int iSize, const std::string& szText, int iGenislik);

	bool m_bAcik      = false;
	uint16_t m_wNo    = 0;
	std::string m_szBaslik;
	std::string m_szMetin;
	std::vector<std::string> m_Satirlar; // sarilmis metin
	std::vector<__Satir> m_Liste;
	std::vector<__Dugme> m_Dugmeler;
	int m_iGiris      = 0; // 0 yok, 1 sayi, 2 yazi
	std::string m_szIpucu;
	std::string m_szGirdi;
	int m_iKaydir     = 0; // listenin ilk gorunen satiri

	RECT m_rcPanel {};
	RECT m_rcKapat {};
	RECT m_rcListe {};
	RECT m_rcYukari {};
	RECT m_rcAsagi {};
	RECT m_rcGiris {};
	int m_iMetinY     = 0;
	int m_iGorunen    = 0; // listede ayni anda gorunen satir

	std::string m_szBilgi;
	D3DCOLOR m_crBilgi = 0xffd0a0ff;

	std::map<int, std::pair<std::pair<int, int>, float>> m_BekleyenDonusum; // oyuncu -> ((resim, boy), zaman)

	std::map<std::pair<int, std::string>, CDFont*> m_Yazilar;
	std::map<int, CDFont*> m_Olcu;
	std::map<std::string, CN3Texture*> m_Ikonlar;
};

// ---- disaridan kullanilanlar (MykoPencere.cpp) ----

/// Klanin pelerin deseni (1..12), yoksa 0.
int MykoPelerinNo(int iKnightsID);

/// Pelerin desen dokusu (ilk istekte kodla uretilir).
LPDIRECT3DTEXTURE9 MykoPelerinDoku(int iNo);

class CN3CPlugBase;
/// Oyuncunun kendi client verisindeki pelerin modeli (Item\cloak*.n3cplug + Item\cloak*.dxt desen).
/// Dosyalar yoksa nullptr (o zaman kodla cizilen pelerin kullanilir).
CN3CPlugBase* MykoPelerinModeli(int iNo);

/// Pelerin modelini cizer; klanin simgesi varsa desenin ustune basilmis dokuyla.
void MykoPelerinPlugCiz(CN3CPlugBase* pPlug, int iKlan, int iNo, const __Matrix44& mtxParent, const __Matrix44& mtxJoint);

/// Klan simgesi basilmis pelerin dokusu (simge yoksa nullptr). Yer: Option.ini [MYKO_PELERIN] SimgeX/SimgeY/SimgeBoy (%).
class CN3Texture;
CN3Texture* MykoSimgeliDoku(int iKlan, int iNo, LPDIRECT3DTEXTURE9 pKaynak);

/// Sunucudan gelen klan simgesi (32x32 ARGB1555, bos = kaldirildi)
void MykoSimgeAyarla(int iKlan, const std::vector<uint16_t>& v);

/// Oyun klasorundeki simge.bmp'yi okuyup sunucuya yollar (Klan simgesi > Yukle)
void MykoSimgeYolla();
void MykoSimgeDokulariniSil();

/// Nickin ustune unvan yazar ([Karus Krali] ...). (fX, fY) nickin ortasi / ust kenari. Kullanilan yukseklik.
int MykoUnvanCiz(const std::string& szID, float fX, float fY);
