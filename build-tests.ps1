param([string]$DataDir)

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

if (-not $DataDir) {
    $devCandidate = Join-Path $here "..\..\coop-anything\local\test-install\menu-check\WARCRAFT"
    $nativeCandidate = Join-Path $here "..\..\..\local\test-install\menu-check\WARCRAFT"
    $betaCandidate = Join-Path $here "..\..\Beta\Beta-Test-v0.1.1"
    if (Test-Path -LiteralPath (Join-Path $devCandidate "DATA\DATA.WAR")) {
        $DataDir = $devCandidate
    } elseif (Test-Path -LiteralPath (Join-Path $nativeCandidate "DATA\DATA.WAR")) {
        $DataDir = $nativeCandidate
    } elseif (Test-Path -LiteralPath (Join-Path $betaCandidate "DATA\DATA.WAR")) {
        $DataDir = $betaCandidate
    } else {
        $DataDir = $here
    }
}

$outDir = Join-Path $here "build"
$out = Join-Path $outDir "core-tests.exe"
$sources = @(
    (Join-Path $here "tests\test_core.c"),
    (Join-Path $here "src\war_archive.c"),
    (Join-Path $here "src\war_audio.c"),
    (Join-Path $here "src\war_byoa.c"),
    (Join-Path $here "src\war_music.c"),
    (Join-Path $here "src\war_commands.c"),
    (Join-Path $here "src\war_controls.c"),
    (Join-Path $here "src\war_dialog.c"),
    (Join-Path $here "src\war_experience.c"),
    (Join-Path $here "src\war_exp_icons.c"),
    (Join-Path $here "src\war_font.c"),
    (Join-Path $here "src\war_fog.c"),
    (Join-Path $here "src\war_gameplay.c"),
    (Join-Path $here "src\war_gameplay_hud.c"),
    (Join-Path $here "src\war_gameplay_selection.c"),
    (Join-Path $here "src\war_gameplay_units.c"),
    (Join-Path $here "src\war_graphics.c"),
    (Join-Path $here "src\war_hud.c"),
    (Join-Path $here "src\war_input.c"),
    (Join-Path $here "src\war_loc.c"),
    (Join-Path $here "src\war_map.c"),
    (Join-Path $here "src\war_mission.c"),
    (Join-Path $here "src\war_mp_ui.c"),
    (Join-Path $here "src\war_net.c"),
    (Join-Path $here "src\war_session.c"),
    (Join-Path $here "src\war_sim.c"),
    (Join-Path $here "src\war_ai.c"),
    (Join-Path $here "src\war_packet.c"),
    (Join-Path $here "src\war_render.c"),
    (Join-Path $here "src\war_save.c"),
    (Join-Path $here "src\war_score.c"),
    (Join-Path $here "src\war_settings.c"),
    (Join-Path $here "src\war_slot.c"),
    (Join-Path $here "src\war_vulkan.c")
)

New-Item -ItemType Directory -Path $outDir -Force | Out-Null
$relaySrc = Join-Path $here "Server\war_relay_server.c"
$relayOut = Join-Path $outDir "warcraft-relay.exe"
if (Test-Path -LiteralPath $relaySrc) {
    & $gcc -std=c11 -O2 -Wall -Wextra -Werror $relaySrc -lws2_32 -o $relayOut
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& $gcc -std=c11 -O2 -Wall -Wextra "-Wl,--stack,8388608" "-I$(Join-Path $here 'src')" "-I$(Join-Path $sdl 'include\SDL2')" $sources "-L$(Join-Path $sdl 'lib')" -lSDL2 -lws2_32 -lwinmm -o $out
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
& $out $DataDir
exit $LASTEXITCODE
