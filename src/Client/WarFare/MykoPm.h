// MykoPm.h: klasik 1299 ozel mesaj (PM) pencereleri.
//
// Her konusma icin orijinal arayuz dosyalari kullanilir:
//   UI_us\co_whisper_open_us.uif  (acik pencere: baslikta nick, kucult / kapat, mesajlar, kaydirma, yazma satiri)
//   UI_us\co_whisper_close_us.uif (kucuk nick cubugu: yeni mesajda mavi yanip soner, acilinca soluk kalir)
// Kucuk cubuklar sohbet penceresinin ustune, yeni gelen en uste gelecek sekilde dizilir.

#ifndef MYKO_PM_H
#define MYKO_PM_H

#pragma once

#include <N3Base/N3UIBase.h>

#include <cstdint>
#include <deque>
#include <string>
#include <utility>
#include <vector>

class CMykoPm;
class CN3UIString;
class CN3UIEdit;
class CN3UIScrollBar;

class CUIMykoPmAcik : public CN3UIBase
{
public:
	bool Yukle(const std::string& szDosya);
	void SatirlariGoster(const std::deque<std::pair<std::string, D3DCOLOR>>& Satirlar, bool bEnAlta);
	void BaslikYaz(const std::string& szNick);
	void YaziyaOdaklan();
	bool YaziOdakta() const;
	bool ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg) override;
	uint32_t MouseProc(uint32_t dwFlags, const POINT& ptCur, const POINT& ptOld) override;
	void Tick() override;

	CMykoPm* m_pYonetici = nullptr;
	std::string m_szNick;
	bool m_bTasindi      = false; // oyuncu mouse ile yerini degistirdi
	CN3UIBase* m_pBtnBaslik = nullptr; // btn_bar (baslik cubugu)

	CN3UIString* m_pTxtNick   = nullptr;
	CN3UIString* m_pTxtYazi   = nullptr; // exit_chat: sadece yazi tipi ve alan icin
	CN3UIEdit* m_pEdit        = nullptr;
	CN3UIScrollBar* m_pScroll = nullptr;
	CN3UIBase* m_pBtnKucult   = nullptr;
	CN3UIBase* m_pBtnKapat    = nullptr;
	CN3UIBase* m_pBtnYaz      = nullptr;

private:
	void SatirlariCiz();

	std::vector<CN3UIString*> m_Satirlar;
	std::vector<std::pair<std::string, D3DCOLOR>> m_Bolunmus; // satir genisligine bolunmus
	RECT m_rcYazi {};
	int m_iUst = 0;
};

class CUIMykoPmKapali : public CN3UIBase
{
public:
	bool Yukle(const std::string& szDosya);
	void BaslikYaz(const std::string& szNick);
	void Yanip(bool bOkunmamis);
	void Renk(D3DCOLOR cr); // kutucugun kendisi (tum resimler)
	void Tick() override;
	bool ReceiveMessage(CN3UIBase* pSender, uint32_t dwMsg) override;

	CMykoPm* m_pYonetici = nullptr;
	std::string m_szNick;

	CN3UIString* m_pTxtNick = nullptr;
	CN3UIBase* m_pBtnAc     = nullptr;
	CN3UIBase* m_pBtnCubuk  = nullptr;

private:
	bool m_bOkunmamis = false;
};

class CMykoPm
{
public:
	~CMykoPm();
	void Release();

	// Sunucuya hedef secimi gidiyor (bPencereAc: basarili olursa pencere acilsin).
	void SecimIstendi(const std::string& szNick, bool bPencereAc);
	// WIZ_CHAT_TARGET cevabi. Bos isim = oyuncu bulunamadi.
	void SecimCevabi(const std::string& szNick);
	// WIZ_CHAT PRIVATE geldi. bBenden: kendi mesajimizin yankisi.
	void MesajGeldi(const std::string& szGonderen, const std::string& szMetin, bool bBenden);

	void PencereAc(const std::string& szNick);
	void Kucult(const std::string& szNick);
	void Kapat(const std::string& szNick);
	void Gonder(const std::string& szNick, const std::string& szMetin);

	bool YaziOdakta() const;
	void YaziOdaginiBirak();
	bool AcikVar() const;
	void Esc();             // acik pencereyi kucult, eski yerine dondur
	void Inbox(bool reply);
	void Block(const std::string& nick, bool blocked);
	bool PrivateDugmesi();  // sohbetteki Private: secili oyuncu varsa PM penceresi (true), yoksa sohbet private moda gecer
	void Duzenle();

private:
	struct __Sohbet
	{
		std::string szNick;
		std::deque<std::pair<std::string, D3DCOLOR>> Satirlar;
		CUIMykoPmAcik* pAcik     = nullptr;
		CUIMykoPmKapali* pKapali = nullptr;
		int unread = 0;
		bool bOkunmamis          = false;
	};

	__Sohbet* Bul(const std::string& szNick);
	__Sohbet* BulYaDaAc(const std::string& szNick);
	bool Hazirla(__Sohbet& s);
	void Sil(__Sohbet* p);

	std::vector<__Sohbet*> m_Sohbetler; // olusma sirasi: ilk = en altta
	std::vector<__Sohbet*> m_Bos;       // kapatilmis, yeniden kullanilacak
	std::deque<std::pair<std::string, bool>> m_Bekleyen; // cevap bekleyen hedef secimleri
	std::vector<std::string> blockedSenders;
	std::string lastSender;
	std::string m_szOnayli;  // sunucuda secili hedef (cevaba gore)
	std::string m_szIstenen; // en son istenen hedef
};

#endif // MYKO_PM_H
