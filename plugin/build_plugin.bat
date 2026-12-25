@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=%~dp0.."

rem 1. Check if MSVC x64 tools (cl.exe + ml64.exe) are already active on PATH
where cl.exe >nul 2>&1
if errorlevel 1 goto :find_vcvars
where ml64.exe >nul 2>&1
if errorlevel 1 goto :find_vcvars
echo [OK] MSVC x64 toolchain already active on PATH.
goto :toolchain_ready

:find_vcvars
set "VCVARS="

rem 2. Try locating Visual Studio / Build Tools via vswhere.exe
set "VSWHERE="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSWHERE if exist "%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSWHERE for %%I in (vswhere.exe) do set "VSWHERE=%%~$PATH:I"
if defined VSWHERE call :query_vswhere "%VSWHERE%"
if defined VCVARS goto :init_vcvars

rem 3. Fallback to standard VS 2022 paths, then legacy local path as last resort
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "D:\VS2022\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=D:\VS2022\VC\Auxiliary\Build\vcvars64.bat"

if not defined VCVARS (
    echo [FAIL] Could not locate MSVC x64 toolchain ^(vcvars64.bat^).
    echo        Install Visual Studio 2022 or Build Tools with C++ x64 build tools,
    echo        or run this script from an x64 Native Tools Command Prompt.
    exit /b 1
)

:init_vcvars
echo [INFO] Initializing MSVC x64 toolchain from "%VCVARS%"...
call "%VCVARS%"
if errorlevel 1 (
    echo [FAIL] Could not initialize the MSVC x64 toolchain from "%VCVARS%".
    exit /b 1
)

where cl.exe >nul 2>&1
if errorlevel 1 (
    echo [FAIL] cl.exe was not found on PATH after initializing "%VCVARS%".
    exit /b 1
)
where ml64.exe >nul 2>&1
if errorlevel 1 (
    echo [FAIL] ml64.exe was not found on PATH after initializing "%VCVARS%".
    exit /b 1
)
echo [OK] MSVC x64 toolchain initialized.

:toolchain_ready
pushd "%ROOT%"
if errorlevel 1 (
    echo [FAIL] Cannot enter "%ROOT%".
    exit /b 1
)
echo [OK] Project root is "%CD%".

for %%D in ("dist" "dist\plugins" "dist\obj") do (
    if not exist "%%~D\" (
        set "STEP=Create %%~D"
        mkdir "%%~D"
        if errorlevel 1 goto :failed
    )
    echo [OK] Directory %%~D is ready.
)

set "STEP=Assemble dinput8_stubs.asm"
ml64 /nologo /c /Fo"dist\obj\dinput8_stubs.obj" "plugin\loader\dinput8_stubs.asm"
if errorlevel 1 goto :failed
echo [OK] Assembled dinput8_stubs.obj.

set "STEP=Build dinput8.dll"
cl /nologo /std:c++17 /O2 /W3 /EHsc /MT /LD /Fo"dist\obj\\" /Fe"dist\dinput8.dll" "plugin\loader\dinput8_proxy.cpp" "dist\obj\dinput8_stubs.obj" /link /DEF:"plugin\loader\dinput8.def" /OUT:"dist\dinput8.dll" /IMPLIB:"dist\obj\dinput8.lib" /PDB:"dist\obj\dinput8.pdb" kernel32.lib
if errorlevel 1 goto :failed
echo [OK] Built dist\dinput8.dll.

set "STEP=Build KatanaCustomSkills.dll"
cl /nologo /std:c++17 /O2 /W3 /EHsc /MT /LD /Fo"dist\obj\\" /Fe"dist\plugins\KatanaCustomSkills.dll" "plugin\katana_mod\katana_mod.cpp" /link /DEF:"plugin\katana_mod\KatanaCustomSkills.def" /OUT:"dist\plugins\KatanaCustomSkills.dll" /IMPLIB:"dist\obj\KatanaCustomSkills.lib" /PDB:"dist\obj\KatanaCustomSkills.pdb" kernel32.lib user32.lib
if errorlevel 1 goto :failed
echo [OK] Built dist\plugins\KatanaCustomSkills.dll.

set "STEP=Copy KatanaCustomSkills.ini"
copy /Y /B "plugin\KatanaCustomSkills.ini" "dist\plugins\KatanaCustomSkills.ini" >nul
if errorlevel 1 goto :failed
echo [OK] Copied dist\plugins\KatanaCustomSkills.ini.

set "STEP=Build test_plugin_core.exe"
cl /nologo /std:c++17 /O2 /W3 /EHsc /MT /Fo"dist\obj\\" /Fe"dist\test_plugin_core.exe" "plugin\tests\test_plugin_core.cpp" kernel32.lib
if errorlevel 1 goto :failed
echo [OK] Built dist\test_plugin_core.exe.
popd
exit /b 0

:query_vswhere
pushd "%~dp1" >nul 2>&1
if errorlevel 1 exit /b 0
for /f "usebackq delims=" %%I in (`%~nx1 -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    if exist "%%~I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%~I\VC\Auxiliary\Build\vcvars64.bat"
)
popd
exit /b 0

:failed
echo [FAIL] %STEP% failed.
popd
exit /b 1
