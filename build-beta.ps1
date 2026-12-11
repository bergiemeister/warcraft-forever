param(
    [string]$Version = "0.7.1",
    [string]$BetaRoot,
    [string]$AssetsSource,
    [switch]$SkipTests,
    [switch]$ByoaOnly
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

Write-Host "[2/4] Building GUI game binary, BYOA installer, Uninstaller & Setup.exe..."
& (Join-Path $here "build.ps1") -Gui -Version $Version
if ($LASTEXITCODE -ne 0) {
    throw "build.ps1 -Gui failed with exit code $LASTEXITCODE"
}

$buildDir = Join-Path $here "build"
$gameExe = Join-Path $buildDir "Warcraft Orc & Humans Forever.exe"
$byoaExe = Join-Path $buildDir "Warcraft-BYOA-Installer.exe"
$uninstExe = Join-Path $buildDir "uninstall.exe"
$setupExeName = "Warcraft-Orc-and-Humans-Forever-Setup-v$Version.exe"
$setupExe = Join-Path $buildDir $setupExeName
$sdlDll = Join-Path $buildDir "SDL2.dll"
$locDir = Join-Path $buildDir "localization"
$srvDir = Join-Path $buildDir "Server"

if (-not (Test-Path -LiteralPath $gameExe)) { throw "Missing $gameExe" }
if (-not (Test-Path -LiteralPath $byoaExe)) { throw "Missing $byoaExe" }
if (-not (Test-Path -LiteralPath $uninstExe)) { throw "Missing $uninstExe" }
if (-not (Test-Path -LiteralPath $setupExe)) { throw "Missing $setupExe" }
if (-not (Test-Path -LiteralPath $sdlDll)) { throw "Missing $sdlDll" }

# Verify Setup.exe embedded payload contains zero copyrighted assets
$vpProc = Start-Process -FilePath $setupExe -ArgumentList "--verify-payload" -Wait -NoNewWindow -PassThru
if ($vpProc.ExitCode -ne 0) {
    throw "Setup.exe payload verification failed ($($vpProc.ExitCode))"
}

function Copy-CommonRuntimeFiles {
    param([string]$TargetDir)
    New-Item -ItemType Directory -Path $TargetDir -Force | Out-Null
    Copy-Item -LiteralPath $gameExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $byoaExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $uninstExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $setupExe -Destination $TargetDir -Force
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
    }
}

# --- Public BYOA Package (NO copyrighted assets!) ---
$byoaPkgName = "BYOA-Warcraft-Forever-v$Version"
$byoaDir = Join-Path $BetaRoot $byoaPkgName
Write-Host "[3/4] Creating public BYOA package (with Setup.exe, no ZIP): $byoaDir"
if (Test-Path -LiteralPath $byoaDir) {
    Remove-Item -LiteralPath $byoaDir -Recurse -Force
}
Copy-CommonRuntimeFiles -TargetDir $byoaDir

$batContent = @"
@echo off
cd /d "%~dp0"
start "" "$setupExeName"
"@
Set-Content -LiteralPath (Join-Path $byoaDir "Install-Warcraft-Assets.bat") -Value $batContent -Encoding ASCII

$readmeByoa = @"
Warcraft Orc & Humans Forever v$Version - Public BYOA Edition
=============================================================

This public release contains NO copyrighted original Warcraft assets.
To play, you need a legal copy of "Warcraft: Orcs & Humans" (GOG, Battle.net,
or original DOS CD v1.22h).

