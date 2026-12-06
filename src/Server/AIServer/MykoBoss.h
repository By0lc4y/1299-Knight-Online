#pragma once

// Myko: El Morad (2) ve Luferson (1) bosslari (Attila, Hyde, Antares). DB'de her biri 5 ayri satir (5 boss ayni anda)
// olarak duruyordu. Artik her bolgede tek boss var; her dogusunda asagidaki noktalardan birini rastgele secer.
// Ilk satir (TrapNumber 1) yuklenir, digerleri atlanir.

#include <shared-server/utilities.h>

namespace MykoBoss
{
struct Nokta
{
	int x, z;
};

struct Boss
{
	int zone;
	int sid1, sid2;
	Nokta noktalar[5];
};

inline constexpr Boss BOSSLAR[] = {
	// Attila
	{ 2, 1400, 1450, { { 349, 727 }, { 1708, 689 }, { 1305, 922 }, { 898, 1587 }, { 663, 692 } } },
	{ 1, 1400, 1450, { { 900, 497 }, { 1018, 1413 }, { 1491, 866 }, { 1614, 1144 }, { 1243, 1462 } } },
	// Hyde
	{ 2, 1005, 1055, { { 1162, 276 }, { 1298, 731 }, { 1795, 1660 }, { 1340, 1767 }, { 839, 931 } } },
	{ 1, 1005, 1055, { { 1002, 1355 }, { 910, 1134 }, { 626, 331 }, { 1197, 583 }, { 1782, 1394 } } },
	// Antares
	{ 2, 906, 956, { { 1155, 684 }, { 969, 1050 }, { 516, 1291 }, { 481, 310 }, { 1100, 1601 } } },
	{ 1, 906, 956, { { 724, 1545 }, { 653, 1192 }, { 259, 1388 }, { 840, 1873 }, { 1541, 1741 } } },
};

inline const Boss* Bul(int zone, int sid)
{
	for (const Boss& b : BOSSLAR)
	{
		if (b.zone == zone && (b.sid1 == sid || b.sid2 == sid))
			return &b;
	}
	return nullptr;
}

inline Nokta RastgeleNokta(const Boss& b)
{
	return b.noktalar[myrand(0, 4)];
}
} // namespace MykoBoss
