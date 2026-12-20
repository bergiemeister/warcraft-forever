param(
    [string]$DataDir,
    [string]$Version = "0.7.2",
    [switch]$Gui,
    [switch]$Run,
    [switch]$SkipByoa
)

$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$toolchain = $env:OPENCODE_TOOLCHAIN
if (-not $toolchain) {
    $toolchain = Join-Path $env:LOCALAPPDATA "Temp\opencode\toolchain"
}
$sdl = if ($env:SDL2_DIR) { $env:SDL2_DIR } else { Join-Path $toolchain "sdl2\SDL2-2.32.10\x86_64-w64-mingw32" }
$gcc = if ($env:MINGW_GCC) { $env:MINGW_GCC } else { Join-Path $toolchain "mingw\mingw64\bin\gcc.exe" }
if (-not (Test-Path -LiteralPath $gcc)) {
    $cmd = Get-Command gcc -ErrorAction SilentlyContinue
    if ($cmd) { $gcc = $cmd.Source }
}
if (-not (Test-Path -LiteralPath $gcc)) {
    throw "gcc not found. Set MINGW_GCC or OPENCODE_TOOLCHAIN."
}
if (-not (Test-Path -LiteralPath (Join-Path $sdl "include\SDL2\SDL.h"))) {
    throw "SDL2 headers not found under $sdl. Set SDL2_DIR or OPENCODE_TOOLCHAIN."
}

$outDir = Join-Path $here "build"
New-Item -ItemType Directory -Path $outDir -Force | Out-Null
$exeName = if ($Gui) { "Warcraft Orc & Humans Forever.exe" } else { "war-native.exe" }
$out = Join-Path $outDir $exeName
$sources = Get-ChildItem -LiteralPath (Join-Path $here "src") -Filter "*.c" | ForEach-Object { $_.FullName }
$rcPath = Join-Path $here "src\war_icon.rc"
$resObj = Join-Path $outDir "war_icon.o"
$windres = Join-Path (Split-Path -Parent $gcc) "windres.exe"
if ((Test-Path -LiteralPath $rcPath) -and (Test-Path -LiteralPath $windres)) {
    Push-Location $here
    try {
        & $windres "--include-dir=." "-O" "coff" "-i" "src\war_icon.rc" "-o" $resObj
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } finally {
        Pop-Location
    }
    $sources += $resObj
}
$flags = @("-std=c11", "-O2", "-Wall", "-Wextra", "-Wl,--stack,8388608")
if ($Gui) { $flags += "-mwindows" }

& $gcc @flags "-I$(Join-Path $sdl 'include\SDL2')" $sources "-L$(Join-Path $sdl 'lib')" -lSDL2 -lws2_32 -lwinmm -o $out
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$sdlDll = Join-Path $sdl "bin\SDL2.dll"
if (Test-Path -LiteralPath $sdlDll) {
    Copy-Item -LiteralPath $sdlDll -Destination $outDir -Force
}

$locSrc = Join-Path $here "localization"
if (Test-Path -LiteralPath $locSrc) {
    $locDst = Join-Path $outDir "localization"
    New-Item -ItemType Directory -Path $locDst -Force | Out-Null
    Copy-Item -Path (Join-Path $locSrc "*.json") -Destination $locDst -Force
}

$srvSrc = Join-Path $here "Server"
if (Test-Path -LiteralPath $srvSrc) {
    $srvDst = Join-Path $outDir "Server"
    New-Item -ItemType Directory -Path $srvDst -Force | Out-Null
    Copy-Item -Path (Join-Path $srvSrc "*") -Destination $srvDst -Recurse -Force
}