Option A: Standalone Setup Executable (Recommended)
  Run "$setupExeName" to install cleanly into your original Warcraft directory
  (subfolder "Warcraft Forever\", leaving original files untouched) OR into a
  separate standalone folder.

Option B: Portable Folder Setup
  1. Double-click "Install-Warcraft-Assets.bat" (or "Warcraft-BYOA-Installer.exe").
  2. Choose your detected GOG / Battle.net installation (or enter the path manually).
  3. Choose whether to install into this folder (Standalone) or cleanly integrate
     into your original Warcraft folder ("Warcraft Forever\").
  4. Start "Warcraft Orc & Humans Forever.exe" (or "Play Warcraft Forever.bat").

Uninstall / Restore Original State:
  Double-click "uninstall.exe" or run:
    $setupExeName --uninstall --target "<game dir>" --yes
  Original Warcraft assets (DATA\, DRIVERS\, WAR.EXE) are NEVER deleted or modified.

CLI Options:
  Warcraft-BYOA-Installer.exe --help
  Warcraft-BYOA-Installer.exe --list
  Warcraft-BYOA-Installer.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --dry-run
  Warcraft-BYOA-Installer.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --mode integrate --target "C:\GOG Games\Warcraft Orcs & Humans"
  Warcraft-BYOA-Installer.exe --uninstall --target "C:\GOG Games\Warcraft Orcs & Humans" --yes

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
        Write-Host "[4/4] Creating parallel Standalone Beta (with Setup.exe, no ZIP): $betaDir"
        if (Test-Path -LiteralPath $betaDir) {
            Remove-Item -LiteralPath $betaDir -Recurse -Force
        }
        Copy-CommonRuntimeFiles -TargetDir $betaDir
        $betaByoaExe = Join-Path $betaDir "Warcraft-BYOA-Installer.exe"
        $prevNoReg = $env:WAR_BYOA_NO_REGISTRY
        $env:WAR_BYOA_NO_REGISTRY = "1"
        try {
            $betaPopProc = Start-Process -FilePath $betaByoaExe -ArgumentList "--source `"$AssetsSource`" --output `"$betaDir`" --mode standalone --force" -Wait -NoNewWindow -PassThru
        } finally {
            if ($null -eq $prevNoReg) { Remove-Item Env:WAR_BYOA_NO_REGISTRY -ErrorAction SilentlyContinue } else { $env:WAR_BYOA_NO_REGISTRY = $prevNoReg }
        }
        if ($betaPopProc.ExitCode -ne 0) {
            throw "BYOA installer failed populating standalone beta ($($betaPopProc.ExitCode))"
        }
        $betaReadme = @"
Warcraft: Orcs & Humans - Warcraft Orc & Humans Forever (Beta v$Version)
========================================================================

Start:
  Doppelklick auf "Warcraft Orc & Humans Forever.exe".
  Spielstaende und Einstellungen werden im Unterordner "saves\" gespeichert.
  Standardmodus beim Start ist "NEW" (Modern).

Neuerungen in Beta v${Version}:
  - Echter Windows-Setup-Installer ("$setupExeName") + BYOA-Importer & Uninstaller:
    * Grafischer Setup-Assistent (mit Projekt-Icon) + volle CLI-Automatisierung.
    * Erkennt und validiert vorhandene GOG-, Battle.net- und manuelle
      DOS-CD-v1.22h-Installationen (40x DATA\*.WAR + 19x DRIVERS\* + WAR.EXE).
    * Saubere Einbindung ins originale Spielverzeichnis (Unterordner
      "Warcraft Forever\" + "Play Warcraft Forever.bat") ODER Standalone-Installation;
      Originaldateien bleiben komplett unangetastet.
    * Vollstaendiges Manifest (.byoa-manifest.json) + eigener Uninstaller
      ("uninstall.exe" / Setup --uninstall) zur rueckstandslosen Wiederherstellung
      des Originalzustands ohne Loeschen geschuetzter Spieldateien.
    * Paralleles oeffentliches BYOA-Paket "BYOA-Warcraft-Forever-v$Version\"
      inkl. "$setupExeName" ohne urheberrechtlich geschuetzte Original-Assets.
  - Enthalten bleiben alle Neuerungen und Fixes aus v0.5..v0.6.3.

Hinweis zum Online-Server:
  Kompatibel zur bestehenden v0.3.1-Relay-Server-Software (25566/udp); kein Server-Update noetig.
  Der Ordner "Server\" ist weiterhin komplett enthalten.
"@
        Set-Content -LiteralPath (Join-Path $betaDir "README.txt") -Value $betaReadme -Encoding UTF8
    } else {
        Write-Host "[4/4] Skipped Standalone Beta (no -AssetsSource found; BYOA package created)."
    }
} else {
    Write-Host "[4/4] Skipped Standalone Beta (-ByoaOnly)."
}

Write-Host "Done."
