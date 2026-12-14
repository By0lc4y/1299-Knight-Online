SET XACT_ABORT ON;
SET NOCOUNT ON;
IF DB_NAME()<>'KN_online' OR OBJECT_ID('dbo.MYKO_NTT_AFTER_V3','U') IS NULL THROW 51001,'V3 kurulumu bulunamadi',1;
IF OBJECT_ID('dbo.KO_V4_Backup','U') IS NOT NULL THROW 51001,'V4 zaten kurulu',1;
CREATE TABLE #Stats(Num int PRIMARY KEY,Grade int,[Damage] int,[FireDamage] int,[IceDamage] int,[LightningDamage] int,[PoisonDamage] int,[HPDrain] int,[MPDamage] int,[MPDrain] int,[MirrorDamage] int,[StrB] int,[StaB] int,[DexB] int,[IntelB] int,[ChaB] int,[MaxHpB] int,[MaxMpB] int,[FireR] int,[ColdR] int,[LightningR] int,[MagicR] int,[PoisonR] int,[CurseR] int);
GO
:r Stats.sql
GO
DECLARE @bak nvarchar(240)=N'KN_V4_'+CONVERT(nvarchar(36),NEWID())+N'.bak';
BACKUP DATABASE KN_online TO DISK=@bak WITH COPY_ONLY,CHECKSUM;
RESTORE VERIFYONLY FROM DISK=@bak WITH CHECKSUM;
PRINT @bak;
GO
BEGIN TRAN;
SELECT i.* INTO dbo.KO_V4_Backup FROM dbo.ITEM i WITH (UPDLOCK,HOLDLOCK)
JOIN #Stats s ON s.Num=i.Num JOIN dbo.MYKO_NTT_ANVIL a ON a.Num=i.Num AND a.Grade=s.Grade
WHERE i.ItemType=4 AND i.Slot BETWEEN 0 AND 4 AND i.Kind<>60;
IF NOT EXISTS(SELECT 1 FROM dbo.KO_V4_Backup) THROW 51001,'Uygun kayit bulunamadi',1;
UPDATE i SET [Damage]=s.[Damage], [FireDamage]=s.[FireDamage], [IceDamage]=s.[IceDamage], [LightningDamage]=s.[LightningDamage], [PoisonDamage]=s.[PoisonDamage], [HPDrain]=s.[HPDrain], [MPDamage]=s.[MPDamage], [MPDrain]=s.[MPDrain], [MirrorDamage]=s.[MirrorDamage], [StrB]=s.[StrB], [StaB]=s.[StaB], [DexB]=s.[DexB], [IntelB]=s.[IntelB], [ChaB]=s.[ChaB], [MaxHpB]=s.[MaxHpB], [MaxMpB]=s.[MaxMpB], [FireR]=s.[FireR], [ColdR]=s.[ColdR], [LightningR]=s.[LightningR], [MagicR]=s.[MagicR], [PoisonR]=s.[PoisonR], [CurseR]=s.[CurseR]
FROM dbo.ITEM i JOIN dbo.KO_V4_Backup b ON b.Num=i.Num JOIN #Stats s ON s.Num=i.Num;
SELECT @@ROWCOUNT AS Updated;
SELECT i.* INTO dbo.KO_V4_After FROM dbo.ITEM i JOIN dbo.KO_V4_Backup b ON b.Num=i.Num;
COMMIT;