if (-not $SkipByoa) {
    $byoaCore = @(
        (Join-Path $here "src\war_byoa.c"),
        (Join-Path $here "src\war_archive.c"),
        (Join-Path $here "src\war_dialog.c")
    )

    # 1. Standalone Uninstaller (uninstall.exe)
    $uninstSrc = Join-Path $here "installer\war_byoa_uninstaller.c"
    $uninstOut = Join-Path $outDir "uninstall.exe"
    if (Test-Path -LiteralPath $uninstSrc) {
        $uninstSources = @($uninstSrc) + $byoaCore
        $uninstRc = Join-Path $here "installer\war_byoa_uninstall_icon.rc"
        $uninstResObj = Join-Path $outDir "war_byoa_uninstall_icon.o"
        if ((Test-Path -LiteralPath $uninstRc) -and (Test-Path -LiteralPath $windres)) {
            Push-Location $here
            try {
                & $windres "--include-dir=." "-O" "coff" "-i" "installer\war_byoa_uninstall_icon.rc" "-o" $uninstResObj
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            } finally {
                Pop-Location
            }
            $uninstSources += $uninstResObj
        }
        & $gcc -std=c11 -O2 -Wall -Wextra -mwindows "-I$(Join-Path $here 'src')" $uninstSources -o $uninstOut
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    # 2. Portable GUI+CLI BYOA Installer (Warcraft-BYOA-Installer.exe, no console window)
    $setupSrc = Join-Path $here "installer\war_byoa_setup.c"
    if (Test-Path -LiteralPath $setupSrc) {
        $byoaOut = Join-Path $outDir "Warcraft-BYOA-Installer.exe"
        $byoaSources = @($setupSrc) + $byoaCore
        $byoaRc = Join-Path $here "installer\war_byoa_icon.rc"
        $byoaResObj = Join-Path $outDir "war_byoa_icon.o"
        if ((Test-Path -LiteralPath $byoaRc) -and (Test-Path -LiteralPath $windres)) {
            Push-Location $here
            try {
                & $windres "--include-dir=." "-O" "coff" "-i" "installer\war_byoa_icon.rc" "-o" $byoaResObj
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            } finally {
                Pop-Location
            }
            $byoaSources += $byoaResObj
        }
        & $gcc -std=c11 -O2 -Wall -Wextra -mwindows -DBYOA_PORTABLE_INSTALLER "-I$(Join-Path $here 'src')" $byoaSources -lgdi32 -lcomctl32 -lole32 -lshell32 -luuid -o $byoaOut
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    # 3. Payload Packer + Self-Contained Windows Setup .exe (when GUI game exe is built)
    $guiExePath = Join-Path $outDir "Warcraft Orc & Humans Forever.exe"
    $packSrc = Join-Path $here "installer\war_byoa_pack.c"
    $setupSrc = Join-Path $here "installer\war_byoa_setup.c"
    if ((Test-Path -LiteralPath $guiExePath) -and (Test-Path -LiteralPath $packSrc) -and (Test-Path -LiteralPath $setupSrc)) {
        $packOut = Join-Path $outDir "war_byoa_pack.exe"
        $packSources = @($packSrc) + $byoaCore
        & $gcc -std=c11 -O2 -Wall -Wextra "-I$(Join-Path $here 'src')" $packSources -o $packOut
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

        $staging = Join-Path $outDir "_setup_staging"
        if (Test-Path -LiteralPath $staging) { Remove-Item -LiteralPath $staging -Recurse -Force }
        New-Item -ItemType Directory -Path $staging -Force | Out-Null
        Copy-Item -LiteralPath $guiExePath -Destination $staging -Force
        Copy-Item -LiteralPath (Join-Path $outDir "SDL2.dll") -Destination $staging -Force
        Copy-Item -LiteralPath $uninstOut -Destination $staging -Force
        if (Test-Path -LiteralPath (Join-Path $outDir "localization")) {
            $stLoc = Join-Path $staging "localization"
            New-Item -ItemType Directory -Path $stLoc -Force | Out-Null
            Copy-Item -Path (Join-Path $outDir "localization\*.json") -Destination $stLoc -Force
        }
        if (Test-Path -LiteralPath (Join-Path $outDir "Server")) {
            $stSrv = Join-Path $staging "Server"
            New-Item -ItemType Directory -Path $stSrv -Force | Out-Null
            Copy-Item -Path (Join-Path $outDir "Server\*") -Destination $stSrv -Recurse -Force
        }
        $readmeTxt = @"
Warcraft Orc & Humans Forever v$Version (BYOA)
==============================================

This installation was created with the Bring-Your-Own-Assets (BYOA) Setup.
No copyrighted Blizzard files are distributed by the installer.

Play:
  Start "Warcraft Orc & Humans Forever.exe" (or "Play Warcraft Forever.bat" in your game folder).
  Saves and native-settings.cfg are stored in "saves\".

Uninstall:
  Run "uninstall.exe" (or run the Setup .exe with --uninstall) to remove all
  installed port files and restore your original Warcraft folder cleanly.
"@
        if (Test-Path -LiteralPath (Join-Path $here "LICENSE")) {
            Copy-Item -LiteralPath (Join-Path $here "LICENSE") -Destination $staging -Force
        }
        if (Test-Path -LiteralPath (Join-Path $here "THIRD_PARTY_NOTICES.md")) {
            Copy-Item -LiteralPath (Join-Path $here "THIRD_PARTY_NOTICES.md") -Destination $staging -Force
        }
        Set-Content -LiteralPath (Join-Path $staging "README-BYOA.txt") -Value $readmeTxt -Encoding UTF8

        $forbidden = Get-ChildItem -LiteralPath $staging -Recurse -Force | Where-Object {
            $_.Name -match '^(DATA|DRIVERS|saves|OriginalInstalls|local|Beta|Graphics)$' -or
            $_.Extension -match '^\.(WAR|MPQ|SMK|WAV|OGG|VOC|PAL|FLI|FLC|MID|XMI|BIN|CUE|MDI|DIG|OPL|AD|sav|zip|7z)$' -or
            $_.Name -ieq 'WAR.EXE'
        }
        if ($forbidden) {
            throw "ABORTED: Forbidden asset detected in setup payload staging: $($forbidden.FullName -join ', ')"
        }

        $payloadBin = Join-Path $outDir "byoa_payload.bin"
        & $packOut $staging $payloadBin
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        Remove-Item -LiteralPath $staging -Recurse -Force

        $setupOut = Join-Path $outDir "Warcraft-Orc-and-Humans-Forever-Setup-v$Version.exe"
        $setupSources = @($setupSrc) + $byoaCore
        $setupRc = Join-Path $here "installer\war_byoa_setup_icon.rc"
        $setupResObj = Join-Path $outDir "war_byoa_setup_icon.o"
        if ((Test-Path -LiteralPath $setupRc) -and (Test-Path -LiteralPath $windres)) {
            Push-Location $here
            try {
                & $windres "--include-dir=." "-O" "coff" "-i" "installer\war_byoa_setup_icon.rc" "-o" $setupResObj
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            } finally {
                Pop-Location
            }
            $setupSources += $setupResObj
        }
        & $gcc -std=c11 -O2 -Wall -Wextra -mwindows "-I$(Join-Path $here 'src')" $setupSources -lgdi32 -lcomctl32 -lole32 -lshell32 -luuid -o $setupOut
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

        $vp = Start-Process -FilePath $setupOut -ArgumentList "--verify-payload" -Wait -NoNewWindow -PassThru
        if ($vp.ExitCode -ne 0) {
            throw "Generated $setupOut failed --verify-payload ($($vp.ExitCode))"
        }
    }
}

if ($Run) {
    if ($DataDir) { & $out $DataDir } else { & $out }
}
