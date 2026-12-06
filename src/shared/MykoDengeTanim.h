#ifndef SHARED_MYKODENGETANIM_H
#define SHARED_MYKODENGETANIM_H

#pragma once

// Myko denge ayarlari: oyunun hasar / isabet / kural / zamanlama sayilarinin TEK listesi.
//
// Bu listedeki her satir veritabaninda MYKO_DENGE tablosunda bir satirdir. Sunucu (Ebenezer ve
// AIServer) acilirken eksik satirlari varsayilan degerle ekler, aciklama / sinirlari gunceller,
// kullanicinin degerine dokunmaz. Denge editoru (tools/KODengeEditor) bu tabloyu okur ve yazar;
// editorde kod bilgisi gerekmez. Sunucu degerleri 10 sn'de bir kendiliginden yeniden okur.
//
// X(ANAHTAR, kategori, ad, aciklama, varsayilan, en_az, en_cok, istemci)
//   istemci = 1 -> deger oyun istemcisine de gider (WIZ_MYKO_SETTINGS type 6)
//
// YENI AYAR EKLERKEN: listenin SONUNA ekleyin (istemci ile sunucu sira numarasini kullanir).
// Varsayilanlar orijinal (OpenKO / 1299) formulun sayilaridir: hepsi varsayilanda oyun eskisi gibidir.

