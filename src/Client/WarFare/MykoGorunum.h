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
#pragma once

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
} // namespace MykoGorunum
