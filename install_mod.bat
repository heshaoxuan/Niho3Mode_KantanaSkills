@echo off
setlocal EnableExtensions DisableDelayedExpansion
chcp 65001 >nul
set "GAME_DIR="
set "HAVE_DIR="
set "NO_PAUSE="
set "OVERWRITE_INI="
set "BAD_ARGS="
set "RESULT=1"

:parse
if "%~1"=="" goto :ready
set "ARG=%~1"
if /I "%ARG%"=="--no-pause" (
    set "NO_PAUSE=1"
) else if /I "%ARG%"=="--overwrite-ini" (
    set "OVERWRITE_INI=1"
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
    echo [FAIL] 用法 / Usage: %~nx0 [--no-pause] [--overwrite-ini] ["game directory"]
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

rem Release ZIP layout (mod_files\) takes priority; fall back to developer build layout (dist\).
set "DIST="
if exist "%~dp0mod_files\dinput8.dll" (
    set "DIST=%~dp0mod_files"
) else if exist "%~dp0dist\dinput8.dll" (
    set "DIST=%~dp0dist"
) else (
    goto :missing
)

set "INI=%PLUGINS%\KatanaCustomSkills.ini"
set "COPY_INI=1"
if exist "%INI%" if not defined OVERWRITE_INI set "COPY_INI="
if not exist "%DIST%\dinput8.dll" goto :missing
if not exist "%DIST%\plugins\KatanaCustomSkills.dll" goto :missing
if defined COPY_INI if not exist "%DIST%\plugins\KatanaCustomSkills.ini" goto :missing

rem Resolve ownership and any backup conflict before changing the game directory.
set "THIRD_PARTY="
set "UPDATE_PROXY="
if not exist "%PROXY%" goto :prepare
findstr /M /C:"NIOH3_KATANA_DINPUT8_PROXY_V1" "%PROXY%" >nul
if errorlevel 2 (
    echo [FAIL] 无法读取 "%PROXY%"，已取消安装 / Cannot inspect "%PROXY%". Installation cancelled.
    goto :finish
)
if not errorlevel 1 (
    set "UPDATE_PROXY=1"
    goto :prepare
)
if exist "%BACKUP%" (
    echo [FAIL] 检测到未知第三方 dinput8.dll 且已存在备份 "%BACKUP%"，为保护文件已取消安装。
    echo [FAIL] Unrecognized dinput8.dll and an existing backup at "%BACKUP%". Both files were left untouched.
    goto :finish
)
set "THIRD_PARTY=1"

:prepare
for %%F in (KatanaCustomSkills.dll KatanaCustomSkills.ini) do (
    if exist "%PLUGINS%\%%F\" (
        echo [FAIL] 目录占用了文件路径 "%PLUGINS%\%%F" / A directory occupies the file path "%PLUGINS%\%%F".
        goto :finish
    )
)
if not exist "%PLUGINS%\" (
    mkdir "%PLUGINS%"
    if not exist "%PLUGINS%\" (
        echo [FAIL] 无法创建目录 "%PLUGINS%" / Cannot create "%PLUGINS%".
        goto :finish
    )
)

rem Stage the proxy only when dinput8.dll needs to be installed or changed.
set "SKIP_PROXY="
set "STAGED="
if defined UPDATE_PROXY (
    fc /b "%DIST%\dinput8.dll" "%PROXY%" >nul 2>nul
    if not errorlevel 1 set "SKIP_PROXY=1"
)
if defined SKIP_PROXY goto :install_plugin
set "STAGED=%PROXY%.katana-%RANDOM%-%RANDOM%.tmp"
if exist "%STAGED%" (
    echo [FAIL] 临时文件冲突 "%STAGED%"，请重试 / File already exists at "%STAGED%". Please retry.
    goto :finish
)
set "STEP=Stage dinput8.dll"
copy /Y /B "%DIST%\dinput8.dll" "%STAGED%" >nul
if errorlevel 1 goto :failed

