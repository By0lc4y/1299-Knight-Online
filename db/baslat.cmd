@echo off
REM Sunuculari dogru sirayla baslatir. Bu dosya sunucu klasorunde durmali.
cd /d "%~dp0"
start "VersionManager" VersionManager.exe
timeout /t 5 >nul
start "Aujard" Aujard.exe
timeout /t 5 >nul
start "AIServer" AIServer.exe
echo AIServer haritalari yukluyor, 60 saniye bekleniyor...
timeout /t 60 >nul
start "Ebenezer" Ebenezer.exe
timeout /t 10 >nul
start "ItemManager" ItemManager.exe
echo Hepsi baslatildi. Pencerelerde kirmizi hata var mi kontrol et.
pause
