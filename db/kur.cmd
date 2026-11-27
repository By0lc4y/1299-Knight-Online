@echo off
REM KN_online veritabanini kurar. SQL Server 2017 Express + sqlcmd gerekir.
REM Kullanim: kur.cmd  (varsayilan instance .\SQLEXPRESS)  veya  kur.cmd localhost
set SRV=%1
if "%SRV%"=="" set SRV=.\SQLEXPRESS
for %%F in (01_veritabani_ve_kullanici.sql 02_tablolar.sql 03_veriler.sql 04_view_ve_prosedurler.sql) do (
  echo === %%F ===
  sqlcmd -S %SRV% -E -b -f 65001 -i "%~dp0%%F" || (echo HATA: %%F & pause & exit /b 1)
)
echo Tamamlandi. Veritabani: KN_online, kullanici: knight / knight
pause
