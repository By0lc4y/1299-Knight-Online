// MykoPazar.h: oyuncu pazari (merchant / tezgah) penceresi ve tezgah gorunumu.
//
// 1299 istemcisinin veri dosyalarinda tezgah penceresi (UI) ve tezgah modeli yoktur. Bu pencere
// drop paneli gibi kodla cizilir (oyunun kendi esya ikonlari + yazi tipi). Tezgah olarak oyunun
// kendi esya kutusu modeli (Misc\itembox.n3shape) saticinin onune konur, kafasinin ustunde
// "Pazar" yazisi ve ilk 4 esyanin ikonu gorunur.
//
// Kullanim
//   Satici : komut listesi > Trade > Merchant -> pencere acilir. Asagidaki cantadan
//            esyayi ustteki 12 kareden birine surukle. Sayili esyada once adet, sonra BIRIM fiyat
//            sorulur. "Pazari Ac" -> karakter oturur, tezgah kurulur.
//            Hareket tusu, bos yere sol tik, skill -> "Pazar kapansin mi?" sorusu.
//   Alici  : tezgahi kurmus oyuncuya sag tik -> pencere acilir. Ustteki esyayi asagiya (cantana)
//            surukle (ya da cift tikla). Sayili esyada adet sorulur, sonra toplam fiyat onayi.
//            Bos bir yere tiklamak ya da hareket tusu pencereyi kapatir.
//
// Paketler: sunucu tarafi src/Server/Ebenezer/MykoPazar.cpp basinda yazili.

#pragma once

#include <N3Base/My_3DStruct.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

class CDFont;
class CN3Texture;
class Packet;
struct __IconItemSkill;
struct __TABLE_ITEM_BASIC;
struct __TABLE_ITEM_EXT;

class CMykoPazar
{
public:
	static constexpr int KARE = 12;

	CMykoPazar();
	~CMykoPazar();

	void Release();

	// --- durum ---
	bool YaziGirisiAcik() const { return m_eGiris != GIRIS_YOK || m_bIlanOdak; } // adet / fiyat / ilan yaziliyor
	bool PanelAcik() const
	{
		return m_eMod == MOD_KURULUM || m_eMod == MOD_BAKIS;
	}

	bool Satiyor() const
	{
		return m_bSatiyor;
	}

	bool KurulumAcik() const
	{
		return m_eMod == MOD_KURULUM;
	}

	/// Satici: kurulum penceresini acar (pazar zaten aciksa kapatma sorusu sorar).
	void KurulumAc();

	/// Alici: tezgaha sag tiklandi -> sunucudan liste istenir.
	void BakisIste(int iSaticiId);

	/// Pencereyi kapatir (acik pazar kapanmaz).
	void PanelKapat();

	/// Satici: "pazar kapansin mi?" sorusunu gosterir (soru zaten aciksa bir sey yapmaz).
	void KapatmaSor();

	/// Soru kutusunda "Evet": sunucuya kapatma istegi.
	void KapatmaOnaylandi();

	/// Soru kutusunda "Hayir": karakter tezgahin basinda kalir.
	void KapatmaReddedildi();

	/// Sag tiklanan oyuncunun acik pazari var mi?
	bool TezgahVar(int iID) const
	{
		return m_Tezgahlar.find(iID) != m_Tezgahlar.end();
	}

	/// Disaridan (parti X dugmesi) ayni gorunumde kucuk dugme.
	void DisDugme(const RECT& rc, const std::string& szText, bool bUzerinde);

	// --- giris ---
	/// UI'dan once: pencere aciksa uzerindeki tiklari yutar. Silinmesi gereken fare bayraklarini doner.
	uint32_t FareYakala(uint32_t dwMouseFlags, const POINT& ptCur);

	/// Pencere aciksa klavyeyi isler (rakam, Enter, Esc, Backspace). true -> oyun klavyeyi islemesin.
	bool KlavyeIsle();

	// --- cizim ---
	void Render(const POINT& ptCur);
	/// Tezgahlarin kafa ustu yazisi + ikonlari (dunya cizildikten sonra, UI'dan once).
	void RenderTezgahYazilari();
	/// Kafa ustu vitrindeki esyanin uzerine gelince oyunun esya bilgi penceresi (UI'dan sonra).
	void RenderVitrinIpucu(const POINT& ptCur);
	/// Tezgah modelinin konacagi yerler (PlayerOtherMgr cizer).
	void TezgahKonumlari(std::vector<std::pair<__Vector3, float>>& v) const;

	// --- ag ---
	void MsgRecv(Packet& pkt);      // WIZ_MERCHANT
	void MsgRecvInOut(Packet& pkt); // WIZ_MERCHANT_INOUT

private:
	enum e_Mod
	{
		MOD_YOK = 0,
		MOD_KURULUM,
		MOD_BAKIS
	};

