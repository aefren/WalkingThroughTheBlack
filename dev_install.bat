@echo off
rem Walking Through the Black - dev install.
rem Builds nothing: copies the already-built plugin into the Steam copy of Kenshi
rem and enables it. Together with dev_uninstall.bat this is the ONLY sanctioned
rem way of touching the game folder (see CLAUDE.md).
setlocal
title Walking Through the Black - dev install

rem --- Kenshi lives under Program Files, so writing into mods\ and data\ needs
rem --- administrator rights. Re-launch elevated if we are not.
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting administrator permission...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\dev-install.ps1"

echo.
echo Press any key to close this window . . .
pause >nul
