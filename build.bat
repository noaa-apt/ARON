@echo off
pushd "%~dp0"
set "GCC=gcc"
if exist "w64devkit\bin\gcc.exe" (
  set "GCC=%~dp0w64devkit\bin\gcc.exe"
  set "PATH=%~dp0w64devkit\bin;%PATH%"
) else (
  where gcc >nul 2>nul || goto :nogcc
)
"%GCC%" -O2 -s -static aronc.c -o aronc.exe || goto :fail
echo Built aronc.exe
popd
exit /b 0
:nogcc
echo No C compiler found.
echo Download w64devkit from https://github.com/skeeto/w64devkit/releases
echo and unpack it so that this file exists: %~dp0w64devkit\bin\gcc.exe
:fail
popd
pause
exit /b 1
