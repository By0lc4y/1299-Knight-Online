@echo off
REM Yeni oyun hesabi acar. Sadece harf ve rakam kullan.
REM Kullanici adi 6-20 karakter, sifre en fazla 12 karakter.
set SRV=.\SQLEXPRESS
set /p KID=Kullanici adi (6-20 harf/rakam): 
set /p KSIFRE=Sifre (en fazla 12 harf/rakam): 
set /p KGM=GM (yonetici) yetkisi olsun mu? (e/h): 
set YETKI=1
if /i "%KGM%"=="e" set YETKI=0
sqlcmd -S %SRV% -E -d KN_online -b -Q "SET NOCOUNT ON; IF LEN('%KID%') < 6 OR LEN('%KID%') > 20 OR LEN('%KSIFRE%') < 1 OR LEN('%KSIFRE%') > 12 BEGIN RAISERROR('Kullanici adi 6-20, sifre 1-12 karakter olmali.',16,1); RETURN; END; IF EXISTS (SELECT 1 FROM TB_USER WHERE strAccountID='%KID%') BEGIN RAISERROR('Bu kullanici adi zaten var.',16,1); RETURN; END; INSERT INTO TB_USER (strAccountID, strPasswd, strSocNo, strEmail, strAuthority, PremiumExpire) VALUES ('%KID%', '%KSIFRE%', '', '', %YETKI%, DATEADD(year,10,GETDATE())); PRINT 'Hesap acildi: %KID%';"
if errorlevel 1 (echo HATA: hesap acilamadi.) 
pause
