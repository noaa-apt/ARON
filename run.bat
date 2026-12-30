@echo off
call "%~dp0BUILD.bat" || exit /b 1
set "ARONDIR=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0cleanup.ps1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
if "%~1"=="" (
  "%~dp0aronc.exe" "%~dp0examples\hello.aron"
) else (
  "%~dp0aronc.exe" "%~1"
)
pause
