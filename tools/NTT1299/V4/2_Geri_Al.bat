@echo off
cd /d "%~dp0" || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" -Undo
if errorlevel 1 echo Kurulum durdu. Yukaridaki mesaji kontrol edin.
pause
