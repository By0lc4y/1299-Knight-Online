@echo off
REM Guard Tower: 5300 Karus'a vurur, 5400 Human'a vurur. Adlarini editorde bulunur yapar.
REM Sunucular (baslat.cmd) KAPALIYKEN calistirin, sonra sunuculari tekrar baslatin.
set SRV=%1
if "%SRV%"=="" set SRV=.\SQLEXPRESS
sqlcmd -S %SRV% -E -b -i "%~dp006_guard_tower.sql"
if errorlevel 1 (echo HATA: degisiklik yapilamadi.) else (echo Tamam. Simdi baslat.cmd ile sunuculari yeniden baslatin.)
pause
