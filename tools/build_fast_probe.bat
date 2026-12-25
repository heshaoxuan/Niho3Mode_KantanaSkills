@echo off
setlocal EnableExtensions DisableDelayedExpansion

where cl.exe >nul 2>&1
if not errorlevel 1 goto :compile

set "vcvars="
set "vswhere="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vswhere if exist "%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe" set "vswhere=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined vswhere for %%I in (vswhere.exe) do set "vswhere=%%~$PATH:I"
if defined vswhere call :query_vswhere "%vswhere%"
if defined vcvars goto :init

if not defined vcvars if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined vcvars if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not defined vcvars if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not defined vcvars if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined vcvars if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined vcvars goto :missing

:init
call "%vcvars%"
if errorlevel 1 exit /b %errorlevel%

:compile
cl.exe /nologo /O2 /EHsc /std:c++17 /MT /W3 "%~dp0..\src\fast_probe.cpp" /Fe:"%~dp0fast_probe.exe" /Fo:"%~dp0fast_probe.obj" user32.lib
set "result=%errorlevel%"
if exist "%~dp0fast_probe.obj" del /q "%~dp0fast_probe.obj"
exit /b %result%

:query_vswhere
pushd "%~dp1" >nul 2>&1
if errorlevel 1 exit /b 0
for /f "usebackq delims=" %%I in (`%~nx1 -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    if exist "%%~I\VC\Auxiliary\Build\vcvars64.bat" set "vcvars=%%~I\VC\Auxiliary\Build\vcvars64.bat"
)
popd
exit /b 0

:missing
echo Unable to locate vcvars64.bat for MSVC x64. 1>&2
exit /b 1
