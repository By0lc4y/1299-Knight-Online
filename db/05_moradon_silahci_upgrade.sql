-- Moradon silahcisi Nauke[Arms] (sSid 13004) artik (+0) yerine (+1) silah satar.
-- (+0) silahlar ITEM_UPGRADE tablosunda tarif olmadigi icin ORSte (Magic Anvil) basilamaz.
-- (+1) silahlar ayni silahlarin basilabilir halidir (ItemType 5), Upgrade Scroll ile +2, +3 ... olur.
-- Magaza listesi = iSellingGroup: 201000 -> grup 201, uzanti 000 (+0); 201001 -> uzanti 001 (+1).
-- Tekrar calistirmak zararsizdir.
USE [KN_online]
GO
SET NOCOUNT ON
UPDATE [K_NPC] SET [iSellingGroup] = 201001 WHERE [sSid] = 13004 AND [iSellingGroup] = 201000
PRINT 'Nauke[Arms] (+1) silah satacak sekilde ayarlandi. Guncellenen satir: ' + CAST(@@ROWCOUNT AS varchar(10))
GO
