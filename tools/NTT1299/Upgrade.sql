:ON ERROR EXIT
SET XACT_ABORT ON;
SET NOCOUNT ON;
IF DB_NAME()<>'KN_online' THROW 51000,'KN_online bekleniyor',1;
IF OBJECT_ID('dbo.MYKO_NTT_1299_LOG_V1','U') IS NULL THROW 51000,'V2 aktarimi bulunamadi',1;
CREATE TABLE #Plan(Num int PRIMARY KEY,Src int NOT NULL,NextNum int NOT NULL,Grade int NOT NULL,
 Attr int NOT NULL,AP int NOT NULL,AC int NOT NULL,Title nvarchar(50) NOT NULL);
GO
:r Plan.sql
GO
IF EXISTS(SELECT 1 FROM #Plan p LEFT JOIN #Plan t ON t.Num=p.NextNum
 WHERE (p.Grade<10 AND (t.Num IS NULL OR t.Grade<>p.Grade+1 OR t.Num/1000<>p.Num/1000))
 OR (p.Grade>=10 AND p.NextNum<>0) OR p.Src/1000<>p.Num/1000)
 THROW 51000,'Gecersiz upgrade zinciri',1;
DECLARE @bak nvarchar(200)=N'KN_NTT_Upgrade_'+CONVERT(nvarchar(36),NEWID())+N'.bak';
BACKUP DATABASE KN_online TO DISK=@bak WITH COPY_ONLY,CHECKSUM;
RESTORE VERIFYONLY FROM DISK=@bak WITH CHECKSUM;
PRINT @bak;
GO
BEGIN TRAN;
IF OBJECT_ID('dbo.MYKO_NTT_ANVIL','U') IS NULL
 CREATE TABLE dbo.MYKO_NTT_ANVIL(Num int PRIMARY KEY,NextNum int NOT NULL,Grade int NOT NULL);
GO
IF EXISTS(SELECT 1 FROM dbo.MYKO_NTT_ANVIL WITH(TABLOCKX,HOLDLOCK))
 THROW 51000,'Upgrade zaten kurulu. Tekrar uygulanmadi.',1;
SELECT Num INTO #Owned FROM dbo.MYKO_NTT_1299_LOG_V1
UNION SELECT Num FROM dbo.ITEM WHERE Num=100110000 AND RTRIM(strName)='Hero Sword';
CREATE UNIQUE INDEX owned ON #Owned(Num);
SELECT Num INTO #Live FROM dbo.ITEM WITH(TABLOCKX,HOLDLOCK);
CREATE UNIQUE INDEX liveIds ON #Live(Num);
-- Exclude whole families with an occupied target or an unavailable hand-off.
SELECT DISTINCT p.Num/1000 AS Family INTO #Blocked FROM #Plan p
LEFT JOIN #Owned o ON o.Num=p.Src LEFT JOIN #Live i ON i.Num=p.Src
LEFT JOIN #Live t ON t.Num=p.Num
WHERE o.Num IS NULL OR i.Num IS NULL OR (p.Num<>p.Src AND t.Num IS NOT NULL);
DELETE p FROM #Plan p JOIN #Blocked b ON b.Family=p.Num/1000;
IF NOT EXISTS(SELECT 1 FROM #Plan) THROW 51000,'Uygun V2 kaydi yok',1;
-- Preserve the old names and attributes for rollback.
SELECT i.Num,i.strName,i.ItemType INTO dbo.MYKO_NTT_BEFORE_V3
FROM dbo.ITEM i JOIN #Plan p ON p.Num=i.Num AND p.Src=p.Num;
SELECT i.*,p.Num AS TargetNum INTO #Copies FROM dbo.ITEM i JOIN #Plan p ON i.Num=p.Src AND p.Num<>p.Src;
UPDATE c SET Num=p.Num,strName=p.Title,ItemType=p.Attr,Damage=c.Damage+p.AP,Ac=c.Ac+p.AC
 FROM #Copies c JOIN #Plan p ON p.Num=c.TargetNum;
ALTER TABLE #Copies DROP COLUMN TargetNum;
GO
INSERT dbo.ITEM SELECT * FROM #Copies;
UPDATE i SET ItemType=p.Attr,strName=p.Title FROM dbo.ITEM i JOIN #Plan p ON p.Num=i.Num AND p.Src=p.Num;
INSERT dbo.MYKO_NTT_ANVIL(Num,NextNum,Grade) SELECT Num,NextNum,Grade FROM #Plan;
IF EXISTS(SELECT 1 FROM #Plan p LEFT JOIN dbo.ITEM i ON p.Num=i.Num WHERE i.Num IS NULL OR i.ItemType<>p.Attr)
 THROW 51000,'Dogrulama basarisiz',1;
SELECT i.* INTO dbo.MYKO_NTT_AFTER_V3 FROM dbo.ITEM i JOIN #Plan p ON p.Num=i.Num;
COMMIT;
SELECT COUNT(*) AS Toplam, SUM(CASE WHEN Attr=4 THEN 1 ELSE 0 END) AS [Unique],
 SUM(CASE WHEN Num<>Src THEN 1 ELSE 0 END) AS Yeni FROM #Plan;
PRINT 'NTT UPGRADE TAMAMLANDI';
