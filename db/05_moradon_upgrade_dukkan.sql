-- Moradon silah ve zirh saticilari artik (+0) yerine basilabilir (+1) esya satar.
-- (+0) esyalarin ITEM_UPGRADE tarifi yoktur, Magic Anvil'de basilamaz.
-- (+1) esyalar ayni esyalarin basilabilir halidir (ItemType 5); Upgrade Scroll ile +2, +3 ... olur.
-- Magaza listesi = K_NPC.iSellingGroup: 201000 -> grup 201, uzanti 000 (+0); 201001 -> uzanti 001 (+1).
--   Nauke[Arms]   (13004): 201000 -> 201001  (silah)
--   Rospel[Armor] (13002): 202000 -> 202001  (zirh / kiyafet)
-- Tekrar calistirmak zararsizdir.
USE [KN_online]
GO
SET NOCOUNT ON
UPDATE [K_NPC] SET [iSellingGroup] = 201001 WHERE [sSid] = 13004 AND [iSellingGroup] = 201000
PRINT 'Nauke[Arms] silahci: guncellenen satir ' + CAST(@@ROWCOUNT AS varchar(10))
UPDATE [K_NPC] SET [iSellingGroup] = 202001 WHERE [sSid] = 13002 AND [iSellingGroup] = 202000
PRINT 'Rospel[Armor] zirhci: guncellenen satir ' + CAST(@@ROWCOUNT AS varchar(10))
GO
