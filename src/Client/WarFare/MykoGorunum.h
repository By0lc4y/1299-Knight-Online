// MykoGorunum.h: bir esyanin (varsayilan: Hell Breaker) envanter simgesi ve eldeki silah modeli
// baska bir esyanin (varsayilan: Iron Impact) gorunumuyle degistirilir. Ozellikler (TBL degerleri,
// isim, hasar ...) hic degismez; sadece resim/model dosya numarasi degisir.
// Eski esyanin parlamasi (unique ates/buz/yildirim/zehir FX'i) yeni modelde kalir, buyutulur ve
// yeni modelin boyuna oturtulur (bkz. CPlayerBase::PlugSet, CN3CPlug::MykoFXAyarla).
//
// Ayar (istege bagli, Option.ini):
//   [MYKO_GORUNUM]
//   Kaynak=Hell Breaker      ; gorunumu degisecek esyanin adi
//   Hedef=Iron Impact        ; gorunumu alinacak esyanin adi
//   ParlamaYuzde=135         ; parlama buyutme (100 = ayni boy)
//   ParlamaYogunluk=60       ; parlama parlakligi/yogunlugu % (100 = orijinal, dusuk = seyrek, silah gorunur)
//   ParlamaPatlama=0         ; 1 = parlamadaki patlayan sari efektler de cizilsin (varsayilan kapali)
//   ParlamaSari=35           ; sari tonun ne kadari kalsin % (dusuk = daha kirmizi, 100 = orijinal renk)
#pragma once

#include <cstdint>
#include <string>

struct __TABLE_ITEM_BASIC;
struct __TABLE_ITEM_EXT;

namespace MykoGorunum
{
// Esya Kaynak ise model/simge numaralarini Hedef'inkilerle degistirir ve true doner.
bool Uygula(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt, int& iIDResrc, int& iIDIcon);

// Esya Kaynak mi (gorunumu degisen esya)?
bool DegisenEsya(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt);

// Kaynak esyanin kendi (orijinal) silah modeli dosyasi; parlama mesh'i buradan alinir.
std::string OrijinalPlugDosyasi(const __TABLE_ITEM_BASIC* pItem, const __TABLE_ITEM_EXT* pItemExt);

// Parlama buyutme carpani (1.0 = ayni boy).
float ParlamaOlcek();

// Parlama dokusunun carpilacagi renk (ARGB). Hepsi 100 ise 0 doner (degistirme).
uint32_t ParlamaRenk();

// Parlamadaki patlayan efektler (tail) cizilsin mi?
bool ParlamaPatlama();
} // namespace MykoGorunum
