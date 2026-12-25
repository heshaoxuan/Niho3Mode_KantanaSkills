@echo off
setlocal EnableExtensions DisableDelayedExpansion
chcp 65001 >nul
set "GAME_DIR="
set "HAVE_DIR="
set "NO_PAUSE="
set "BAD_ARGS="
set "RESULT=1"

:parse
if "%~1"=="" goto :ready
set "ARG=%~1"
if /I "%ARG%"=="--no-pause" (
    set "NO_PAUSE=1"
) else if "%ARG:~0,1%"=="-" (
    set "BAD_ARGS=1"
) else if defined HAVE_DIR (
    set "BAD_ARGS=1"
) else (
    set "GAME_DIR=%~f1"
    set "HAVE_DIR=1"
)
shift /1
goto :parse

:ready
if defined BAD_ARGS (
    echo [FAIL] 用法 / Usage: %~nx0 [--no-pause] ["game directory"]
    goto :finish
)

if not defined HAVE_DIR (
    set "FINDER=%~dp0installer\find_nioh3.ps1"
    if not exist "%FINDER%" (
        echo [FAIL] 未找到 Steam 自动检测脚本 / Missing auto-detector script: "%FINDER%"
        goto :finish
    )
    if defined NO_PAUSE (
        for /f "usebackq delims=" %%I in (`powershell -NoProfile -ExecutionPolicy Bypass -File "%FINDER%"`) do (
            if not defined GAME_DIR set "GAME_DIR=%%I"
        )
    ) else (
        echo [INFO] 正在自动检测 Steam《仁王3》安装目录... / Auto-detecting Nioh 3 directory...
        for /f "usebackq delims=" %%I in (`powershell -NoProfile -ExecutionPolicy Bypass -STA -File "%FINDER%" -PickIfMissing`) do (
            if not defined GAME_DIR set "GAME_DIR=%%I"
        )
    )
    if not defined GAME_DIR (
        echo [FAIL] 未找到《仁王3》游戏目录，请手动传入路径或使用图形管理器选择。
        echo [FAIL] Could not locate Nioh 3 directory. Pass the game folder path as an argument.
        goto :finish
    )
    echo [INFO] 已定位游戏目录 / Detected game directory: "%GAME_DIR%"
)

set "PLUGINS=%GAME_DIR%\plugins"
set "PROXY=%GAME_DIR%\dinput8.dll"
set "BACKUP=%PROXY%.thirdparty.bak"
if not exist "%GAME_DIR%\Nioh3.exe" (
    echo [FAIL] 指定目录中未找到 Nioh3.exe / Nioh3.exe was not found in "%GAME_DIR%".
    goto :finish
)
if exist "%PROXY%\" (
    echo [FAIL] 目标路径 "%PROXY%" 是一个文件夹而非文件 / Expected a file at "%PROXY%" but found a directory.
    goto :finish
)

rem Ignore unrelated plugins and keep the plugins directory itself.
set "REMOVE_FAILED="
for %%F in (KatanaCustomSkills.dll KatanaCustomSkills.dll.old KatanaCustomSkills.ini KatanaCustomSkills.log dinput8_loader.log) do (
    if exist "%PLUGINS%\%%F\" (
        echo [FAIL] 跳过同名目录 "%PLUGINS%\%%F" / Skipping directory "%PLUGINS%\%%F".
        set "REMOVE_FAILED=1"
    ) else if exist "%PLUGINS%\%%F" (
        del /Q "%PLUGINS%\%%F"
        if exist "%PLUGINS%\%%F" (
            echo [FAIL] 无法删除 "%PLUGINS%\%%F"，请先关闭《仁王3》再重试 / Cannot remove "%PLUGINS%\%%F". Close Nioh3 and retry.
            set "REMOVE_FAILED=1"
        ) else (
            echo [OK] 已移除 %%F / Removed %%F.
        )
    )
)

if not exist "%PROXY%" goto :restore
findstr /M /C:"NIOH3_KATANA_DINPUT8_PROXY_V1" "%PROXY%" >nul
if errorlevel 2 (
    echo [FAIL] 无法读取 "%PROXY%"，已保留加载器和备份不动 / Cannot inspect "%PROXY%". Left loader and backup untouched.
    goto :finish
)
if errorlevel 1 (
    echo [OK] 检测到非本 Mod 的 dinput8.dll，已予保留 / Kept unrecognized third-party dinput8.dll.
    if exist "%BACKUP%" (
        echo [FAIL] 无法还原 "%BACKUP%"，因目标位置已有其他 dinput8.dll / Cannot restore "%BACKUP%" while another loader exists.
        goto :finish
    )
    goto :done
)

del /Q "%PROXY%"
if exist "%PROXY%" (
    echo [FAIL] 无法删除 "%PROXY%"，请先关闭《仁王3》再重试 / Cannot remove "%PROXY%". Close Nioh3 and retry.
    goto :finish
)
echo [OK] 已移除本 Mod 的 dinput8.dll 代理加载器 / Removed KatanaCustomSkills dinput8.dll proxy.

:restore
if exist "%PROXY%.old" del /Q "%PROXY%.old" >nul 2>nul
if not exist "%BACKUP%" goto :done
if exist "%BACKUP%\" (
    echo [FAIL] 备份路径 "%BACKUP%" 是目录而非文件 / Expected a backup file at "%BACKUP%" but found a directory.
    goto :finish
)
rem REN will not replace a loader that appeared during removal.
ren "%BACKUP%" "dinput8.dll"
if errorlevel 1 (
    echo [FAIL] 无法还原 "%BACKUP%" / Cannot restore "%BACKUP%".
    goto :finish
)
echo [OK] 已还原原有的第三方 dinput8.dll / Restored previous third-party dinput8.dll.

:done
if defined REMOVE_FAILED goto :finish
echo [OK] 卸载还原完成！已从 "%GAME_DIR%" 移除太刀自定义武技插件。
echo [OK] KatanaCustomSkills uninstalled from "%GAME_DIR%".
set "RESULT=0"

:finish
if not defined NO_PAUSE pause
exit /b %RESULT%
