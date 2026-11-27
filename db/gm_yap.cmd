@echo off
REM Bir KARAKTERE GM (yonetici) yetkisi verir veya geri alir.
REM ONEMLI: Karakter oyundan CIKMIS olmali, yoksa cikista eski yetki geri yazilir.
set SRV=.\SQLEXPRESS
set /p KAD=Karakter adi: 
set /p KGM=GM yapilsin mi? (e = GM yap / h = normal oyuncu yap): 
set YETKI=1
if /i "%KGM%"=="e" set YETKI=0
sqlcmd -S %SRV% -E -d KN_online -b -Q "SET NOCOUNT ON; UPDATE USERDATA SET Authority=%YETKI% WHERE strUserId='%KAD%'; IF @@ROWCOUNT=0 BEGIN RAISERROR('Bu isimde karakter bulunamadi.',16,1); RETURN; END; PRINT 'Tamam: %KAD% yetkisi = %YETKI% (0 = GM, 1 = normal)';"
if errorlevel 1 (echo HATA: yetki degistirilemedi.)
pause
