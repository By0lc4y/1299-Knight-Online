@echo off
REM Moradon silahcisi Nauke ve zirhcisi Rospel'in sattiklarini basilabilir (+1) halleriyle degistirir.
REM Sunucular (baslat.cmd) KAPALIYKEN calistirin, sonra sunuculari tekrar baslatin.
set SRV=%1
if "%SRV%"=="" set SRV=.\SQLEXPRESS
sqlcmd -S %SRV% -E -b -i "%~dp005_moradon_upgrade_dukkan.sql"
if errorlevel 1 (echo HATA: degisiklik yapilamadi.) else (echo Tamam. Simdi baslat.cmd ile sunuculari yeniden baslatin.)
pause
