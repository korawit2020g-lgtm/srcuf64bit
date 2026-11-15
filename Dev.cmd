@echo off
setlocal
chcp 65001 >nul
where pwsh.exe >nul 2>nul
if errorlevel 1 (
    powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Dev.ps1" %*
) else (
    pwsh.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Dev.ps1" %*
)
set "ranDevExit=%errorlevel%"
if not "%~1"=="" exit /b %ranDevExit%
pause
exit /b %ranDevExit%
