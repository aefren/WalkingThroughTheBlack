@echo off
rem Walking Through the Black - installer.
rem
rem No logic here on purpose: this file only raises the privileges Kenshi's
rem folder needs (it lives under Program Files) and hands over to PowerShell.
setlocal
title Walking Through the Black - Installer

rem --- Re-launch as administrator if we are not elevated. ---
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting administrator permission...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0installer\install.ps1"

echo.
echo Press any key to close this window . . .
pause >nul
