@echo off
rem Starts install-xbox-driver.ps1, which needs administrator rights. See README.md.
net session >nul 2>&1
if errorlevel 1 (
    echo Right-click this file and choose "Run as administrator".
) else (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-xbox-driver.ps1"
)
pause
