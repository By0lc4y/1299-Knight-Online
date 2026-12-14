:r schema.sql
GO
INSERT dbo.ITEM VALUES (100110000,'Hero Sword',22,3,0,0,134,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
SELECT TOP (0) * INTO dbo.MYKO_NTT_1299_LOG_V1 FROM dbo.ITEM;
GO
:r ..\Upgrade.sql
GO
IF NOT EXISTS(SELECT 1 FROM dbo.ITEM WHERE Num=100110001 AND Damage=135 AND ItemType=4)
 THROW 51000,'wrong target',1;
IF (SELECT COUNT(*) FROM dbo.MYKO_NTT_ANVIL)<>2 THROW 51000,'wrong count',1;
GO
:r ..\Revert.sql
GO
IF (SELECT COUNT(*) FROM dbo.ITEM)<>1 OR NOT EXISTS(SELECT 1 FROM dbo.ITEM WHERE strName='Hero Sword' AND ItemType=0)
 THROW 51000,'rollback failed',1;
