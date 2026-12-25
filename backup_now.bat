@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\backup_saves.ps1" -Action Backup
set "result=%errorlevel%"
pause
exit /b %result%
