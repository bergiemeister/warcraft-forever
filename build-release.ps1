param(
    [string]$Version = "0.7.2",
    [string]$ReleaseRoot,
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not $ReleaseRoot) {
    $ReleaseRoot = Join-Path $here "release"
}
$ReleaseRoot = [System.IO.Path]::GetFullPath($ReleaseRoot)
New-Item -ItemType Directory -Path $ReleaseRoot -Force | Out-Null

if (-not $SkipBuild) {
    Write-Host "[1/4] Building self-contained BYOA Setup installer..."
    & (Join-Path $here "build.ps1") -Gui -Version $Version
    if ($LASTEXITCODE -ne 0) {
        throw "build.ps1 -Gui failed with exit code $LASTEXITCODE"
    }
} else {
    Write-Host "[1/4] Skipping compile (-SkipBuild); using existing Setup binary in build\..."
}

$buildDir = Join-Path $here "build"
$setupExeName = "Warcraft-Orc-and-Humans-Forever-Setup-v$Version.exe"
$setupExe = Join-Path $buildDir $setupExeName
if (-not (Test-Path -LiteralPath $setupExe)) {
    throw "Missing $setupExe. Run .\build.ps1 -Gui -Version `"$Version`" first."
}

$releaseExeName = "Warcraft-Forever-install.exe"
$pkgName = "Warcraft-Forever-install"
$pkgDir = Join-Path $ReleaseRoot $pkgName
$zipPath = Join-Path $ReleaseRoot "$pkgName.zip"

if (Test-Path -LiteralPath $pkgDir) {
    Remove-Item -LiteralPath $pkgDir -Recurse -Force
}
if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
}
New-Item -ItemType Directory -Path $pkgDir -Force | Out-Null

Write-Host "[2/4] Staging GitHub BYOA-only release package ($pkgDir)..."
$requiredDocs = @("README.md", "LICENSE", "THIRD_PARTY_NOTICES.md")
foreach ($doc in $requiredDocs) {
    $docPath = Join-Path $here $doc
    if (-not (Test-Path -LiteralPath $docPath)) {
        throw "Missing required release documentation file: $docPath"
    }
    Copy-Item -LiteralPath $docPath -Destination $pkgDir -Force
}

$releaseExe = Join-Path $pkgDir $releaseExeName
Copy-Item -LiteralPath $setupExe -Destination $releaseExe -Force

Write-Host "[3/4] Verifying embedded asset-free BYOA payload on $releaseExeName..."
$vpProc = Start-Process -FilePath $releaseExe -ArgumentList "--verify-payload" -Wait -NoNewWindow -PassThru
if ($vpProc.ExitCode -ne 0) {
    throw "$releaseExeName payload verification failed ($($vpProc.ExitCode))"
}

# Generate SHA256SUMS.txt for all staged release files (covering Warcraft-Forever-install.exe + docs)
$sumLines = @()
$stagedFiles = Get-ChildItem -LiteralPath $pkgDir -File | Sort-Object Name
foreach ($f in $stagedFiles) {
    $hash = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $sumLines += "$hash  $($f.Name)"
}
Set-Content -LiteralPath (Join-Path $pkgDir "SHA256SUMS.txt") -Value $sumLines -Encoding ASCII

# Strict whitelist & zero-asset / zero-playable-beta check
$allowedFiles = @(
    $releaseExeName,
    "README.md",
    "LICENSE",
    "THIRD_PARTY_NOTICES.md",
    "SHA256SUMS.txt"
)
$allEntries = Get-ChildItem -LiteralPath $pkgDir -Recurse -Force
foreach ($entry in $allEntries) {
    if ($entry.PSIsContainer) {
        throw "ABORTED: Unexpected subdirectory in GitHub release package: $($entry.FullName)"
    }
    if ($allowedFiles -notcontains $entry.Name) {
        throw "ABORTED: Unexpected file in GitHub release package (must contain BYOA installer + docs/checksum only): $($entry.FullName)"
    }
    if ($entry.Name -match '^(DATA|DRIVERS|saves|OriginalInstalls|Beta|Game|WAR\.EXE|SDL2\.dll|Warcraft Orc & Humans Forever\.exe|war-native\.exe)$' -or
        $entry.Extension -match '^\.(WAR|MPQ|SMK|WAV|OGG|VOC|PAL|FLI|FLC|MID|XMI|BIN|CUE|MDI|DIG|OPL|AD|sav|dll)$') {
        throw "ABORTED: Forbidden game asset or playable binary detected in release package: $($entry.FullName)"
    }
}

Write-Host "[4/4] Creating and auditing GitHub release ZIP: $zipPath"
if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
}
$zipInputFiles = @(Get-ChildItem -LiteralPath $pkgDir -File | ForEach-Object { $_.FullName })
Compress-Archive -Path $zipInputFiles -DestinationPath $zipPath -CompressionLevel Optimal -Force

Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
try {
    $zipEntries = @($zip.Entries | ForEach-Object { $_.FullName })
    if ($zipEntries.Count -ne $allowedFiles.Count) {
        throw "ABORTED: ZIP entry count mismatch ($($zipEntries.Count) != $($allowedFiles.Count)): $($zipEntries -join ', ')"
    }
    foreach ($ze in $zipEntries) {
        if ($ze -match '[\\/]' -or $ze -match '\.zip$') {
            throw "ABORTED: Nested path or archive inside release ZIP: $ze"
        }
        if ($allowedFiles -notcontains $ze) {
            throw "ABORTED: Unexpected entry inside release ZIP: $ze"
        }
    }
} finally {
    $zip.Dispose()
}

Write-Host ""
Write-Host "Release package ready (BYOA-only, 0 game assets, 0 playable beta binaries):"
Get-ChildItem -LiteralPath $pkgDir | Select-Object Name, Length | Format-Table -AutoSize
Get-Item -LiteralPath $zipPath | Select-Object Name, Length | Format-Table -AutoSize
