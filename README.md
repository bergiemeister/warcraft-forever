# Warcraft Orc & Humans Forever (v0.7.2)

> **Unofficial Fan & BYOA Project:** *Warcraft Orc & Humans Forever* is an
> independent, unofficial fan-made native Win32/SDL2/Vulkan C11 source port and
> multiplayer enhancement for *Warcraft: Orcs & Humans* (DOS CD v1.22h). This
> project is **not** affiliated with, endorsed by, or associated with Blizzard
> Entertainment, Inc., and claims no Blizzard trademarks or logos.

**Zero copyrighted game assets are distributed in this repository or in the
public BYOA installers.** You must own a legal copy of *Warcraft: Orcs & Humans*
(GOG, Battle.net, or DOS CD v1.22h) and provide your own `DATA\` and `DRIVERS\`
files via the Bring-Your-Own-Assets (BYOA) installer.

---

## Project Overview & Current Status (`v0.7.2`)

### Working / Implemented
- **Native Engine & Rendering:** Win32/SDL2 + Vulkan 1.0 (`SCALE: OFF / INTEGER / SHARP`), `BORDERLESS` default, resolution dropdown up to 4K (`3840x2160`), optional `GRAPHICS: NEW` 16:9 ingame viewport and 2x mouse-wheel zoom, texture/terrain/minimap/sprite caches, and 60 FPS frame pacing.
- **Full Campaigns & Custom Game:** Human & Orc 12-mission campaigns with intro sequence, briefing slides/FLICs/voiceovers, mission objectives (`F5`–`F8`), victory/defeat dialogs & statistics EndScreen, plus a modern 4-slot Singleplayer Custom Game (`YOU` + up to `3 AI`, `T1..T4` teams).
- **Audio & Music:** 12-channel mixer (`22050 Hz` S16, 8 SFX + 4 Voice channels, normalization/dedup) and XMIDI music via Windows `midiOut` (plus OPL2 fallback for headless tests), bound to Master/Music/Sounds/Voice sliders.
- **Controls & Gameplay Modes:**
  - `CONTROLS: NEW` (default, modern RTS right-click orders, drag-box, groups `1..4`, rally points, double-click type selection) and `CLASSIC`.
  - `GAMEPLAY: NEW` (default, up to 40-unit selection, 15-item production queue, global production bar, live `+/m` income, `LINE`/`BOX`/`SPR` formations, `E` auto-explore, road speed bonuses, pop limit `25..200/OFF`) and `CLASSIC`.
- **Online & LAN Multiplayer:**
  - 2-step Multiplayer menu (`LAN` / `ONLINE` -> `Coop Game` / `Skirmish`).
  - **2-Player Campaign Co-op:** Shared team play across all 12 Human/Orc missions, P1/P2 color-coded selections & unit role permissions, lobby chat, ready countdown, synchronized `P` pause, and partner-confirmed restart.
  - **Online & LAN Skirmish (up to 4 slots):** `Open`/`AI`/`Closed` slots, `T1..T4` teams, 4 AI difficulty levels (`CLASSIC`/`EASY`/`NORMAL`/`HARD`), and a self-hosted C11/Docker UDP Relay Server (`Server/`, port `25566/udp`, public room browser + private 6-char codes).
- **7-Slot SP & MP Save/Load:** Full state persistence (`saves\native-slot-0.sav`..`6.sav`) with FNV-32 UDP chunk transfer for Co-op & LAN reloads.
- **JSON Localization (`localization/`):** English (`en.json`), German (`de.json`), and translation template (`translation_template.json`).
- **BYOA Setup & Uninstaller:** Native Win32 GUI + CLI installer (`Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe` / `Warcraft-BYOA-Installer.exe`) and manifest-verified `uninstall.exe`.

### Work in Progress (WIP) / Known Limitations
- **`New Experience (Beta)` Mode:** Optional RPG-inspired bonus mode (6 class specs, XP ranks `50/500`, auto-cast spells, tower/church upgrades) is actively in Beta (`v0.7.2` playtest ongoing).
- **`Ranked (Soon)`:** Placeholder menu entry under Online Multiplayer (not yet implemented).
- **Skirmish & Online Balancing:** Multi-player AI/map balance and long-session online relay testing are ongoing.

---

## Bring Your Own Assets (BYOA) Setup & Local Storage

The BYOA installer contains **0 bytes of copyrighted Blizzard data** (`WFPL`
payload verified via `--verify-payload`). It reads assets directly from your
existing legal installation:

- **Supported User Installations:**
  - **GOG.com Edition** (e.g. `C:\GOG Games\Warcraft Orcs & Humans`)
  - **Battle.net Edition** (e.g. folder with `Warcraft.bat` and `dos\WARCRAFT\DATA\`)
  - **Original DOS CD v1.22h** (folder containing `DATA\DATA.WAR`, 39 FLIC `DATA\*.WAR` files, and 19 `DRIVERS\*` files)
- **Installation Modes:**
  - **Integrate into Original Directory (`--mode integrate`, Recommended):** Places all port files in `<OriginalDir>\Warcraft Forever\`, creates a patched 5-button `DATA\DATA.WAR` copy inside that subfolder, links untouched original `DATA\*.WAR` and `DRIVERS\*` via `byoa-assets.cfg`, and creates `Play Warcraft Forever.bat` + `Uninstall Warcraft Forever.bat`. Original files are **never modified or deleted**.
  - **Standalone Directory (`--mode standalone`):** Copies the validated `DATA\*.WAR` + `DRIVERS\*` files from your local install into a separate output directory alongside the port binaries.
- **Clean Uninstall (`uninstall.exe`):** Uses `.byoa-manifest.json` (v2 SHA-256 tracking) and `.byoa-backup\` to remove only port/installer files, restore backups, and optionally keep or purge `saves\`.
- **Git & Local Storage Hygiene:** Local game files, imported assets, and test data (`DATA/`, `DRIVERS/`, `saves/`, `local/`, `assets/classic/`, `OriginalInstalls/`, `build/`, `Beta/`, `*.WAR`, `*.MPQ`, `*.WAV`, `*.VOC`, `*.PAL`, etc.) are strictly excluded via `.gitignore` and must **never** be committed.

---

## Building from Source (Windows / MinGW-w64 + SDL2)

### Prerequisites
- MinGW-w64 GCC (`x86_64-posix-seh-ucrt`, tested with GCC 16.2.0 + `windres`)
- SDL2 MinGW development package (tested with SDL 2.32.10)
- Set `OPENCODE_TOOLCHAIN` (or `MINGW_GCC` and `SDL2_DIR`) in your environment.

### Build Commands
```powershell
.\build.ps1            # builds console dev binary build\war-native.exe + BYOA tools
.\build.ps1 -Gui       # builds window-only build\Warcraft Orc & Humans Forever.exe, uninstall.exe,
                       # Warcraft-BYOA-Installer.exe, and self-contained Setup-v0.7.2.exe
