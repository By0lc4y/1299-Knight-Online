SET XACT_ABORT ON;
SET NOCOUNT ON;
IF DB_NAME()<>'KN_online' OR OBJECT_ID('dbo.KO_V4_After','U') IS NULL THROW 51000,'V4 yok',1;
BEGIN TRAN;
IF EXISTS(SELECT * FROM dbo.KO_V4_After EXCEPT SELECT * FROM dbo.ITEM WITH(TABLOCKX,HOLDLOCK))
 THROW 51001,'Kayitlar degismis. Geri alma durdu.',1;
UPDATE i SET [Damage]=s.[Damage], [FireDamage]=s.[FireDamage], [IceDamage]=s.[IceDamage], [LightningDamage]=s.[LightningDamage], [PoisonDamage]=s.[PoisonDamage], [HPDrain]=s.[HPDrain], [MPDamage]=s.[MPDamage], [MPDrain]=s.[MPDrain], [MirrorDamage]=s.[MirrorDamage], [StrB]=s.[StrB], [StaB]=s.[StaB], [DexB]=s.[DexB], [IntelB]=s.[IntelB], [ChaB]=s.[ChaB], [MaxHpB]=s.[MaxHpB], [MaxMpB]=s.[MaxMpB], [FireR]=s.[FireR], [ColdR]=s.[ColdR], [LightningR]=s.[LightningR], [MagicR]=s.[MagicR], [PoisonR]=s.[PoisonR], [CurseR]=s.[CurseR]
FROM dbo.ITEM i JOIN dbo.KO_V4_Backup s ON s.Num=i.Num;
DROP TABLE dbo.KO_V4_After,dbo.KO_V4_Backup;
COMMIT;
