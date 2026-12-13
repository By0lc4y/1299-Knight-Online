# Kod haritası (1299 Knight Online)

Amaç: bir değişiklik için projenin tamamını taramak yerine sadece ilgili dosyaları açmak.
Her sistem için dosya + ana fonksiyon listesi. Yeni bir sistem eklenince buraya bir satır ekle.
`grep` ile fonksiyon adını arayıp sadece o bölgeyi oku (User.cpp 16k, GameProcMain.cpp 9k satır).

Kısaltmalar: **S** = sunucu `src/Server/Ebenezer/`, **AI** = `src/Server/AIServer/`, **C** = oyun `src/Client/WarFare/`.

## Skill / kombo / animasyon (oyun tarafı)
- C `MagicSkillMng.cpp/.h`: `MsgSend_MagicProcess` (tüm skill kontrolleri: koşarken durma, okçu kilidi, kombo, bekleme),
  `MykoComboCancel`, `MykoComboFail`, `MykoIsGatedSkill`, `MykoIsMeleeSkill`, `MykoMeslek`, `StartSkillMagicAtTargetPacket`, Tick (m_fMykoFailLeft, m_bMykoSkillAnim).
- Ayar tabloları: DB `MYKO_SKILL_GECIKME`, `MYKO_DENGE`; S `MykoGm.cpp` (`LoadSkillDelays`, WIZ_MYKO_SETTINGS).
- Sunucu skill işleme: S `MagicProcess.cpp` (hedef kontrolleri, alan skilleri, type1-9).
- Editör: `tools/KOSkillEditor`.

## Hareket / fare / klavye girişi (oyun tarafı)
- C `GameProcMain.cpp`: `ProcessLocalInput` (tuşlar, hotkey), `OnMouseLBtnPress` (tek tık seç / yere yürü), `OnMouseLbtnDown` (basılı tut yürü),
  `OnMouseLDBtnPress` (çift tık R), `OnMouseRBtnPress` (sağ tık NPC/kutu/pazar), `CommandMove`, `MykoTiklananYon`, `MykoSadeceDon`, `TryStartAttack`.
- C `PlayerMySelf.cpp`: `TargetOrPosMove` (hedefe/noktaya yürüme), C `PlayerBase.cpp`: `RotateTo`, `TickYaw`.
- C `UIManager.cpp`: `MouseProc` (hangi pencere tıklamayı yutar; `MykoGecirgenPencere` = hedef çubuğu/chat/Information tıklama geçirir).

## Doğma / ışınlanma / bölge geçişi (sunucu)
- S `User.cpp`: `Regene` (ölüm sonrası doğma), `ZoneChange`, `Warp`, `Home`, `GetFixedTownSpawn` (Moradon 262.1/300.1, Colony Human 632/912 Karus 1366/1085 ±5 m),
  `RecvZoneChange` (yükleme bitti), `BlinkTimeCheck` + `MykoKorumaBaslat` (yarı görünmez koruma), `HpChange`.
- S `User.h`: sabitler `MORADON_SPAWN_*`, `KOLONI_*`. Bölge seviye sınırı: `ZoneChange` + `MYKO_DENGE` (BOLGE_SEVIYE_*).
- Mob saldırısı sunucuya: S `AISocket.cpp` (`RecvNpcAttack`, `RecvUserFail`, `RecvUserHP`).

## Klan / pelerin / simge / ittifak / kral / kale
- S `MykoSistem.cpp/.h`: `SecimAl` (NPC menü seçimleri 9000001+), pelerin listesi/fiyat (`PelerinListesiGonder`), `KlanSifirla`, Knight Clerk pelerin anahtarı, Sarvice [Cape Merchant], kral/kira/kale/dönüşüm (+kral +kira +kale +klan +donusum).
- S `Knights.cpp`, `KnightsManager.cpp`, `KnightsSiegeWar.cpp` (asıl klan sistemi).
- C `MykoPencere.cpp/.h`: sunucu tarifli pencereler + `CUIMykoPelerinDukkan` (co_KnightsMantleShop_us.uif), `CUIMykoSimge` (co_knights_crest*), `OnizleCiz`.
- C `MykoGorunum.cpp` + `PlayerBase.cpp` (`MykoPelerinCiz`, pelerin sallanma), HB görünümü.

