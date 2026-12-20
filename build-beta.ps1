param(
    [string]$Version = "0.7.2",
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
    param(
        [string]$TargetDir,
        [switch]$IncludeInstallers
    )
    New-Item -ItemType Directory -Path $TargetDir -Force | Out-Null
    Copy-Item -LiteralPath $gameExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $uninstExe -Destination $TargetDir -Force
    Copy-Item -LiteralPath $sdlDll -Destination $TargetDir -Force
    if (Test-Path -LiteralPath (Join-Path $here "LICENSE")) {
        Copy-Item -LiteralPath (Join-Path $here "LICENSE") -Destination $TargetDir -Force
    }
    if (Test-Path -LiteralPath (Join-Path $here "THIRD_PARTY_NOTICES.md")) {
        Copy-Item -LiteralPath (Join-Path $here "THIRD_PARTY_NOTICES.md") -Destination $TargetDir -Force
    }
    if ($IncludeInstallers) {
        Copy-Item -LiteralPath $byoaExe -Destination $TargetDir -Force
        Copy-Item -LiteralPath $setupExe -Destination $TargetDir -Force
    }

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

$betaPkgName = "Beta-Test-v$Version"
$betaRootDir = Join-Path $BetaRoot $betaPkgName
$installerDir = Join-Path $betaRootDir "Installer"
$gameDir = Join-Path $betaRootDir "Game"

Write-Host "NOTE: build-beta.ps1 creates LOCAL test packages under $BetaRoot (gitignored)."
Write-Host "      For GitHub Releases (BYOA Setup + docs/checksums ONLY), use .\build-release.ps1."

if (Test-Path -LiteralPath $betaRootDir) {
    Remove-Item -LiteralPath $betaRootDir -Recurse -Force
}
New-Item -ItemType Directory -Path $betaRootDir -Force | Out-Null

# --- 1. Public Asset-Free BYOA Installer Folder (<Beta-Test-vX.Y.Z>\Installer\) ---
Write-Host "[3/4] Creating public BYOA Installer folder (no assets, no ZIP): $installerDir"
Copy-CommonRuntimeFiles -TargetDir $installerDir -IncludeInstallers

$batContent = @"
@echo off
cd /d "%~dp0"
start "" "$setupExeName"
"@
Set-Content -LiteralPath (Join-Path $installerDir "Install-Warcraft-Assets.bat") -Value $batContent -Encoding ASCII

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
  Double-click "uninstall.exe", "Uninstall Warcraft Forever.bat", or run:
    $setupExeName --uninstall --target "<game dir>" --yes
  Original Warcraft assets (DATA\, DRIVERS\, WAR.EXE) are NEVER deleted or modified.

CLI Options:
  $setupExeName --help
  $setupExeName --list
  $setupExeName --source "C:\GOG Games\Warcraft Orcs & Humans" --dry-run
  $setupExeName --source "C:\GOG Games\Warcraft Orcs & Humans" --mode integrate --target "C:\GOG Games\Warcraft Orcs & Humans"
  $setupExeName --uninstall --target "C:\GOG Games\Warcraft Orcs & Humans" --yes

Note:
  Saves and native-settings.cfg are written to "saves\".
"@
Set-Content -LiteralPath (Join-Path $installerDir "README-BYOA.txt") -Value $readmeByoa -Encoding UTF8

# Strict check: ensure zero copyrighted files leaked into the public Installer folder
$forbidden = Get-ChildItem -LiteralPath $installerDir -Recurse -Force | Where-Object {
    $_.Name -match '^(DATA|DRIVERS|saves|OriginalInstalls|local|Beta|Graphics)$' -or
    $_.Extension -match '^\.(WAR|MPQ|SMK|WAV|OGG|VOC|PAL|FLI|FLC|MID|XMI|BIN|CUE|MDI|DIG|OPL|AD|sav|zip|7z)$' -or
    $_.Name -ieq 'WAR.EXE'
}
if ($forbidden) {
    throw "ABORTED: Forbidden asset detected in public Installer folder: $($forbidden.FullName -join ', ')"
}

# --- 2. Standalone Game Folder (<Beta-Test-vX.Y.Z>\Game\) ---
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
        Write-Host "[4/4] Creating Standalone Beta Game folder (no ZIP): $gameDir"
        Copy-CommonRuntimeFiles -TargetDir $gameDir
        $prevNoReg = $env:WAR_BYOA_NO_REGISTRY
        $env:WAR_BYOA_NO_REGISTRY = "1"
        try {
            $betaPopProc = Start-Process -FilePath $byoaExe -ArgumentList "--source `"$AssetsSource`" --output `"$gameDir`" --mode standalone --assets-only --force" -Wait -NoNewWindow -PassThru
        } finally {
            if ($null -eq $prevNoReg) { Remove-Item Env:WAR_BYOA_NO_REGISTRY -ErrorAction SilentlyContinue } else { $env:WAR_BYOA_NO_REGISTRY = $prevNoReg }
        }
        if ($betaPopProc.ExitCode -ne 0) {
            throw "BYOA installer failed populating Game folder ($($betaPopProc.ExitCode))"
        }
        $betaReadme = @"
Warcraft: Orcs & Humans - Warcraft Orc & Humans Forever (Beta v$Version)
========================================================================

Ordnerstruktur:
  Game\       Spielbereite Standalone-Beta ("Warcraft Orc & Humans Forever.exe").
  Installer\  Oeffentlicher BYOA-Installer ohne urheberrechtliche Original-Assets.

Start:
  Doppelklick auf "Warcraft Orc & Humans Forever.exe" im Ordner "Game\".
  Spielstaende und Einstellungen werden im Unterordner "saves\" gespeichert.
  Standardmodus beim Start ist "NEW" (Modern).

Neuerungen in Beta v${Version}:
  - Orc Mission 11 & Kampagnen-/Co-op-Fixes:
    * Gegnerische KI-Fraktionen (Owner 1..3) sind in Kampagne & Co-op korrekt
      miteinander verbuendet (kein KI-Infighting mehr in Orc M11, M09, M12).
    * Fog-of-War-Leaks behoben: Kämpfe, Zauber, Hazards, Projektile und Sounds
      unter unerkundetem Nebel bleiben verborgen.
    * Blockierte Starteinheiten (z. B. Orc M11 Warlock/Necrolyte im Wald)
      werden beim Laden auf das naechste freie Feld versetzt.
  - Mauern & Belagerung:
    * Steinmauern (ausser Dungeon-Tueren) sind nur noch durch Belagerungswaffen
      (Katapulte) angreifbar; die KI produziert gegen gegnerische Mauern auf
      EASY/NORMAL/HARD (nicht CLASSIC) zusaetzliche Katapulte.
    * Abgerissene/zerstoerte Mauern stellen wieder ein gueltiges Bodentile
      statt schwarzer Felder (Tile 0) her.
  - Wegfindung & Goldmine:
    * Stabilisierte Gruppen-Wegfindung ohne unruhiges Hin- und Her-"Wuseln".
    * Aktive Goldarbeiter betreten die Mine ohne Hack-Animation davor;
      wartende Arbeiter schauen mit Frame 0 sauber zum Mineneingang.
  - Enthalten bleiben Setup-Assistent ("$setupExeName"), BYOA-Installer,
    Uninstaller sowie alle Neuerungen und Fixes aus v0.5..v0.7.1.

Hinweis zum Online-Server:
  Kompatibel zur bestehenden v0.3.1-Relay-Server-Software (25566/udp); kein Server-Update noetig.
  Der Ordner "Server\" ist weiterhin komplett enthalten.
"@
        Set-Content -LiteralPath (Join-Path $gameDir "README.txt") -Value $betaReadme -Encoding UTF8
    } else {
        Write-Host "[4/4] Skipped Game\ folder (no -AssetsSource found; Installer\ folder created)."
    }
} else {
    Write-Host "[4/4] Skipped Game\ folder (-ByoaOnly)."
}

Write-Host "Done."
