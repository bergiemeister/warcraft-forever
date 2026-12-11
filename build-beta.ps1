param(
    [string]$Version = "0.7",
    [string]$BetaRoot,
    [string]$AssetsSource,
    [switch]$SkipTests,
    [switch]$ByoaOnly,
    [switch]$NoZip
)

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not $BetaRoot) {
    $BetaRoot = Join-Path $here "..\..\Beta"
}
$BetaRoot = [System.IO.Path]::GetFullPath($BetaRoot)
New-Item -ItemType Directory -Path $BetaRoot -Force | Out-Null

if (-not $SkipTests) {
    Write-Host "[1/4] Running core tests..."
    & (Join-Path $here "build-tests.ps1")
    if ($LASTEXITCODE -ne 0) {
        throw "build-tests.ps1 failed with exit code $LASTEXITCODE"
    }
}

Write-Host "[2/4] Building GUI game binary & BYOA installer..."
& (Join-Path $here "build.ps1") -Gui
if ($LASTEXITCODE -ne 0) {
    throw "build.ps1 -Gui failed with exit code $LASTEXITCODE"
}

$buildDir = Join-Path $here "build"
$gameExe = Join-Path $buildDir "Warcraft Orc & Humans Forever.exe"
$byoaExe = Join-Path $buildDir "Warcraft-BYOA-Installer.exe"
$sdlDll = Join-Path $buildDir "SDL2.dll"
$locDir = Join-Path $buildDir "localization"
$srvDir = Join-Path $buildDir "Server"

if (-not (Test-Path -LiteralPath $gameExe)) { throw "Missing $gameExe" }
if (-not (Test-Path -LiteralPath $byoaExe)) { throw "Missing $byoaExe" }
if (-not (Test-Path -LiteralPath $sdlDll)) { throw "Missing $sdlDll" }

function Copy-CommonRuntimeFiles {
    param([string]$TargetDir)
    New-Item -ItemType Directory -Path $TargetDir -Force | Out-Null
    Copy-Item -LiteralPath $gameExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $byoaExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $sdlDll -Destination $TargetDir -Force

    if (Test-Path -LiteralPath $locDir) {
        $dstLoc = Join-Path $TargetDir "localization"
        New-Item -ItemType Directory -Path $dstLoc -Force | Out-Null
        Copy-Item -Path (Join-Path $locDir "*.json") -Destination $dstLoc -Force
    }
    if (Test-Path -LiteralPath $srvDir) {
        $dstSrv = Join-Path $TargetDir "Server"
        New-Item -ItemType Directory -Path $dstSrv -Force | Out-Null
        Copy-Item -Path (Join-Path $srvDir "*") -Destination $dstSrv -Recurse -Force
        $srvZip = Join-Path $TargetDir "Server.zip"
        if (Test-Path -LiteralPath $srvZip) { Remove-Item -LiteralPath $srvZip -Force }
        Compress-Archive -Path $dstSrv -DestinationPath $srvZip -Force
    }
}

# --- Public BYOA Package (NO copyrighted assets!) ---
$byoaPkgName = "BYOA-Warcraft-Forever-v$Version"
$byoaDir = Join-Path $BetaRoot $byoaPkgName
Write-Host "[3/4] Creating public BYOA package: $byoaDir"
if (Test-Path -LiteralPath $byoaDir) {
    Remove-Item -LiteralPath $byoaDir -Recurse -Force
}
Copy-CommonRuntimeFiles -TargetDir $byoaDir

$batContent = @"
@echo off
cd /d "%~dp0"
"Warcraft-BYOA-Installer.exe"
"@
Set-Content -LiteralPath (Join-Path $byoaDir "Install-Warcraft-Assets.bat") -Value $batContent -Encoding ASCII

$readmeByoa = @"
Warcraft Orc & Humans Forever v$Version - Public BYOA Edition
=============================================================

This public release contains NO copyrighted original Warcraft assets.
To play, you need a legal copy of "Warcraft: Orcs & Humans" (GOG, Battle.net,
or original DOS CD v1.22h).

Quick Start (Windows):
  1. Double-click "Install-Warcraft-Assets.bat" (or "Warcraft-BYOA-Installer.exe").
  2. Choose your detected GOG / Battle.net installation (or enter the path manually).
  3. The installer validates your files, imports DATA\ and DRIVERS\ into this
     folder, and patches DATA\DATA.WAR for the 5-button Multiplayer main menu
     (without modifying your original installation).
  4. Start "Warcraft Orc & Humans Forever.exe".

CLI Options:
  Warcraft-BYOA-Installer.exe --help
  Warcraft-BYOA-Installer.exe --list
  Warcraft-BYOA-Installer.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --dry-run
  Warcraft-BYOA-Installer.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --force

Note:
  Saves and native-settings.cfg are written to "saves\".
