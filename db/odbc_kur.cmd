@echo off
REM Sunucularin veritabanini bulmasi icin 32-bit ODBC kaynagi (DSN) olusturur.
REM Bu dosyaya SAG TIKLA -> "Yonetici olarak calistir".
set SRV=%1
if "%SRV%"=="" set SRV=.\SQLEXPRESS
C:\Windows\SysWOW64\odbcconf.exe /a {CONFIGSYSDSN "SQL Server" "DSN=KN_online|Server=%SRV%|Database=KN_online"}
if errorlevel 1 (echo HATA: DSN olusturulamadi. Yonetici olarak calistirdin mi? & pause & exit /b 1)
echo KN_online DSN'i olusturuldu (32-bit, sunucu: %SRV%).
pause