	enum e_Giris
	{
		GIRIS_YOK = 0,
		GIRIS_ADET,  // kurulum: kac adet / alis: kac adet
		GIRIS_FIYAT, // kurulum: birim fiyat
		GIRIS_ONAY   // alis: toplam fiyat onayi
	};

	struct __Kare
	{
		int iItemID      = 0; // 0 = bos
		int iCount       = 0;
		int iDurability  = 0;
		uint32_t dwPrice = 0; // birim fiyat
		int iInvPos      = -1; // kurulum: cantadaki yeri
		std::string szIconFN;
		std::string szName;
		bool bSayili = false;
	};

	struct __Tezgah
	{
		std::array<int, 4> Esyalar {};
		std::array<uint32_t, 4> Fiyatlar {};

		// Tezgah kuruldugu andaki yerinde sabit kalir; karakter donse de tezgah donmez.
		mutable bool bKonum = false;
		mutable __Vector3 vKonum {};
		mutable float fYaw = 0.0f;
	};

	void Yerlesim();
	bool ResimliYerlesim(); // Misc\\myko_pazar_pencere.png varsa pencere o resme gore yerlesir
	uint32_t VitrinYakala(uint32_t dwMouseFlags, const POINT& ptCur);
	void EsyaIpucu(int iItemID, int iCount, int iDurability, const POINT& pt, uint32_t dwFiyat = 0);
	void FiyatKutusuCiz();
	void GirisYerlesim(int cx, int cy);
	int KareBul(const POINT& pt) const;  // ust 12 kare
	int CantaBul(const POINT& pt) const; // alt 28 kare
	const __IconItemSkill* CantaEsya(int i) const;
	bool CantaKullanimda(int iInvPos) const;

	void SurukBirak(const POINT& pt);
	void GirisBasla(e_Giris eGiris, int iVarsayilan, int iEnCok);
	void GirisTamam();
	void GirisIptal();

	void PazariAcGonder();
	void SatinAlGonder();

	static bool EsyaBilgi(int iItemID, std::string& szIconFN, std::string& szName, bool& bSayili);

	CDFont* Yazi(int iSize, const std::string& szText);
	void YaziCiz(int iSize, const std::string& szText, int x, int y, D3DCOLOR color, bool bOrta = false);
	SIZE YaziBoyu(int iSize, const std::string& szText);
	CN3Texture* Ikon(const std::string& szFN);
	void IkonCiz(const RECT& rc, const std::string& szIconFN, int iCount, bool bSoluk, bool bDoldur = false);
	void DugmeCiz(const RECT& rc, const std::string& szText, bool bUzerinde, bool bAktif = true);

	e_Mod m_eMod;
	bool m_bSatiyor;
	bool m_bSoruAcik;
	std::array<__Kare, KARE> m_Kareler;

	// alis
	int m_iSaticiId;
	std::string m_szSaticiAd;

	// surukle
	int m_iSurukKare;  // ustten (alis) suruklenen kare
	int m_iSurukCanta; // alttan (kurulum) suruklenen canta yeri

	// sayi girisi
	e_Giris m_eGiris;
	std::string m_szGiris;
	int m_iGirisEnCok;
	int m_iHedefKare;  // kurulum: birakilan kare / alis: alinacak kare
	int m_iHedefCanta; // kurulum: canta yeri
	int m_iGirisAdet;  // ilk adimda girilen adet

	// yerlesim
	RECT m_rcPanel;
	RECT m_rcKareler[KARE];
	RECT m_rcCanta[28];
	RECT m_rcTamam;
	RECT m_rcIptal;
	RECT m_rcGiris;
	RECT m_rcGirisTamam;
	RECT m_rcGirisIptal;
	RECT m_rcKapat {};
	RECT m_rcAlt {};         // resimli pencere: alttaki bilgi paneli
	bool m_bResim = false;   // pencere resmi yuklu
	bool m_bIpucuBuKare = false; // bu karede esya ipucu gosterdik
	bool m_bIpucuBizde  = false; // onceki karede gosterdik
	uint32_t m_dwIpucuFiyat = 0; // pazar esyasi ipucunun altindaki "coins" kutusu (0 = yok)
	bool m_bGirisResmi = false;  // fiyat giris kutusu resmi yuklu
	std::string m_szIlan;        // Myko: pazar ilani (kurulum penceresinin alt paneli)
	bool m_bIlanOdak = false;    // ilan kutusuna yaziliyor
	RECT m_rcIlan {};
	bool IlanKlavye();

	struct __VitrinAlan
	{
		RECT rc;
		int iItemID;
		int iSatici;
		uint32_t dwFiyat;
	};
	std::vector<__VitrinAlan> m_VitrinAlanlari; // son karede cizilen kafa ustu vitrin kareleri

	std::map<int, __Tezgah> m_Tezgahlar; // oyuncu id -> vitrin

	std::map<std::pair<int, std::string>, CDFont*> m_Yazilar;
	std::map<std::string, CN3Texture*> m_Ikonlar;
};