.\build-release.ps1    # builds the GitHub BYOA-only release package in release\Warcraft-Forever-install\
                       # (Warcraft-Forever-install.exe, README.md, LICENSE, THIRD_PARTY_NOTICES.md,
                       # SHA256SUMS.txt + Warcraft-Forever-install.zip)
.\build-tests.ps1      # builds & runs core unit/integration tests against your local DATA\ folder
.\build-beta.ps1       # LOCAL TEST ONLY: builds gitignored ..\..\Beta\Beta-Test-v0.7.2\{Game, Installer}
```

> **GitHub Release Policy:** Public GitHub releases ship **only** the
> asset-free BYOA Setup Installer package produced by `.\build-release.ps1`
> (`Warcraft-Forever-install.exe`, `README.md`, `LICENSE`,
> `THIRD_PARTY_NOTICES.md`, `SHA256SUMS.txt`, and `Warcraft-Forever-install.zip`).
> Playable `Beta\` / `Game\` folders are strictly local-only and excluded via `.gitignore`.

---

## Running & Installer CLI

Double-click `Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe` for the GUI
wizard, or use the CLI flags:

```powershell
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --verify-payload
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --list
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --target "C:\GOG Games\Warcraft Orcs & Humans" --dry-run --verbose
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --target "C:\GOG Games\Warcraft Orcs & Humans" --mode integrate
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --uninstall --target "C:\GOG Games\Warcraft Orcs & Humans" --yes
```

After installation, launch `Play Warcraft Forever.bat` or `Warcraft Orc & Humans Forever.exe`. Saves and `native-settings.cfg` are stored in `saves\`.

---

## Relay Server (`Server/`)

For hosting your own Online Co-op / Skirmish UDP relay (`25566/udp`), see [`Server/README.md`](Server/README.md) (`Dockerfile`, `docker-compose.yml`, and `war_relay_server.c`).

---

## License

Licensed under the [MIT License](LICENSE). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for third-party library notices and trademark disclaimers.
