#pragma once
// myko: "Seeking Party" level araliklari (level 1..70). Sunucu parti / parti ilan kontrolu ve istemcideki
// "Seeking Party : Level a ~ b" yazisi ayni tabloyu kullanir. 70 ustu 70 gibi.

namespace MykoParti
{
// Seeking Party penceresi (co_PartyBoard_us.uif): sayfa basina 22 satir, 3 sutun (text_00..text_65).
inline constexpr int BBS_SATIR = 22;
// Liste turu: PERS = partisi olmayan, parti arayan oyuncular; LEADER = uye arayan parti liderleri.
inline constexpr unsigned char BBS_PERS   = 0;
inline constexpr unsigned char BBS_LEADER = 1;

inline constexpr unsigned char ALT[70] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 16, 17, 18, 18, 19, 20, 20, 21, 22, 22, 23, 24, 24, 25, 26, 26, 27, 28, 28, 29, 30, 30, 31, 32, 32, 33, 34, 34, 35, 36, 36, 37, 38, 38, 39, 40, 40, 41, 42, 42, 43, 44, 44, 45, 46, 46 };
inline constexpr unsigned char UST[70] = { 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 27, 28, 30, 31, 33, 34, 36, 37, 39, 40, 42, 43, 45, 46, 48, 49, 51, 52, 54, 55, 57, 58, 60, 61, 63, 64, 66, 67, 69, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70, 70 };

inline int Idx(int iLevel)
{
	return iLevel < 1 ? 0 : (iLevel > 70 ? 69 : iLevel - 1);
}

inline int Min(int iLevel)
{
	return ALT[Idx(iLevel)];
}

inline int Max(int iLevel)
{
	return iLevel > 70 ? iLevel : UST[Idx(iLevel)];
}

// iLevel seviyesindeki oyuncunun partisine iDiger seviyesindeki oyuncu girebilir mi
inline bool Uygun(int iLevel, int iDiger)
{
	return iDiger >= Min(iLevel) && iDiger <= Max(iLevel);
}
} // namespace MykoParti
