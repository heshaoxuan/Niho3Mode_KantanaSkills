# Windows PowerShell 5.1. Close the game before backing up or restoring.
[CmdletBinding()]
param(
    [ValidateSet('Backup', 'List', 'Restore')]
    [string]$Action = 'Backup',
    [string]$SaveRoot,
    [string]$BackupRoot,
    [string]$BackupName,
    [switch]$Latest
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$utf8 = [Text.UTF8Encoding]::new($false, $true)

function Get-NiohSaveRoot {
    $documents = [Environment]::GetFolderPath('MyDocuments')
    $candidates = @(
        if ($documents) { Join-Path $documents 'KoeiTecmo\Nioh3\Savedata' }
        if ($env:USERPROFILE) {
            Join-Path $env:USERPROFILE 'Documents\KoeiTecmo\Nioh3\Savedata'
            Join-Path $env:USERPROFILE 'Documents\KoeiTecmo\NIOH3\Savedata'
        }
        if ($env:LOCALAPPDATA) { Join-Path $env:LOCALAPPDATA 'KoeiTecmo\Nioh3\Savedata' }
    )
    foreach ($candidate in $candidates) {
        if ([IO.Directory]::Exists($candidate)) { return $candidate }
    }
    throw 'Savedata was not found. Specify -SaveRoot explicitly.'
}

function Get-NiohDirectoryPath([string]$Path) {
    $full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path)
    return [IO.Path]::GetFullPath($full).TrimEnd('\') + '\'
}

function Get-NiohSaveFiles([string]$Directory) {
    # Do not traverse junctions or links when reading or overwriting saves.
    foreach ($item in (Get-ChildItem -LiteralPath $Directory -Force)) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Linked save path is unsafe: $($item.FullName)"
        }
        if ($item.PSIsContainer) { Get-NiohSaveFiles $item.FullName }
        else { $item }
    }
}

