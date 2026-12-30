@echo off
call "%~dp0BUILD.bat" || exit /b 1
set "ARONDIR=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
pause
