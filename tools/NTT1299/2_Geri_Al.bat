@echo off
setlocal
cd /d "%~dp0" || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Kur.ps1" -Undo
if errorlevel 1 echo Islem tamamlanmadi. Yukaridaki mesaji kontrol edin.
pause