function New-NiohBackup([string]$Kind) {
    [void][IO.Directory]::CreateDirectory($BackupRoot)
    $stamp = [DateTime]::UtcNow.ToString('yyyyMMdd_HHmmss_fffffff', [cultureinfo]::InvariantCulture)
    $name = $stamp + '_nioh3_save.zip'
    $manifest = $BackupRoot + $stamp + '_manifest.json'
    $temp = $BackupRoot + [guid]::NewGuid().ToString('N')
    try {
        $zip = [IO.Compression.ZipFile]::Open($temp, 'Create', [Text.Encoding]::UTF8)
        try {
            $files = @(foreach ($file in (Get-NiohSaveFiles $SaveRoot)) {
                $relative = $file.FullName.Substring($SaveRoot.Length).Replace('\', '/')
                # Keep the same read handle locked against writes for hashing and compression.
                $source = [IO.File]::OpenRead($file.FullName)
                try {
                    $hash = (Get-FileHash -InputStream $source -Algorithm SHA256).Hash
                    $source.Position = 0
                    $entry = $zip.CreateEntry($relative)
                    if ($file.LastWriteTime.Year -ge 1980 -and $file.LastWriteTime.Year -le 2107) {
                        $entry.LastWriteTime = $file.LastWriteTime
                    }
                    $output = $entry.Open()
                    try { $source.CopyTo($output) } finally { $output.Dispose() }
                    [ordered]@{ path = $relative; size = $source.Length; sha256 = $hash }
                } finally { $source.Dispose() }
            })
        } finally { $zip.Dispose() }
        $data = [ordered]@{timestamp = $stamp; archive = $name; kind = $Kind; files = $files}
        [System.IO.File]::WriteAllText($temp + '.json', ($data | ConvertTo-Json -Depth 5),
            (New-Object System.Text.UTF8Encoding($false)))
        [IO.File]::Move($temp, $BackupRoot + $name)
        [IO.File]::Move($temp + '.json', $manifest)
        Write-Output "Created $Kind ($($files.Count) files): $BackupRoot$name"
    } finally {
        [IO.File]::Delete($temp)
        [IO.File]::Delete($temp + '.json')
    }
}

function Get-NiohBackupStamps {
    if (![IO.Directory]::Exists($BackupRoot)) { return }
    Get-ChildItem -LiteralPath $BackupRoot -File -Filter '*_nioh3_save.zip' |
        Sort-Object Name -Descending | ForEach-Object {
            if ($_.Name -match '^(\d{8}_\d{6}_\d{7})_nioh3_save\.zip$') { $Matches[1] }
        }
}

function Read-NiohManifest([string]$Stamp) {
    $path = $BackupRoot + $Stamp + '_manifest.json'
    $data = [IO.File]::ReadAllText($path, $utf8) | ConvertFrom-Json
    if ($data.timestamp -ne $Stamp -or $data.archive -ne ($Stamp + '_nioh3_save.zip') -or
        $data.files -isnot [array]) { throw "Invalid manifest: $path" }
    return $data
}

function Restore-NiohBackup([string]$Stamp) {
    $data = Read-NiohManifest $Stamp
    $zip = [IO.Compression.ZipFile]::Open($BackupRoot + $data.archive, 'Read', $utf8)
    try {
        # Reject corrupt payloads and unsafe names before touching the destination.
        if ($zip.Entries.Count -ne $data.files.Count) { throw 'ZIP/manifest file count mismatch.' }
        $seen = @{}
        foreach ($record in $data.files) {
            $path = $record.path
            if ($path -isnot [string] -or $seen.ContainsKey($path)) {
                throw "Invalid or duplicate path: $path"
            }
            $seen[$path] = $true
            foreach ($part in $path.Split('/')) {
                if (!$part -or $part.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0 -or
                    $part -match '[. ]$|^(CON|PRN|AUX|NUL|COM\d|LPT\d)(\.|$)') {
                    throw "Unsafe path: $path"
                }
            }
            $entry = $zip.GetEntry($path)
            if (!$entry -or $entry.Length -ne $record.size) { throw "Size or path mismatch: $path" }
            $stream = $entry.Open()
            try { $hash = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
            finally { $stream.Dispose() }
            if ($hash -ne $record.sha256) { throw "SHA-256 mismatch in archive: $path" }
        }

        # The choice of -Latest is already fixed. Back up before the first overwrite.
        [void][IO.Directory]::CreateDirectory($SaveRoot)
        New-NiohBackup 'pre-restore'
        foreach ($record in $data.files) {
            $dest = $SaveRoot + $record.path.Replace('/', '\')
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($zip.GetEntry($record.path), $dest, $true)
            if ((Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash -ne $record.sha256) {
                throw "SHA-256 mismatch after restore: $dest"
            }
        }
        Write-Output "Restored $($data.archive) to $SaveRoot ($($data.files.Count) files verified)"
    } finally { $zip.Dispose() }
}

try {
    if (!$BackupRoot) { $BackupRoot = Join-Path $PSScriptRoot '..\backups\saves' }
    $BackupRoot = Get-NiohDirectoryPath $BackupRoot
    if ($Action -eq 'List') {
        Write-Output 'Timestamp (UTC)          Archive                                   Bytes  Files  Kind'
        foreach ($stamp in (Get-NiohBackupStamps)) {
            $data = Read-NiohManifest $stamp
            $size = [IO.FileInfo]::new($BackupRoot + $data.archive).Length
            Write-Output "$stamp  $($data.archive)  $size  $($data.files.Count)  $($data.kind)"
        }
        return
    }

    if (!$SaveRoot) { $SaveRoot = Get-NiohSaveRoot }
    $SaveRoot = Get-NiohDirectoryPath $SaveRoot
    if ($SaveRoot.StartsWith($BackupRoot, [StringComparison]::OrdinalIgnoreCase) -or
        $BackupRoot.StartsWith($SaveRoot, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'SaveRoot and BackupRoot must be separate directories.'
    }
    if ($Action -eq 'Backup') {
        New-NiohBackup 'backup'
    } elseif ($Latest -and !$BackupName) {
        $stamp = Get-NiohBackupStamps | Select-Object -First 1
        if (!$stamp) { throw "No backups found in $BackupRoot" }
        Restore-NiohBackup $stamp
    } elseif (!$Latest -and $BackupName -match '^(\d{8}_\d{6}_\d{7})(?:_nioh3_save(?:\.zip)?)?$') {
        Restore-NiohBackup $Matches[1]
    } else {
        throw 'Restore requires either -Latest or -BackupName <zip filename or timestamp>.'
    }
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
