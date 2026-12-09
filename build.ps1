param(
    [string]$DataDir,
    [switch]$Gui,
    [switch]$Run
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

if ($Run) {
    if ($DataDir) { & $out $DataDir } else { & $out }
}
