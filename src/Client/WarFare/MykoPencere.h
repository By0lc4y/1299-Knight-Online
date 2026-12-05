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
#include <N3Base/N3UIBase.h>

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

	// orijinal arayuz dosyalariyla acilan pencereler (Sarvice): pelerin magazasi, simge kaydi, simge onizleme
	class CUIMykoPelerinDukkan* m_pUIPelerin = nullptr;
	class CUIMykoSimge* m_pUISimge           = nullptr;

	std::map<std::pair<int, std::string>, CDFont*> m_Yazilar;
	std::map<int, CDFont*> m_Olcu;
	std::map<std::string, CN3Texture*> m_Ikonlar;
};

// ---- disaridan kullanilanlar (MykoPencere.cpp) ----

/// Klanin pelerin kodu (desen * 100 + renk, 999 baslangic), yoksa 0.
int MykoPelerinNo(int iKnightsID);


class CN3Chr;
/// Orijinal pelerin (Item\\cloak_<irk>.n3cplug + cloak_c / cloak_M dokulari), klan simgesiyle.
/// iKod: desen * 100 + renk, 999 = baslangic pelerini. Dosya yoksa cizilmez (sohbette uyari).
/// fZaman: saniye, fHiz: 0 durma .. 1 kosu, fDonus: donus hizi (rad/sn) -> kumas dalgalanmasi
void MykoPelerinCiz(int iIrk, int iKlan, int iKod, CN3Chr& chr, float fZaman, float fHiz, float fDonus);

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


// ---- orijinal 1299 arayuz dosyalari (UI_us) ile Sarvice [Cape Merchant] pencereleri ----
class CN3UIImage;
class CN3UIString;
class CN3UIButton;

/// Sarvice > Cape: UI_us\\co_KnightsMantleShop_us.uif. Solda 3D karakter (alttaki ok dugmeleriyle doner), sagda
/// 4 desen, altta 6 renk; sag alt kutuda kosullar. Buy / Cancel / Ticket Exchange (pelerin anahtari).
class CUIMykoPelerinDukkan : public CN3UIBase
{
public:
	bool Yukle();
	void Ac(Packet& pkt);
	bool ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg) override;
	void Tick() override;
	void Render() override;

private:
	struct __Renk
	{
		int iRenk = 0;
		std::string szAd;
		uint32_t dwDuz = 0, dwDesenli = 0;
	};

	void Guncelle();
	int SeciliKod() const;
	uint32_t Fiyat(int iKod) const;

	bool m_bYuklendi = false;
	CN3UIImage* m_pImgRenk[6] {};
	CN3UIImage* m_pImgZemin[4] {};
	CN3UIImage* m_pImgDesen[4] {};
	CN3UIBase* m_pAlanRenk[6] {};
	CN3UIBase* m_pAlanDesen[4] {};
	CN3UIBase* m_pAlanKarakter = nullptr;
	CN3UIString* m_pTxtPara    = nullptr;
	CN3UIString* m_pTxtEsya    = nullptr;
	CN3UIString* m_pTxtGrade   = nullptr;
	CN3UIString* m_pTxtRenkSayfa  = nullptr;
	CN3UIString* m_pTxtDesenSayfa = nullptr;
	CN3UIBase* m_pBtnAl     = nullptr;
	CN3UIBase* m_pBtnIptal  = nullptr;
	CN3UIBase* m_pBtnBilet  = nullptr;
	CN3UIBase* m_pBtnSol    = nullptr;
	CN3UIBase* m_pBtnSag    = nullptr;
	CN3UIBase* m_pBtnRenkGeri = nullptr, *m_pBtnRenkIleri = nullptr;
	CN3UIBase* m_pBtnDesenGeri = nullptr, *m_pBtnDesenIleri = nullptr;

	std::vector<__Renk> m_Renkler;
	int m_iDesenSayisi  = 5;
	int m_iGrade        = 5, m_iGerekenGrade = 3;
	bool m_bLider       = false, m_bAnahtar = false;
	int m_iMevcut       = 0;
	uint32_t m_dwAnahtarFiyat = 0, m_dwAnahtarEsya = 0;
	int m_iRenkSayfa    = 0, m_iDesenSayfa = 0;
	int m_iSecRenk      = 0; // m_Renkler sirasi
	int m_iSecDesen     = 0; // 0 desensiz, 1..5
	float m_fAci        = 198.0f; // sirt bize donuk baslar
};

/// Sarvice > Register Knights Symbol: UI_us\\co_knights_crest_us.uif (Preview / Later) ve
/// co_knights_crest_chr_us.uif (karakter pelerin + simge onizleme, Apply / Cancel). Dosya: Symbol\\Symbol.bmp
class CUIMykoSimge : public CN3UIBase
{
public:
	~CUIMykoSimge() override;
	bool Yukle();
	void Ac(Packet& pkt);
	bool ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg) override;
	void Tick() override;
	void Render() override;
	void Kapat();
	void ChrCiz(); // onizleme penceresinin karakteri (pelerin + simge)

private:
	bool DosyaOku(bool bMesaj);

	bool m_bYuklendi            = false;
	CN3UIBase* m_pChr           = nullptr; // co_knights_crest_chr (ayri pencere)
	CN3UIBase* m_pAlanSimge     = nullptr;
	CN3UIBase* m_pChrAlanSimge  = nullptr;
	CN3UIBase* m_pChrAlan       = nullptr;
	CN3UIBase* m_pBtnOnizle     = nullptr, *m_pBtnSonra = nullptr;
	CN3UIBase* m_pChrBtnUygula  = nullptr, *m_pChrBtnIptal = nullptr;
	bool m_bDosya               = false;
	std::vector<uint16_t> m_Simge;
	float m_fAci                = 198.0f;
};
