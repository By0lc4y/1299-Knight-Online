-- Guard Tower (ulke kuleleri) ayari.
--   5300: El Morad kulesi -> KARUS oyuncularina vurur (byGroup 2)
--   5400: Karus kulesi    -> HUMAN (El Morad) oyuncularina vurur (byGroup 1)
-- Adlari editorde kolay bulunsun diye degistirilir. Sunucu kodu bu kuleleri Moradon'da da aktif yapar.
-- Haritaya koymak icin: harita editorunde 'guard tower' ara, 'Hicbir haritada yok' listesinden ekle.
-- Tekrar calistirmak zararsizdir.
USE [KN_online]
GO
SET NOCOUNT ON
UPDATE [K_NPC] SET [strName] = 'Guard Tower - Karusa vurur', [byGroup] = 2, [byActType] = 0 WHERE [sSid] = 5300
PRINT 'El Morad kulesi (Karus''a vurur, 5300): ' + CAST(@@ROWCOUNT AS varchar(10))
UPDATE [K_NPC] SET [strName] = 'Guard Tower - Humana vurur', [byGroup] = 1, [byActType] = 0 WHERE [sSid] = 5400
PRINT 'Karus kulesi (Human''a vurur, 5400): ' + CAST(@@ROWCOUNT AS varchar(10))
GO