#define MYKO_DENGE_LISTE(X)                                                                                         \
	/* ---------------- 01 Isabet tablosu (herkes icin ortak) ---------------- */                                  \
	X(ISABET_ORAN_CARPAN, "01 Isabet tablosu", "Isabet orani carpani (%)",                                         \
		"Saldiranin isabeti / hedefin kacinmasi orani bununla carpilip asagidaki kademelere bakilir. 100 = normal, " \
		"150 = herkes daha kolay isabet ettirir.",                                                                   \
		100, 10, 1000, 0)                                                                                            \
	X(ISABET_1_ESIK, "01 Isabet tablosu", "Kademe 1 esigi (oran >=)", "Oran en az bu kadarsa kademe 1 kullanilir.",   \
		5.0, 0, 100, 0)                                                                                              \
	X(ISABET_1_BUYUK, "01 Isabet tablosu", "Kademe 1 buyuk basari (%)", "Buyuk basari (kritik) ihtimali.", 35, 0,    \
		100, 0)                                                                                                      \
	X(ISABET_1_BASARI, "01 Isabet tablosu", "Kademe 1 basari (%)", "Basari ihtimali.", 40, 0, 100, 0)               \
	X(ISABET_1_NORMAL, "01 Isabet tablosu", "Kademe 1 normal (%)",                                                   \
		"Normal vurus ihtimali. Uc yuzdenin toplami 100'den az ise kalan ihtimal ISKA olur.", 23, 0, 100, 0)        \
	X(ISABET_2_ESIK, "01 Isabet tablosu", "Kademe 2 esigi (oran >=)", "", 3.0, 0, 100, 0)                             \
	X(ISABET_2_BUYUK, "01 Isabet tablosu", "Kademe 2 buyuk basari (%)", "", 25, 0, 100, 0)                            \
	X(ISABET_2_BASARI, "01 Isabet tablosu", "Kademe 2 basari (%)", "", 35, 0, 100, 0)                                 \
	X(ISABET_2_NORMAL, "01 Isabet tablosu", "Kademe 2 normal (%)", "", 36, 0, 100, 0)                                 \
	X(ISABET_3_ESIK, "01 Isabet tablosu", "Kademe 3 esigi (oran >=)", "", 2.0, 0, 100, 0)                             \
	X(ISABET_3_BUYUK, "01 Isabet tablosu", "Kademe 3 buyuk basari (%)", "", 20, 0, 100, 0)                            \
	X(ISABET_3_BASARI, "01 Isabet tablosu", "Kademe 3 basari (%)", "", 30, 0, 100, 0)                                 \
	X(ISABET_3_NORMAL, "01 Isabet tablosu", "Kademe 3 normal (%)", "", 44, 0, 100, 0)                                 \
	X(ISABET_4_ESIK, "01 Isabet tablosu", "Kademe 4 esigi (oran >=)", "", 1.25, 0, 100, 0)                            \
	X(ISABET_4_BUYUK, "01 Isabet tablosu", "Kademe 4 buyuk basari (%)", "", 15, 0, 100, 0)                            \
	X(ISABET_4_BASARI, "01 Isabet tablosu", "Kademe 4 basari (%)", "", 25, 0, 100, 0)                                 \
	X(ISABET_4_NORMAL, "01 Isabet tablosu", "Kademe 4 normal (%)", "", 52, 0, 100, 0)                                 \
	X(ISABET_5_ESIK, "01 Isabet tablosu", "Kademe 5 esigi (oran >=)", "", 0.8, 0, 100, 0)                             \
	X(ISABET_5_BUYUK, "01 Isabet tablosu", "Kademe 5 buyuk basari (%)", "", 10, 0, 100, 0)                            \
	X(ISABET_5_BASARI, "01 Isabet tablosu", "Kademe 5 basari (%)", "", 20, 0, 100, 0)                                 \
	X(ISABET_5_NORMAL, "01 Isabet tablosu", "Kademe 5 normal (%)", "", 60, 0, 100, 0)                                 \
	X(ISABET_6_ESIK, "01 Isabet tablosu", "Kademe 6 esigi (oran >=)", "", 0.5, 0, 100, 0)                             \
	X(ISABET_6_BUYUK, "01 Isabet tablosu", "Kademe 6 buyuk basari (%)", "", 8, 0, 100, 0)                             \
	X(ISABET_6_BASARI, "01 Isabet tablosu", "Kademe 6 basari (%)", "", 17, 0, 100, 0)                                 \
	X(ISABET_6_NORMAL, "01 Isabet tablosu", "Kademe 6 normal (%)", "", 55, 0, 100, 0)                                 \
	X(ISABET_7_ESIK, "01 Isabet tablosu", "Kademe 7 esigi (oran >=)", "", 0.33, 0, 100, 0)                            \
	X(ISABET_7_BUYUK, "01 Isabet tablosu", "Kademe 7 buyuk basari (%)", "", 6, 0, 100, 0)                             \
	X(ISABET_7_BASARI, "01 Isabet tablosu", "Kademe 7 basari (%)", "", 14, 0, 100, 0)                                 \
	X(ISABET_7_NORMAL, "01 Isabet tablosu", "Kademe 7 normal (%)", "", 50, 0, 100, 0)                                 \
	X(ISABET_8_ESIK, "01 Isabet tablosu", "Kademe 8 esigi (oran >=)", "", 0.2, 0, 100, 0)                             \
	X(ISABET_8_BUYUK, "01 Isabet tablosu", "Kademe 8 buyuk basari (%)", "", 4, 0, 100, 0)                             \
	X(ISABET_8_BASARI, "01 Isabet tablosu", "Kademe 8 basari (%)", "", 11, 0, 100, 0)                                 \
	X(ISABET_8_NORMAL, "01 Isabet tablosu", "Kademe 8 normal (%)", "", 45, 0, 100, 0)                                 \
	X(ISABET_9_BUYUK, "01 Isabet tablosu", "Kademe 9 (en dusuk) buyuk basari (%)",                                   \
		"Oran kademe 8 esiginin de altindaysa bu kademe kullanilir.", 2, 0, 100, 0)                                  \
	X(ISABET_9_BASARI, "01 Isabet tablosu", "Kademe 9 (en dusuk) basari (%)", "", 8, 0, 100, 0)                      \
	X(ISABET_9_NORMAL, "01 Isabet tablosu", "Kademe 9 (en dusuk) normal (%)", "", 40, 0, 100, 0)                     \
                                                                                                                     \
	/* ---------------- 02 Oyuncu > Canavar (AIServer) ---------------- */                                          \
	X(PVE_NORMAL_CARPAN, "02 Oyuncu > Canavar", "Normal vurus hasar carpani (%)",                                    \
		"Oyuncunun moba normal (R) vurusunun son hasari bununla carpilir.", 100, 0, 1000, 0)                         \
	X(PVE_SKILL_CARPAN, "02 Oyuncu > Canavar", "Yakin dovus skill carpani (%)",                                      \
		"Warrior / rogue / mage yakin dovus skilleri (tablo tipi 1).", 100, 0, 1000, 0)                              \
	X(PVE_OK_CARPAN, "02 Oyuncu > Canavar", "Ok skilleri carpani (%)", "Okcu ok skilleri (tablo tipi 2).", 100, 0,  \
		1000, 0)                                                                                                     \
	X(PVE_BUYU_CARPAN, "02 Oyuncu > Canavar", "Buyu carpani (%)", "Mage / priest hasar buyuleri (tablo tipi 3).",     \
		100, 0, 1000, 0)                                                                                             \
	X(PVE_SALDIRI_KATSAYI, "02 Oyuncu > Canavar", "Formul: saldiri katsayisi",                                       \
		"Temel hasar B = Saldiri x KATSAYI / (mob AC + AC_EK). Orijinal 200.", 200, 1, 2000, 0)                       \
	X(PVE_AC_EK, "02 Oyuncu > Canavar", "Formul: AC eki",                                                            \
		"Temel hasar B = Saldiri x KATSAYI / (mob AC + AC_EK). Buyurse AC'nin etkisi azalir. Orijinal 240.", 240, 1,  \
		5000, 0)                                                                                                     \
	X(PVE_NORMAL_TABAN, "02 Oyuncu > Canavar", "Formul: normal vurus taban",                                         \
		"Normal vurus = B x TABAN + rastgele(0..B) x RASTGELE. Orijinal 0.85.", 0.85, 0, 10, 0)                      \
	X(PVE_NORMAL_RASTGELE, "02 Oyuncu > Canavar", "Formul: normal vurus rastgele payi", "Orijinal 0.3.", 0.3, 0, 10,  \
		0)                                                                                                           \
	X(PVE_SKILL_RASTGELE, "02 Oyuncu > Canavar", "Formul: yakin dovus skill rastgele payi",                          \
		"Skill = B x skill% + rastgele x PAY. Orijinal 0.3.", 0.3, 0, 10, 0)                                         \
	X(PVE_OK_TABAN, "02 Oyuncu > Canavar", "Formul: ok taban", "Ok = H x TABAN + rastgele(0..H) x PAY. Orijinal 0.6.", \
		0.6, 0, 10, 0)                                                                                               \
	X(PVE_OK_RASTGELE, "02 Oyuncu > Canavar", "Formul: ok rastgele payi", "Orijinal 1.0.", 1.0, 0, 10, 0)            \
	X(PVE_BUYU_DIREN_SINIRI, "02 Oyuncu > Canavar", "Buyu: mob direnci en fazla",                                    \
		"Mobun element direnci bu degerden fazla sayilmaz (bosslar 200+ direncle buyuden iyilesiyordu). Myko 150.",   \
		150, 0, 199, 0)                                                                                              \
	X(PVE_BUYU_ZEKA_EK, "02 Oyuncu > Canavar", "Buyu: zeka eki",                                                     \
		"Buyu gucu = skill hasari x (zeka + EK) / BOLEN. Orijinal 20.", 20, 0, 1000, 0)                              \
	X(PVE_BUYU_ZEKA_BOLEN, "02 Oyuncu > Canavar", "Buyu: zeka boleni", "Orijinal 170.", 170, 1, 5000, 0)             \
	X(PVE_BUYU_TABAN, "02 Oyuncu > Canavar", "Buyu: taban", "Hasar = TABAN x (guc - DIRENC_ETKI x guc x direnc/200) "  \
		"+ rastgele x RASTGELE. Orijinal 0.7.", 0.7, 0, 10, 0)                                                       \
	X(PVE_BUYU_DIREN_ETKI, "02 Oyuncu > Canavar", "Buyu: direncin etkisi", "Orijinal 0.9. 0 = direnc hic etmez.",      \
		0.9, 0, 10, 0)                                                                                               \
	X(PVE_BUYU_RASTGELE, "02 Oyuncu > Canavar", "Buyu: rastgele payi", "Orijinal 0.2.", 0.2, 0, 10, 0)               \
	X(PVE_MIN_HASAR, "02 Oyuncu > Canavar", "En az hasar", "Isabet eden her vurus en az bu kadar. 0 = kapali.", 0, 0, \
		30000, 0)                                                                                                    \
	X(PVE_MAX_HASAR, "02 Oyuncu > Canavar", "En cok hasar", "Tek vurus bundan fazla olamaz. 0 = sinirsiz.", 0, 0,     \
		30000, 0)                                                                                                    \
                                                                                                                     \
	/* ---------------- 03 Oyuncu > Oyuncu (Ebenezer) ---------------- */                                           \
	X(PVP_NORMAL_CARPAN, "03 Oyuncu > Oyuncu (PvP)", "Normal vurus hasar carpani (%)", "", 100, 0, 1000, 0)          \
	X(PVP_SKILL_CARPAN, "03 Oyuncu > Oyuncu (PvP)", "Yakin dovus skill carpani (%)", "", 100, 0, 1000, 0)            \
	X(PVP_OK_CARPAN, "03 Oyuncu > Oyuncu (PvP)", "Ok skilleri carpani (%)", "", 100, 0, 1000, 0)                     \
	X(PVP_BUYU_CARPAN, "03 Oyuncu > Oyuncu (PvP)", "Buyu carpani (%)", "Oyuncunun oyuncuya attigi hasar buyuleri.",   \
		100, 0, 1000, 0)                                                                                             \
	X(PVP_SALDIRI_KATSAYI, "03 Oyuncu > Oyuncu (PvP)", "Formul: saldiri katsayisi",                                  \
		"B = Saldiri x KATSAYI / (hedef AC + AC_EK). Orijinal 200.", 200, 1, 2000, 0)                                 \
	X(PVP_AC_EK, "03 Oyuncu > Oyuncu (PvP)", "Formul: AC eki", "Orijinal 240.", 240, 1, 5000, 0)                     \
	X(PVP_NORMAL_TABAN, "03 Oyuncu > Oyuncu (PvP)", "Formul: normal vurus taban", "Orijinal 0.85.", 0.85, 0, 10, 0)   \
	X(PVP_NORMAL_RASTGELE, "03 Oyuncu > Oyuncu (PvP)", "Formul: normal vurus rastgele payi", "Orijinal 0.3.", 0.3, 0, \
		10, 0)                                                                                                       \
	X(PVP_SKILL_RASTGELE, "03 Oyuncu > Oyuncu (PvP)", "Formul: yakin dovus skill rastgele payi", "Orijinal 0.3.",      \
		0.3, 0, 10, 0)                                                                                               \
	X(PVP_OK_TABAN, "03 Oyuncu > Oyuncu (PvP)", "Formul: ok taban", "Orijinal 0.6.", 0.6, 0, 10, 0)                  \
	X(PVP_OK_RASTGELE, "03 Oyuncu > Oyuncu (PvP)", "Formul: ok rastgele payi", "Orijinal 1.0.", 1.0, 0, 10, 0)       \
	X(PVP_SILAH_DIREN_BOLEN, "03 Oyuncu > Oyuncu (PvP)", "Silah direnci boleni",                                     \
		"Hedefin kilic / balta / ok ... direnci: hasar -= hasar x direnc / BOLEN. Orijinal 200.", 200, 1, 5000, 0)    \
	X(PVP_ELEMENT_DIREN_SINIRI, "03 Oyuncu > Oyuncu (PvP)", "Silah elementi: direnc en fazla",                       \
		"Ates / buz / simsek silah ek hasarinda hedef direnci en fazla bu kadar sayilir. Orijinal 200.", 200, 0,      \
		5000, 0)                                                                                                     \
	X(PVP_BOLEN, "03 Oyuncu > Oyuncu (PvP)", "Son hasar boleni",                                                     \
		"Normal / skill / ok hasari en sonda buna bolunur. Orijinal 3 (PvP bu yuzden mobdan dusuk).", 3, 0.1, 100, 0) \
	X(PVP_BUYU_KARIZMA_BOLEN, "03 Oyuncu > Oyuncu (PvP)", "Buyu: karizma boleni",                                    \
		"Buyu gucu = skill hasari x karizma / BOLEN. Orijinal 170.", 170, 1, 5000, 0)                                \
	X(PVP_BUYU_TABAN, "03 Oyuncu > Oyuncu (PvP)", "Buyu: taban", "Orijinal 0.7.", 0.7, 0, 10, 0)                     \
	X(PVP_BUYU_DIREN_ETKI, "03 Oyuncu > Oyuncu (PvP)", "Buyu: direncin etkisi", "Orijinal 0.9.", 0.9, 0, 10, 0)      \
	X(PVP_BUYU_RASTGELE, "03 Oyuncu > Oyuncu (PvP)", "Buyu: rastgele payi", "Orijinal 0.2.", 0.2, 0, 10, 0)          \
	X(PVP_BUYU_BOLEN, "03 Oyuncu > Oyuncu (PvP)", "Buyu: son hasar boleni",                                          \
		"Oyuncu ve mob buyulerinin oyuncuya hasari en sonda buna bolunur. Orijinal 3.", 3, 0.1, 100, 0)              \
	X(PVP_MIN_HASAR, "03 Oyuncu > Oyuncu (PvP)", "En az hasar", "0 = kapali.", 0, 0, 30000, 0)                       \
	X(PVP_MAX_HASAR, "03 Oyuncu > Oyuncu (PvP)", "En cok hasar", "0 = sinirsiz.", 0, 0, 30000, 0)                    \
                                                                                                                     \
	/* ---------------- 04 Canavar > Oyuncu ---------------- */                                                     \
	X(NPC_HASAR_CARPAN, "04 Canavar > Oyuncu", "Mob vurus hasar carpani (%)",                                        \
		"Moblarin oyuncuya normal vurusu bununla carpilir.", 100, 0, 1000, 0)                                         \
	X(NPC_BOSS_HASAR_CARPAN, "04 Canavar > Oyuncu", "Boss vurus ek carpani (%)",                                     \
		"Boss tipindeki mob (NPC tipi 3) icin ustune bir carpan daha.", 100, 0, 1000, 0)                              \
	X(NPC_BUYU_CARPAN, "04 Canavar > Oyuncu", "Mob buyu hasar carpani (%)",                                          \
		"Moblarin oyuncuya attigi buyuler (kuleler haric, onlar Guard Tower bolumunde).", 100, 0, 1000, 0)           \
	X(NPC_SALDIRI_KATSAYI, "04 Canavar > Oyuncu", "Formul: saldiri katsayisi",                                       \
		"B = mob saldirisi x KATSAYI / (oyuncu AC + AC_EK). Orijinal 200.", 200, 1, 2000, 0)                         \
	X(NPC_AC_EK, "04 Canavar > Oyuncu", "Formul: AC eki", "Orijinal 240.", 240, 1, 5000, 0)                          \
	X(NPC_TABAN, "04 Canavar > Oyuncu", "Formul: taban", "Hasar = B x TABAN + rastgele(0..B) x RASTGELE. Orijinal 0.85.", \
		0.85, 0, 10, 0)                                                                                              \
	X(NPC_RASTGELE, "04 Canavar > Oyuncu", "Formul: rastgele payi", "Orijinal 0.3.", 0.3, 0, 10, 0)                  \
	X(NPC_KRITIK_CARPAN, "04 Canavar > Oyuncu", "Buyuk basari (kritik) carpani",                                     \
		"Mob buyuk basari yaparsa hasar bununla carpilir. Orijinal 1.5.", 1.5, 0, 10, 0)                              \
	X(NPC_MAX_KAT, "04 Canavar > Oyuncu", "Tek vurus en fazla (mob saldirisinin kati)",                              \
		"Bir mob vurusu mob saldiri degerinin bu katini gecemez. Orijinal 2.6.", 2.6, 0.1, 100, 0)                    \
	X(NPC_NPC_CARPAN, "04 Canavar > Oyuncu", "Mob > mob hasar carpani (%)",                                          \
		"Guard / kule gibi NPC'lerin moblara (ve moblarin onlara) vurusu.", 100, 0, 1000, 0)                          \
                                                                                                                     \
	/* ---------------- 05 Guard Tower ---------------- */                                                          \
	X(KULE_HASAR_ALIR, "05 Guard Tower", "Kule hasar alir mi (1 evet / 0 hayir)",                                    \
		"0 = Guard Tower'lara kimse hasar veremez (normal vurus, skill, alan buyusu).", 0, 0, 1, 0)                    \
	X(KULE_BUYU_CARPAN, "05 Guard Tower", "Kule hasar carpani (%)", "Kulenin oyuncuya vurdugu buyunun hasari.", 100,  \
		0, 1000, 0)                                                                                                  \
	X(KULE_SABIT_HASAR, "05 Guard Tower", "Kule sabit hasar",                                                        \
		"0'dan buyukse kule formulu kullanmadan her vurusta tam bu kadar vurur.", 0, 0, 30000, 0)                      \
	X(KULE_VURUS_ARALIGI_MS, "05 Guard Tower", "Kule vurus araligi (ms)",                                            \
		"0 = mob tablosundaki saldiri gecikmesi (1-2 sn arasi). Ornek 1500 = 1.5 sn'de bir.", 0, 0, 10000, 0)          \
	X(KULE_GM_VURUR, "05 Guard Tower", "Kule GM'ye vurur (1 evet / 0 hayir)", "", 1, 0, 1, 0)                         \
                                                                                                                     \
	/* ---------------- 06 Kim kime vurur ---------------- */                                                       \
	X(KURAL_ALAN_SADECE_CANAVAR, "06 Kim kime vurur", "Alan skilleri sadece canavara (1 evet / 0 hayir)",            \
		"1 = mage / priest alan buyuleri (Inferno, Blizzard, Meteor ...) sadece canavarlara (mob, boss, zindan, "    \
		"tuzak) vurur; saticilar, muhafizlar, kuleler, kapilar etkilenmez.",                                           \
		1, 0, 1, 0)                                                                                                  \
	X(KURAL_SERVIS_NPC_HASAR_ALIR, "06 Kim kime vurur", "Satici / hizmet NPC'leri hasar alir",                       \
		"Satici, demirci, Anvil, depocu, kaptan, heykel ... (canavar / muhafiz / kule / kapi disindaki NPC'ler). 0 = asla.", 0, \
		0, 1, 0)                                                                                                     \
	X(KURAL_MUHAFIZ_HASAR_ALIR, "06 Kim kime vurur", "Muhafizlar hasar alir",                                        \
		"Sabit / devriye / dukkan / savas muhafizlari (NPC tipi 11-16). 0 = asla hasar almaz.", 1, 0, 1, 0)          \
	X(KURAL_KAPI_HASAR_ALIR, "06 Kim kime vurur", "Kapi / kristal / sancak hasar alir",                              \
		"Savas kapilari, kristaller, anitlar, kamp kapilari (NPC tipi 50-61, 65-68, 121, 122, 150). 0 = asla.", 1, 0, 1, 0) \
	X(KURAL_AYNI_ULKE_NPC, "06 Kim kime vurur", "Kendi ulkesinin NPC'sine vurulur",                                  \
		"0 = oyuncu kendi ulkesine ait NPC'lere (grubu ayni) hicbir sekilde hasar veremez.", 0, 0, 1, 0)              \
                                                                                                                     \
	/* ---------------- 07 Zamanlama (oyun istemcisi) ---------------- */                                           \
	X(C_OTO_OK_SKILL_BEKLER, "07 Zamanlama (oyun)", "R otomatik ok, skill animasyonunu bekler",                      \
		"1 = okcu R ile otomatik ok atarken onceki skillin animasyonu bitene kadar ok atmaz (29.11 surumu, ok gec "  \
		"cikiyordu). 0 = otomatik ok hic beklemez.",                                                                   \
		0, 0, 1, 1)                                                                                                  \
	X(C_OTO_OK_EK_MS, "07 Zamanlama (oyun)", "R otomatik ok: oklar arasi ek sure (ms)",                              \
		"Otomatik ok araligi = ok skillinin hazirlama suresi + bu sure. Orijinal 150.", 150, 0, 3000, 1)              \
	X(C_SKILL_ANIM_KILIDI, "07 Zamanlama (oyun)", "Skill animasyonu bitmeden sonraki skill yok",                     \
		"1 = bir skillin animasyonu bitmeden yenisi cikmaz (R / W / S keser). 0 = sadece skill arasi bekleme.", 1, 0,  \
		1, 1)                                                                                                        \
	X(C_SKILL_ANIM_MAX_MS, "07 Zamanlama (oyun)", "Animasyon kilidi en fazla (ms)",                                  \
		"Animasyon ne kadar uzun olursa olsun kilit en fazla bu kadar surer.", 4000, 100, 10000, 1)                   \
	X(C_BIRAKMA_ANIM_MAX_MS, "07 Zamanlama (oyun)", "Birakma animasyonu en fazla (ms)",                              \
		"Buyu / ok cikinca oynayan birakma animasyonu en fazla bu kadar beklenir.", 2500, 50, 10000, 1)               \
	X(C_BUYU_SONRASI_MS, "07 Zamanlama (oyun)", "Buyu ciktiktan sonra kisa bekleme (ms)",                            \
		"Buyu cikinca karakter bu kadar sure yeni saldiri yapmaz. Orijinal 300.", 300, 0, 3000, 1)                     \
	X(C_OK_UCUS_HIZI, "07 Zamanlama (oyun)", "Ok ucus hizi (%)",                                                     \
		"Ok skillerinde okun hedefe ucus hizi. 100 = orijinal, Myko 85.", 85, 10, 500, 1)                             \
	X(C_IGNITION_HIZ, "07 Zamanlama (oyun)", "Ignition hizi (%)", "Mage Ignition diger skillerden bu kadar hizli. "  \
		"Myko 130.", 130, 25, 400, 1)                                                                                    \
	/* ---------------- 08 Ticaret ve pazar ---------------- */                                                    \
	X(TICARET_ACIK, "08 Ticaret ve pazar", "Oyuncular arasi ticaret (trade) acik (1 / 0)",                         \
		"0 yapilirsa kimse kimseye ticaret istegi gonderemez.", 1, 0, 1, 1)                                         \
	X(TICARET_SAG_TIK, "08 Ticaret ve pazar", "(kullanilmiyor) eski sag tik ticaret",                              \
		"Ticaret artik sadece Trade dugmesi / komut listesi > Trade ile. Sag tik pazari acar.", 1, 0, 1, \
		1)                                                                                                           \
	X(TICARET_MESAFE, "08 Ticaret ve pazar", "Ticaret icin en fazla mesafe (metre)",                               \
		"Yakindan ticaret isteginde iki oyuncu arasi en fazla bu kadar olabilir. Orijinal yaklasik 7.", 10, 2, 100,  \
		1)                                                                                                           \
	X(TICARET_KARSI_ULKE, "08 Ticaret ve pazar", "Karus ile El Morad ticaret yapabilir (1 / 0)",                   \
		"Orijinal 0: sadece ayni ulke.", 0, 0, 1, 1)                                                                 \
	X(PAZAR_ACIK, "08 Ticaret ve pazar", "Oyuncu pazari (merchant tezgahi) acik (1 / 0)",                         \
		"Y tusu / komut listesi > Merchant: 12 kareli pazar penceresi, tezgah kurulur.", 1, 0, 1, 1) \
	X(PAZAR_HER_YERDE, "08 Ticaret ve pazar", "(kullanilmiyor) eski pazar panosu",                                   \
		"Eski ilan panosu ayari. Pazar tezgahi artik her yerde kurulur.", 1, 0, 1,    \
		1)                                                                                                           \
	X(PAZAR_UZAK_UCRET, "08 Ticaret ve pazar", "Panodan uzaktan ticaret ucreti (gold)",                             \
		"Panodaki ilana uzaktan ticaret istegi gonderen bu kadar gold oder. Orijinal 5000.", 5000, 0, 10000000, 0)  \
	X(PAZAR_TUS_Y, "08 Ticaret ve pazar", "(kullanilmiyor) eski Y tusu pazar ayari", "", 1, 0, 1, 1)                     \
	/* ---------------- 09 Level up ---------------- */                                                            \
	X(LEVELUP_EFEKT, "09 Level up", "Level up efekti (1 / 0)", "Seviye atlayinca karakterin uzerinde efekt.", 1, 0, \
		1, 1)                                                                                                        \
	X(LEVELUP_FX_KARUS, "09 Level up", "Karus level up efekt no (fx.tbl)",                                         \
		"Data\\fx.tbl icindeki efekt numarasi. Orijinal 10012. Bulunamazsa diger ulkenin efekti denenir.", 10012, 1, \
		999999, 1)                                                                                                   \
	X(LEVELUP_FX_ELMORAD, "09 Level up", "El Morad level up efekt no (fx.tbl)", "Orijinal 10018.", 10018, 1, 999999, \
		1)                                                                                                           \
	X(LEVELUP_MESAJ, "09 Level up", "Level up sohbet mesaji (1 / 0)", "Seviye atlayinca sohbette sari yazi.", 1, 0, \
		1, 1)                                                                                                        \
	X(MORADON_KARSI_PARTI, "08 Ticaret ve pazar", "Moradon'da Karus + El Morad parti kurabilir (1 / 0)",           \
		"Iki oyuncu da Moradon'dayken farkli ulkeden parti daveti gecer.", 1, 0, 1, 1)                             \
	X(MORADON_KARSI_TICARET, "08 Ticaret ve pazar", "Moradon'da Karus + El Morad ticaret yapabilir (1 / 0)",       \
		"Iki oyuncu da Moradon'dayken farkli ulkeden ticaret (trade) gecer.", 1, 0, 1, 1)                             \
	X(OK_ELEMENT_SURE, "03 Oyuncu > Oyuncu", "Ates / zehir oku: sureli hasar suresi (sn)",                         \
		"Fire Arrow / Fire Shot / Explosive Shot ve Poison Arrow / Poison Shot / Viper vurunca hedef bu kadar saniye " \
		"her saniye hasar alir (oyuncu ve canavar). 0 = kapali (eski davranis).", 4, 0, 30, 0)                       \
	X(OK_ELEMENT_BONUS_1, "03 Oyuncu > Oyuncu", "Fire / Poison Arrow: silahin her 10 ates / zehir hasarina ek",      \
		"Saniyelik sureli hasara eklenir. Silahta 30 Flame Damage varsa 3 x bu deger.", 10, 0, 1000, 0)            \
	X(OK_ELEMENT_BONUS_2, "03 Oyuncu > Oyuncu", "Fire / Poison Shot: silahin her 10 ates / zehir hasarina ek",      \
		"Saniyelik sureli hasara eklenir.", 20, 0, 1000, 0)                                                          \
	X(OK_ELEMENT_BONUS_3, "03 Oyuncu > Oyuncu", "Explosive Shot / Viper: silahin her 10 ates / zehir hasarina ek",  \
		"Saniyelik sureli hasara eklenir.", 30, 0, 1000, 0)                                                         \
	X(BOLGE_SEVIYE_MORADON, "09 Bolgeler", "Lunar Valley ve Moradon'dan Luferson / El Morad gecis leveli",                 \
		"Bu levelin altindaki oyuncu Lunar Valley'e ve Moradon'dan Luferson / El Morad'a gecemez.", 15, 1, 83, 0)                               \
	X(BOLGE_SEVIYE_KOLONI, "09 Bolgeler", "Colony Zone gecis leveli",                                               \
		"Bu levelin altindaki oyuncu Colony Zone'a giremez (eski 20).", 35, 1, 83, 0)