## Parti
- `src/shared/MykoParti.h` (seviye aralığı tablosu). S `User.cpp` parti davet/BBS (`PartyRequest` vb.). C `UIPartyOrForce.cpp`, `GameProcMain.cpp` (`MykoPartiXTikla`).
- Seeking Party penceresi (co_PartyBoard_us.uif, PERS/LEADER paneli, 22 satır): C `UIPartyBBS.cpp` (`Load`, `MykoPanelSec`, `MykoBasliklar`, `MsgRecv_RefreshData`). S `User.cpp` `PartyBBSRegister/Delete/Needed` + `MykoPartiIlanda` (PERS = partisiz ilan, LEADER = ilanlı parti lideri; Moradon dışında sadece kendi ulusu, Moradon'da iki ulus). Satır: ad, level, class, ulus (nick mavi/kırmızı). Paket sonu: tür baytı (0/1).

## Özel mesaj (PM)
- C `UIChat.cpp` (`@isim mesaj`, Private düğmesi), `GameProcMain.cpp` `MsgSend_ChatSelectTarget` / `WIZ_CHAT_TARGET` cevabı. S `User.cpp` `ChatTargetSelect`, `Chat` (`PRIVATE_CHAT`).
- `/pm nick` komutu: `GameProcMain.cpp` `Init` (`g_szCmdMsg[CMD_WHISPER] = "pm"`), `ParseChattingCommand` `CMD_WHISPER` (`m_bMykoPmSohbetAc` -> hedef secilince sohbet kutusu acilir). H > PM: `UICmdList.cpp` -> `UICmdEdit.cpp` (Enter/Tamam -> `/pm nick`).
- Klasik PM pencereleri: C `MykoPm.cpp/.h` (`CMykoPm` yonetici, `CUIMykoPmAcik` = `UI_us\co_whisper_open_us.uif`, `CUIMykoPmKapali` = `co_whisper_close_us.uif`; UI tablosu `szOpenChat`/`szCloseChat`). Gelen PRIVATE `MsgRecv_Chat` -> `MesajGeldi`; `WIZ_CHAT_TARGET` -> `SecimCevabi`; `MsgSend_ChatSelectTarget(nick, bPencereAc)`. Cubuklar sohbetin ustunde, yeni gelen en ustte, okunmamis mavi yanip soner. S `ChatTargetSelect`: bulunamazsa hedef -1, dogru nick doner. Sohbet Private dugmesi -> `UIChat.cpp` -> `CMykoPm::PrivateDugmesi` (secili oyuncu). ESC -> `CMykoPm::Esc` (`GameProcMain` `ProcessUIKeyInput`). Boyut `BUYUTME`, konum `Duzenle`, surukleme `CUIMykoPmAcik::MouseProc`.

## Ticaret / pazar (tezgah)
- S `MykoPazar.cpp` (WIZ_MERCHANT), S `User.cpp` (Exchange*). C `MykoPazar.cpp/.h` (tezgah penceresi, vitrin, kısayollar), C `SubProcPerTrade.cpp`, `UITransactionDlg.cpp`.

## Görevler (NPC konuşmaları)
- Senaryolar: `assets/Server/QUESTS/<bölge>.evt` (EVENT blokları, SELECT_MSG/RUN_EVENT/GIVE_ITEM...).
- NPC → ilk event: S `User.cpp` `ClientEvent` (NPC türüne göre switch), teleport kapıları DB `EVENT_TRIGGER`.
- Komut çözümleme: S `EXEC.cpp`, `LOGIC_ELSE.cpp`, `EVENT.cpp`; çalıştırma: `User.cpp` `RunEvent`, `SelectMsg`.
- Oyun metinleri: istemci `Quest_Menu_us.tbl`, `Quest_Talk_us.tbl`, `Quest_Content_us.tbl` (Open-KO/ko-client-assets Data/*.csv).
- C `UIQuestMenu.cpp`, `UIQuestTalk.cpp`.

## Drop / mob / NPC
- AI `Npc.cpp` (mob davranışı, saldırı), AI `AIServerApp.cpp` (K_NPCPOS yükleme). DB `K_MONSTER`, `K_MONSTER_ITEM`, `K_NPC`, `K_NPCPOS`.
- C `MykoDropPanel.cpp/.h` (D düğmesi drop paneli). Kule: S/AI guard tower (`FindEnemy`).

## Upgrade / anvil
- S `User.cpp` ItemUpgrade bölümü, DB `ITEM_UPGRADE`, `ITEMUP_PROBABILITY`; editör `tools/KOUpgradeEditor`.

## Denge ayarları
- `src/shared/MykoDengeTanim.h` (anahtar listesi), `src/Server/shared-server/MykoDenge.h` (`MykoDenge::Al`), istemci `MykoDengeAl`. Editör `tools/KODengeEditor`.

## GM komutları
- S `MykoGm.cpp/.h` (+komutlar, ayar yenileme). Liste: release `GM_Komutlari.txt`.

## Editörler / araçlar
- `tools/KOEditor` (karakter/eşya/drop/harita), `tools/KOSkillEditor`, `tools/KOUpgradeEditor`, `tools/KODengeEditor`, `tools/KOHarita3D`.

## Derleme / paket
- `.github/workflows/myko_server_paket.yml` (Ebenezer.exe + KnightOnLine.exe → release `son-surum` myko-sunucu.zip; dal için workflow_dispatch),
  `.github/workflows/myko_editor.yml` (editörler). Veritabanı betikleri `db/` (03_veriler.sql UTF-16).

## Oyun arayüz dosyaları
- UIF/DXT dosyaları kullanıcıda; içeriğe bakmak için Open-KO/ko-client-assets (`UI_US/*.uif`). UIF = CN3UIBase ağacı (`src/N3Base/N3UIBase.cpp` `Load`).

## Yeni NTT haritaları (Monster Stone 81, BDW 84)
- Sabitler: `src/shared/globals.h` `MYKO_ZONE_MONSTER_STONE`, `MYKO_ZONE_BDW`. GM: `MykoGm.cpp` `BolgeKodu` (MS, BDW).
- İstemci: `GameBase.cpp` `MykoYeniHaritalariEkle` (Zones.tbl'de yoksa satırı koddan ekler, `N3TableBase.h` `AddIfMissing`).
- Yeni OPD başlığı (int32 ad uzunluğu + şifreli ad + int32 sürüm, liste ortasında ve sonda kontrol adı): `src/N3Base/N3ShapeMgr.cpp` `CN3ShapeMgr::Load`.
- Zemin: NTT .gtd varsa `tools/smd2gtd/ntt_gtd_to_1299.py` (dokulu, asil yol); yoksa `tools/smd2gtd/smd_to_gtd.py` sunucu .smd yüksekliklerinden dokusuz .gtd üretir (`*_myko.gtd`).
- Sunucu: ZONE_INFO satırları + MAP\\In_dungeon0X.smd (oyun verisi depoda yok, kullanıcıda).
