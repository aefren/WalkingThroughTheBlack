@echo off
rem Walking Through the Black - dev uninstall.
rem Removes exactly what dev_install.bat wrote, leaving the game as it came.
setlocal
title Walking Through the Black - dev uninstall

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting administrator permission...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\dev-uninstall.ps1"

echo.
echo Press any key to close this window . . .
pause >nul
