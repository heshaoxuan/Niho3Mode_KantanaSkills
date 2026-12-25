@echo off
setlocal EnableExtensions DisableDelayedExpansion

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

set "VERSION=%~1"
if not defined VERSION set "VERSION=v1.0.0"

echo [INFO] Packaging Nioh 3 Katana Custom Skills release (%VERSION%)...

if not exist "%ROOT%\dist\dinput8.dll" goto :auto_build
if not exist "%ROOT%\dist\plugins\KatanaCustomSkills.dll" goto :auto_build
goto :binaries_ready

:auto_build
echo [INFO] Built plugin binaries missing under dist\ -- running plugin\build_plugin.bat...
call "%ROOT%\plugin\build_plugin.bat"
if errorlevel 1 (
    echo [FAIL] Automatic plugin build failed. Cannot package release.
    exit /b 1
)

:binaries_ready
set "NIOH3_PKG_ROOT=%ROOT%"
set "NIOH3_PKG_VER=%VERSION%"

powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command ^
    "$ErrorActionPreference = 'Stop';" ^
    "$root = $env:NIOH3_PKG_ROOT;" ^
    "$ver  = $env:NIOH3_PKG_VER;" ^
    "if ($ver -match '[\\/:*?\x22<>|]' -or $ver -match '\.\.') { throw ('Invalid version string: ' + $ver) };" ^
    "$guiBat     = 'Mod' + (-join [char[]]@(0x7BA1,0x7406,0x5668,0x4E0E,0x914D,0x7F6E,0x5DE5,0x5177)) + '.bat';" ^
    "$installBat = (-join [char[]]@(0x4E00,0x952E,0x5B89,0x88C5)) + '.bat';" ^
    "$uninstBat  = (-join [char[]]@(0x4E00,0x952E,0x5378,0x8F7D,0x8FD8,0x539F)) + '.bat';" ^
    "$backupBat  = (-join [char[]]@(0x4E00,0x952E,0x5907,0x4EFD,0x5B58,0x6863)) + '.bat';" ^
    "$usageTxt   = (-join [char[]]@(0x4F7F,0x7528,0x8BF4,0x660E)) + '.txt';" ^
    "$files = @(" ^
    "    @{ Src = $guiBat;                              Dst = $guiBat }," ^
    "    @{ Src = 'install_mod.bat';                    Dst = $installBat }," ^
    "    @{ Src = 'uninstall_mod.bat';                  Dst = $uninstBat }," ^
    "    @{ Src = 'backup_now.bat';                     Dst = $backupBat }," ^
    "    @{ Src = 'docs\USAGE_RELEASE.txt';             Dst = $usageTxt }," ^
    "    @{ Src = 'LICENSE';                            Dst = 'LICENSE' }," ^
    "    @{ Src = 'installer\find_nioh3.ps1';           Dst = 'installer\find_nioh3.ps1' }," ^
    "    @{ Src = 'installer\KatanaConfigGUI.ps1';      Dst = 'installer\KatanaConfigGUI.ps1' }," ^
    "    @{ Src = 'tools\backup_saves.ps1';             Dst = 'tools\backup_saves.ps1' }," ^
    "    @{ Src = 'dist\dinput8.dll';                   Dst = 'mod_files\dinput8.dll' }," ^
    "    @{ Src = 'dist\plugins\KatanaCustomSkills.dll';Dst = 'mod_files\plugins\KatanaCustomSkills.dll' }," ^
    "    @{ Src = 'plugin\KatanaCustomSkills.ini';      Dst = 'mod_files\plugins\KatanaCustomSkills.ini' }" ^
    ");" ^
    "$missing = @();" ^
    "foreach ($f in $files) {" ^
    "    $srcPath = Join-Path $root $f.Src;" ^
    "    if (-not (Test-Path -LiteralPath $srcPath -PathType Leaf)) { $missing += $f.Src }" ^
    "};" ^
    "if ($missing.Count -gt 0) {" ^
    "    [Console]::Error.WriteLine('[FAIL] Missing required source file(s) for release packaging:');" ^
    "    foreach ($m in $missing) { [Console]::Error.WriteLine('  - ' + $m) };" ^
    "    exit 1" ^
    "};" ^
    "$outDir     = Join-Path $root 'release_out';" ^
    "$pkgName    = 'Nioh3_Katana_Skills_' + $ver;" ^
    "$stagingDir = Join-Path (Join-Path $outDir 'staging') $pkgName;" ^
    "$zipName    = $pkgName + '.zip';" ^
    "$zipPath    = Join-Path $outDir $zipName;" ^
    "$sumsPath   = Join-Path $outDir 'SHA256SUMS.txt';" ^
    "if (Test-Path -LiteralPath $stagingDir) { Remove-Item -LiteralPath $stagingDir -Recurse -Force };" ^
    "if (Test-Path -LiteralPath $zipPath)    { Remove-Item -LiteralPath $zipPath -Force };" ^
    "[void](New-Item -ItemType Directory -Path $stagingDir -Force);" ^
    "foreach ($f in $files) {" ^
    "    $srcPath = Join-Path $root $f.Src;" ^
    "    $dstPath = Join-Path $stagingDir $f.Dst;" ^
    "    $dstDir  = Split-Path -Parent $dstPath;" ^
    "    if (-not (Test-Path -LiteralPath $dstDir)) { [void](New-Item -ItemType Directory -Path $dstDir -Force) };" ^
    "    Copy-Item -LiteralPath $srcPath -Destination $dstPath -Force" ^
    "};" ^
    "Push-Location -LiteralPath $stagingDir;" ^
    "try {" ^
    "    Compress-Archive -Path '*' -DestinationPath $zipPath -Force" ^
    "} finally {" ^
    "    Pop-Location" ^
    "};" ^
    "$hash = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant();" ^
    "$utf8NoBom = New-Object System.Text.UTF8Encoding($false);" ^
    "[System.IO.File]::WriteAllText($sumsPath, ($hash + '  ' + $zipName + [Environment]::NewLine), $utf8NoBom);" ^
    "$size = (Get-Item -LiteralPath $zipPath).Length;" ^
    "Write-Output ('[OK] Staging directory: ' + $stagingDir);" ^
    "Write-Output ('[OK] Release archive:   ' + $zipPath + ' (' + $size + ' bytes)');" ^
    "Write-Output ('[OK] SHA-256 checksum:  ' + $hash + '  ' + $zipName);" ^
    "Write-Output ('[OK] Checksums file:    ' + $sumsPath);"

if errorlevel 1 (
    echo [FAIL] Release packaging failed.
    exit /b 1
)

exit /b 0
