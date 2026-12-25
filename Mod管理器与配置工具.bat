@echo off
setlocal
chcp 65001 >nul
set "SCRIPT=%~dp0installer\KatanaConfigGUI.ps1"
if not exist "%SCRIPT%" (
    echo [FAIL] 未找到图形配置工具脚本 / GUI script not found: "%SCRIPT%"
    pause
    exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -STA -WindowStyle Hidden -File "%SCRIPT%" %*
if errorlevel 1 (
    echo.
    echo [FAIL] 图形配置工具启动失败 ^(错误码 %errorlevel%^)，正在以可见控制台重试以显示详细错误...
    echo [FAIL] GUI failed to start ^(exit code %errorlevel%^). Retrying visibly for diagnostics...
    powershell -NoProfile -ExecutionPolicy Bypass -STA -File "%SCRIPT%" %*
    pause
    exit /b 1
)
exit /b 0