:install_plugin
set "STEP=Install KatanaCustomSkills.dll"
if exist "%PLUGINS%\KatanaCustomSkills.dll.old" del /Q "%PLUGINS%\KatanaCustomSkills.dll.old" >nul 2>nul
copy /Y /B "%DIST%\plugins\KatanaCustomSkills.dll" "%PLUGINS%\KatanaCustomSkills.dll" >nul 2>nul
if errorlevel 1 (
    if exist "%PLUGINS%\KatanaCustomSkills.dll" (
        if exist "%PLUGINS%\KatanaCustomSkills.dll.old" (
            ren "%PLUGINS%\KatanaCustomSkills.dll.old" "KatanaCustomSkills.dll.old.%RANDOM%" >nul 2>nul
        )
        ren "%PLUGINS%\KatanaCustomSkills.dll" "KatanaCustomSkills.dll.old" >nul 2>nul
        if errorlevel 1 goto :failed
        copy /Y /B "%DIST%\plugins\KatanaCustomSkills.dll" "%PLUGINS%\KatanaCustomSkills.dll" >nul
        if errorlevel 1 goto :failed
        echo [OK] 已替换运行中的 KatanaCustomSkills.dll（请重启游戏生效） / Replaced running KatanaCustomSkills.dll ^(restart Nioh3 to load^).
    ) else (
        goto :failed
    )
) else (
    echo [OK] 已安装 KatanaCustomSkills.dll / Installed KatanaCustomSkills.dll.
)

if defined COPY_INI (
    set "STEP=Install KatanaCustomSkills.ini"
    copy /Y /B "%DIST%\plugins\KatanaCustomSkills.ini" "%INI%" >nul
    if errorlevel 1 goto :failed
    echo [OK] 已安装默认配置文件 KatanaCustomSkills.ini / Installed KatanaCustomSkills.ini.
) else (
    echo [OK] 已保留您现有的 KatanaCustomSkills.ini（如需覆盖请加 --overwrite-ini） / Preserved existing KatanaCustomSkills.ini.
)

rem REN fails if another backup appeared after the preflight check.
if defined THIRD_PARTY (
    set "STEP=Back up third-party dinput8.dll"
    ren "%PROXY%" "dinput8.dll.thirdparty.bak"
    if errorlevel 1 goto :failed
    echo [OK] 已将原第三方 dinput8.dll 备份至 "%BACKUP%" / Backed up previous loader to "%BACKUP%".
)

if defined SKIP_PROXY (
    echo [OK] dinput8.dll 已是最新版本 / dinput8.dll is already up to date.
    goto :install_done
)
set "STEP=Install dinput8.dll"
if not defined UPDATE_PROXY goto :install_new_proxy
findstr /M /C:"NIOH3_KATANA_DINPUT8_PROXY_V1" "%PROXY%" >nul
if errorlevel 1 goto :failed
if exist "%PROXY%.old" del /Q "%PROXY%.old" >nul 2>nul
move /Y "%STAGED%" "%PROXY%" >nul 2>nul
if not errorlevel 1 goto :install_done
if exist "%PROXY%.old" ren "%PROXY%.old" "dinput8.dll.old.%RANDOM%" >nul 2>nul
ren "%PROXY%" "dinput8.dll.old" >nul 2>nul
if errorlevel 1 goto :failed
ren "%STAGED%" "dinput8.dll" >nul 2>nul
if errorlevel 1 (
    ren "%PROXY%.old" "dinput8.dll" >nul 2>nul
    goto :failed
)
echo [OK] 已替换运行中的 dinput8.dll（请重启游戏生效） / Replaced running dinput8.dll ^(restart Nioh3 to load^).
goto :install_done

:install_new_proxy
ren "%STAGED%" "dinput8.dll"
if errorlevel 1 goto :rollback

:install_done
echo [OK] 安装完成！已将 dinput8.dll 与 KatanaCustomSkills 安装至 "%GAME_DIR%"。
echo [OK] Installed dinput8.dll and KatanaCustomSkills in "%GAME_DIR%".
set "RESULT=0"
goto :finish

:rollback
if not defined THIRD_PARTY goto :failed
ren "%BACKUP%" "dinput8.dll"
if errorlevel 1 (
    echo [FAIL] 无法自动还原原 dinput8.dll，备份文件位于 "%BACKUP%" / Could not restore previous loader. Backup is at "%BACKUP%".
) else (
    echo [OK] 已还原原有的 dinput8.dll / Restored the previous loader.
)

:failed
echo [FAIL] 步骤 "%STEP%" 失败，请先关闭《仁王3》并检查目录写入权限 / %STEP% failed. Close Nioh3 and check folder permissions.
if defined STAGED if exist "%STAGED%" del /Q "%STAGED%"
goto :finish

:missing
echo [FAIL] 未找到 Mod 核心文件（mod_files\ 或 dist\）。若是开发源码请先运行 plugin\build_plugin.bat。
echo [FAIL] Missing Mod payload files in mod_files\ or dist\. Run plugin\build_plugin.bat first if building from source.

:finish
if not defined NO_PAUSE pause
exit /b %RESULT%