"@
Set-Content -LiteralPath (Join-Path $byoaDir "README-BYOA.txt") -Value $readmeByoa -Encoding UTF8

# Strict check: ensure zero copyrighted files leaked into the public BYOA package
$forbidden = Get-ChildItem -LiteralPath $byoaDir -Recurse -Force | Where-Object {
    $_.Name -match '^(DATA|DRIVERS|saves)$' -or $_.Extension -match '^\.(WAR|BIN|CUE|MDI|DIG|OPL|AD|sav)$' -or $_.Name -ieq 'WAR.EXE'
}
if ($forbidden) {
    throw "ABORTED: Forbidden asset detected in public BYOA package: $($forbidden.FullName -join ', ')"
}

if (-not $NoZip) {
    $byoaZip = Join-Path $BetaRoot "$byoaPkgName.zip"
    if (Test-Path -LiteralPath $byoaZip) { Remove-Item -LiteralPath $byoaZip -Force }
    Compress-Archive -Path $byoaDir -DestinationPath $byoaZip -Force
    Write-Host "  Created ZIP: $byoaZip"
}

# --- Standalone Beta Package (Parallel Build) ---
if (-not $ByoaOnly) {
    if (-not $AssetsSource) {
        $candidates = @(
            (Join-Path $here "..\..\OriginalInstalls\GOG Games\Warcraft Orcs & Humans"),
            (Join-Path $here "..\..\OriginalInstalls\Battlenet\Warcraft Orcs & Humans"),
            (Join-Path $here "..\..\coop-anything\local\test-install\game\dos\WARCRAFT")
        )
        foreach ($c in $candidates) {
            if (Test-Path -LiteralPath $c) {
                $AssetsSource = [System.IO.Path]::GetFullPath($c)
                break
            }
        }
    }

    if ($AssetsSource -and (Test-Path -LiteralPath $AssetsSource)) {
        $betaPkgName = "Beta-Test-v$Version"
        $betaDir = Join-Path $BetaRoot $betaPkgName
        Write-Host "[4/4] Creating parallel Standalone Beta: $betaDir"
        if (Test-Path -LiteralPath $betaDir) {
            Remove-Item -LiteralPath $betaDir -Recurse -Force
        }
        Copy-CommonRuntimeFiles -TargetDir $betaDir
        & $byoaExe --source $AssetsSource --output $betaDir --force
        if ($LASTEXITCODE -ne 0) {
            throw "BYOA installer failed populating standalone beta ($LASTEXITCODE)"
        }
        $betaReadme = @"
Warcraft: Orcs & Humans - Warcraft Orc & Humans Forever (Beta v$Version)
========================================================================

Start:
  Doppelklick auf "Warcraft Orc & Humans Forever.exe".
  Spielstaende und Einstellungen werden im Unterordner "saves\" gespeichert.
  Standardmodus beim Start ist "NEW" (Modern).

Neuerungen in Beta v${Version}:
  - Nativer Bring-Your-Own-Assets (BYOA) Installer ("Warcraft-BYOA-Installer.exe"):
    * Erkennt und validiert vorhandene GOG-, Battle.net- und manuelle
      DOS-CD-v1.22h-Installationen (40x DATA\*.WAR + 19x DRIVERS\* + WAR.EXE).
    * Importiert Spieldaten sauber nach DATA\ & DRIVERS\ und patcht die
      importierte DATA\DATA.WAR idempotent auf das 5-Button-Multiplayer-Menue,
      ohne die Originalinstallation zu veraendern.
    * Paralleles oeffentliches BYOA-Paket "BYOA-Warcraft-Forever-v$Version\"
      ohne urheberrechtlich geschuetzte Original-Assets.
  - Enthalten bleiben alle Neuerungen und Fixes aus v0.5..v0.6.3.

Hinweis zum Online-Server:
  Kompatibel zur bestehenden v0.3.1-Relay-Server-Software (25566/udp); kein Server-Update noetig.
  Der Ordner "Server\" sowie "Server.zip" sind weiterhin komplett enthalten.
"@
        Set-Content -LiteralPath (Join-Path $betaDir "README.txt") -Value $betaReadme -Encoding UTF8
        if (-not $NoZip) {
            $betaZip = Join-Path $BetaRoot "$betaPkgName.zip"
            if (Test-Path -LiteralPath $betaZip) { Remove-Item -LiteralPath $betaZip -Force }
            Compress-Archive -Path $betaDir -DestinationPath $betaZip -Force
            Write-Host "  Created ZIP: $betaZip"
        }
    } else {
        Write-Host "[4/4] Skipped Standalone Beta (no -AssetsSource found; BYOA package created)."
    }
} else {
    Write-Host "[4/4] Skipped Standalone Beta (-ByoaOnly)."
}

Write-Host "Done."
