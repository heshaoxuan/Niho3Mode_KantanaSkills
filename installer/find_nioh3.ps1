#Requires -Version 5.1
<#
.SYNOPSIS
    Auto-locates the Nioh 3 installation directory containing Nioh3.exe.
.DESCRIPTION
    Checks Steam registry paths, parses libraryfolders.vdf (modern & legacy formats),
    and scans common fixed-drive locations. Optionally prompts with a native Windows
    dialog when -PickIfMissing is specified.
    Outputs ONLY the resolved folder path to stdout (exit 0), or writes an error to
    stderr and exits 1.
#>
[CmdletBinding()]
param(
    [switch]$PickIfMissing
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

try {
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [Console]::OutputEncoding = $utf8NoBom
    $OutputEncoding = $utf8NoBom
} catch { }

function Test-Nioh3Directory {
    param([string]$Path)
    if ([string]::IsNullOrWhiteSpace($Path)) { return $null }
    try {
        $clean = $Path.Trim().Trim('"').Replace('/', '\')
        if ([string]::IsNullOrWhiteSpace($clean)) { return $null }
        $full = [System.IO.Path]::GetFullPath($clean).TrimEnd('\')
        if ($full.Length -ge 2 -and $full[1] -eq ':') {
            $full = $full.Substring(0, 1).ToUpperInvariant() + $full.Substring(1)
        }
        $exe = Join-Path $full 'Nioh3.exe'
        if ([System.IO.File]::Exists($exe)) {
            return $full
        }
    } catch {
        return $null
    }
    return $null
}

function Get-SteamInstallPaths {
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    $results = New-Object 'System.Collections.Generic.List[string]'

    $regChecks = @(
        @{ Path = 'HKCU:\Software\Valve\Steam'; Name = 'SteamPath' },
        @{ Path = 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam'; Name = 'InstallPath' },
        @{ Path = 'HKLM:\SOFTWARE\Valve\Steam'; Name = 'InstallPath' }
    )

    foreach ($entry in $regChecks) {
        try {
            if (Test-Path -LiteralPath $entry.Path) {
                $props = Get-ItemProperty -LiteralPath $entry.Path -Name $entry.Name -ErrorAction SilentlyContinue
                if ($null -ne $props) {
                    $val = $props.($entry.Name)
                    if (-not [string]::IsNullOrWhiteSpace($val)) {
                        $norm = [System.IO.Path]::GetFullPath($val.Trim().Replace('/', '\')).TrimEnd('\')
                        if ([System.IO.Directory]::Exists($norm) -and $seen.Add($norm)) {
                            $results.Add($norm)
                        }
                    }
                }
            }
        } catch {
            # Ignore unreadable registry hives and keep searching.
        }
    }

    return ,$results.ToArray()
}

function Get-SteamLibraryFolders {
    param([string]$SteamRoot)

    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    $libs = New-Object 'System.Collections.Generic.List[string]'

    if (-not [string]::IsNullOrWhiteSpace($SteamRoot)) {
        try {
            $normRoot = [System.IO.Path]::GetFullPath($SteamRoot.Replace('/', '\')).TrimEnd('\')
            if ([System.IO.Directory]::Exists($normRoot) -and $seen.Add($normRoot)) {
                $libs.Add($normRoot)
            }
        } catch { }
    }

    $vdfPath = Join-Path $SteamRoot 'steamapps\libraryfolders.vdf'
    if ([System.IO.File]::Exists($vdfPath)) {
        try {
            $lines = [System.IO.File]::ReadAllLines($vdfPath, [System.Text.Encoding]::UTF8)
            foreach ($line in $lines) {
                $rawPath = $null
                # Modern VDF format: "path"    "D:\\SteamLibrary"
                if ($line -match '^\s*"path"\s+"([^"]+)"') {
                    $rawPath = $Matches[1]
                }
                # Legacy VDF format: "1"       "D:\\SteamLibrary"
                elseif ($line -match '^\s*"\d+"\s+"([A-Za-z]:[^"]+|\\\\[^"]+)"') {
                    $rawPath = $Matches[1]
                }

                if (-not [string]::IsNullOrWhiteSpace($rawPath)) {
                    $unescaped = $rawPath.Replace('\\', '\').Replace('/', '\')
                    try {
                        $normLib = [System.IO.Path]::GetFullPath($unescaped).TrimEnd('\')
                        if ([System.IO.Directory]::Exists($normLib) -and $seen.Add($normLib)) {
                            $libs.Add($normLib)
                        }
                    } catch { }
                }
            }
        } catch {
            # Ignore malformed or unreadable libraryfolders.vdf.
        }
    }

    return ,$libs.ToArray()
}

function Find-Nioh3Auto {
    $checked = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
    $folderNames = @('Nioh3', 'Nioh 3')

    # 1. Steam registry + libraryfolders.vdf
    $steamPaths = Get-SteamInstallPaths
    foreach ($steamRoot in $steamPaths) {
        $libraries = Get-SteamLibraryFolders -SteamRoot $steamRoot
        foreach ($lib in $libraries) {
            foreach ($name in $folderNames) {
                $candidate = Join-Path $lib ("steamapps\common\" + $name)
                if ($checked.Add($candidate)) {
                    $found = Test-Nioh3Directory -Path $candidate
                    if ($found) { return $found }
                }
            }
        }
    }

    # 2. Fallback scan across all ready fixed drives (C..Z)
    $drives = @()
    try {
        $drives = [System.IO.DriveInfo]::GetDrives() | Where-Object {
            $_.DriveType -eq [System.IO.DriveType]::Fixed -and $_.IsReady
        } | ForEach-Object { $_.Name.TrimEnd('\') }
    } catch {
        $drives = @('C:', 'D:', 'E:', 'F:', 'G:')
    }

    $relativeCandidates = @(
        'Steam\steamapps\common\Nioh3',
        'SteamLibrary\steamapps\common\Nioh3',
        'Program Files (x86)\Steam\steamapps\common\Nioh3',
        'Program Files\Steam\steamapps\common\Nioh3',
        'Games\Nioh3',
        'Games\Steam\steamapps\common\Nioh3',
        'Games\SteamLibrary\steamapps\common\Nioh3'
    )

    foreach ($drive in $drives) {
        foreach ($rel in $relativeCandidates) {
            $candidate = "$drive\$rel"
            if ($checked.Add($candidate)) {
                $found = Test-Nioh3Directory -Path $candidate
                if ($found) { return $found }
            }
        }
    }

    return $null
}

function Select-Nioh3DirectoryVisual {
    Add-Type -AssemblyName System.Windows.Forms

    $owner = New-Object System.Windows.Forms.Form
    $owner.TopMost = $true
    $owner.StartPosition = [System.Windows.Forms.FormStartPosition]::CenterScreen
    $owner.Size = New-Object System.Drawing.Size(1, 1)
    $owner.Opacity = 0

    try {
        $dlg = New-Object System.Windows.Forms.OpenFileDialog
        $dlg.Title = '请选择《仁王3》游戏目录中的 Nioh3.exe / Select Nioh3.exe in your Nioh 3 folder'
        $dlg.Filter = 'Nioh 3 主程序 (Nioh3.exe)|Nioh3.exe|可执行文件 (*.exe)|*.exe'
        $dlg.FileName = 'Nioh3.exe'
        $dlg.CheckFileExists = $true
        $dlg.Multiselect = $false
        $dlg.RestoreDirectory = $true

        $res = $dlg.ShowDialog($owner)
        if ($res -eq [System.Windows.Forms.DialogResult]::OK) {
            $dir = [System.IO.Path]::GetDirectoryName($dlg.FileName)
            $valid = Test-Nioh3Directory -Path $dir
            if ($valid) {
                return $valid
            }
            [Console]::Error.WriteLine("所选目录未包含 Nioh3.exe / Nioh3.exe was not found in: $dir")
            return $null
        }
    } finally {
        $owner.Dispose()
    }

    return $null
}

try {
    $resolved = Find-Nioh3Auto
    if ($resolved) {
        [Console]::Out.WriteLine($resolved)
        exit 0
    }

    if ($PickIfMissing) {
        $picked = Select-Nioh3DirectoryVisual
        if ($picked) {
            [Console]::Out.WriteLine($picked)
            exit 0
        }
        [Console]::Error.WriteLine('未选择有效的《仁王3》游戏目录 / No valid Nioh 3 directory was selected.')
        exit 1
    }

    [Console]::Error.WriteLine('未能自动检测到《仁王3》(Nioh3.exe) 安装目录 / Could not auto-detect Nioh 3 installation directory.')
    exit 1
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