namespace MykoDenge
{

enum Anahtar : int
{
#define MYKO_DENGE_ENUM(ad, kat, baslik, aciklama, vars, enaz, encok, istemci) ad,
	MYKO_DENGE_LISTE(MYKO_DENGE_ENUM)
#undef MYKO_DENGE_ENUM
		ADET
};

struct Tanim
{
	const char* Anahtar;
	const char* Kategori;
	const char* Ad;
	const char* Aciklama;
	double Varsayilan;
	double EnAz;
	double EnCok;
	bool Istemci;
};

inline const Tanim& TanimAl(int i)
{
	static const Tanim tablo[ADET + 1] = {
#define MYKO_DENGE_TANIM(ad, kat, baslik, aciklama, vars, enaz, encok, istemci) \
	{ #ad, kat, baslik, aciklama, static_cast<double>(vars), static_cast<double>(enaz), static_cast<double>(encok), istemci != 0 },
		MYKO_DENGE_LISTE(MYKO_DENGE_TANIM)
#undef MYKO_DENGE_TANIM
			{ "", "", "", "", 0.0, 0.0, 0.0, false }
	};
	return tablo[(i >= 0 && i < ADET) ? i : ADET];
}

// Isabet tablosu: oran -> 1 buyuk basari, 2 basari, 3 normal, 4 iska (sunucularin GREAT_SUCCESS..FAIL degerleri).
// deger: anahtar -> guncel deger. random: 1..10000.
template <typename DegerFn>
inline int IsabetSonucu(float rate, int random, DegerFn deger)
{
	rate = static_cast<float>(rate * deger(ISABET_ORAN_CARPAN) / 100.0);

	int kademe = 8; // 0..8
	const Anahtar esikler[8] = { ISABET_1_ESIK, ISABET_2_ESIK, ISABET_3_ESIK, ISABET_4_ESIK, ISABET_5_ESIK,
		ISABET_6_ESIK, ISABET_7_ESIK, ISABET_8_ESIK };
	for (int i = 0; i < 8; i++)
	{
		if (rate >= deger(esikler[i]))
		{
			kademe = i;
			break;
		}
	}

	const Anahtar buyuk = static_cast<Anahtar>(ISABET_1_BUYUK + kademe * 4);
	// kademe 9'un esigi yok: BUYUK / BASARI / NORMAL sirali
	const Anahtar b     = kademe < 8 ? buyuk : ISABET_9_BUYUK;
	const double p1     = deger(b) * 100.0;
	const double p2     = p1 + deger(static_cast<Anahtar>(b + 1)) * 100.0;
	const double p3     = p2 + deger(static_cast<Anahtar>(b + 2)) * 100.0;

	if (random <= p1)
		return 1;
	if (random <= p2)
		return 2;
	if (random <= p3)
		return 3;
	return 4;
}

} // namespace MykoDenge

#endif // SHARED_MYKODENGETANIM_H
