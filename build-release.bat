@echo off
rem Walking Through the Black - build the distributable release into releases\.
rem No administrator rights needed: this only writes inside the repo.
setlocal
title Walking Through the Black - Build release

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0packaging\build-release.ps1"

echo.
echo Press any key to close this window . . .
pause >nul
