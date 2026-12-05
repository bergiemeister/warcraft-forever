# Warcraft: Orcs & Humans — Warcraft - Forever (v0.2.1)

Native Win32/SDL2/Vulkan C11 source port of *Warcraft: Orcs & Humans* (DOS CD v1.22h) with 2-player Campaign Co-op, LAN Skirmish, synchronized UDP Save/Load, Vulkan presentation, optional 16:9 ingame widescreen & 2x zoom (`GRAPHICS: NEW`), and optional modern RTS gameplay enhancements (`GAMEPLAY: NEW`).

**No copyrighted game assets are included in this repository.** You must supply `DATA\` and `DRIVERS\` from your own legal copy of *Warcraft: Orcs & Humans* (DOS CD v1.22h, with patched `DATA.WAR` for the 5-button Multiplayer main menu).

## Features in v0.2.1

- **Application & Window/Taskbar Icon:** Multi-resolution Windows `.ico` (`16`–`256` px, `assets/warcraft_forever.ico` embedded via `src/war_icon.rc`) and runtime window/taskbar icon (`SDL_SetWindowIcon` + Win32 `WM_SETICON`).
- **JSON Localization & Command Metadata (`localization/`):** `localization/en.json` (529 structured entries), `localization/translation_template.json`, and full German test translation `localization/de.json` cover all commands, unit/building names, ranks, campaign mission names/briefings/objectives, DATA.WAR dialogs, Custom Game/Co-op/LAN lobbies, Save/Load, HUD notices, and Options menus (`en`, `translation`, `max_chars`, `hotkey`, `placeholders`, and `command` metadata), loaded by `src/war_loc.c/.h` with automatic fallback to English/compiled defaults (`Options -> Language`).
- **v0.2.1 Polish & Stability Fixes:** Separated mouse-wheel zoom (`wheel_dy`) from Up/Down arrow camera scrolling, prevented double-step/runaway arrow scrolling and stale dropdown state in `Options -> Graphics`, synchronized `16:9` logical frame size immediately on display-mode changes, guarded minimized (`0x0`) window resize/mouse mapping, clamped the minimap viewport frame at 2x zoom, and fixed `"bldg:"` on the `F6` stats panel.
- **Vulkan Renderer & Graphics Modes (`Options -> Graphics`):**
  - Encapsulated Vulkan 1.0 presenter via `SDL_Vulkan_CreateSurface` (portable across Windows & Linux, embedded SPIR-V 1.0 shaders, swapchain resize handling, automatic SDL software fallback).
  - **`MODE: NEW / CLASSIC`** (`graphics_new`, default `NEW`), **`BORDERLESS`** default display mode (`graphics_mode = 2`), and direct **Resolution Dropdown up to 4K (`3840x2160`)** with mouse-wheel & scrollbar support.
  - **Ingame-only 16:9 Widescreen (`GRAPHICS: NEW`):** Expands the playable viewport (`712x400`, `552x352` map view) to eliminate black bars ingame with seamlessly extended HUD bars and dynamic minimap camera box, while keeping menus, intro, briefings, help, and end screen in classic `640x400` aspect ratio.
  - **2x Mouse-Wheel Zoom (`GRAPHICS: NEW`):** Zoom out smoothly in 25% steps (`100%`–`200%`, up to `34.5 x 22` visible tiles) around the cursor while keeping the HUD crisp at full scale.
- **Full Startup Intro & `Replay Introduction`:** Plays the original multi-scene FLIC + voiceover introduction (`HINTRO1/2`, `OINTRO1/2/3`, `CAVE1/2/3`, `TITLE.WAR`) on launch and from the Main Menu (`R`), skippable anytime via `ESC`/`Space`/`Enter`/click.
- **Unit Info, AI Difficulty & Player Assignment:** Enemy/allied/neutral selections replace `"NO COMMAND"` with owner/role (`ENEMY`, `P2 (AI)`, `P1/P2/AI 1/AI 2 (ALLY/ENEMY)`, `NEUTRAL`), faction (`HUMAN`/`ORC`/`MONSTER`), and active AI difficulty (`CLASSIC`/`EASY`/`NORMAL`/`HARD` or `HUMAN PLAYER` + `TEAM 1/2`), plus a player badge next to unit portraits in Custom Game & Multiplayer.
- **Single Player, Co-op Campaign & LAN Skirmish:** Full Human & Orc campaigns, Custom Game, 2-player Campaign Co-op (`17771`/`17772`), 4-slot LAN Skirmish + `vs AI` (`17773`/`17774`), 7-slot SP/MP UDP Save/Load, `GAMEPLAY: NEW` (15-item queue, global production bar, live `+/m` income, pop limit, group badges, singleplayer `P` pause, gold mine queue), and 12-channel audio + XMIDI music.

## Building (Windows / MinGW-w64 + SDL2)

Set `OPENCODE_TOOLCHAIN` (or `MINGW_GCC` and `SDL2_DIR`), then run:

```powershell
.\build.ps1            # builds build\war-native.exe (with embedded icon)
.\build.ps1 -Gui       # builds window-only build\Warcraft-Coop-v0.2.1.exe (with embedded icon)
.\build-tests.ps1      # runs core unit/integration tests against your DATA\ folder
```

## Running

Place `DATA\` and `DRIVERS\` next to the executable (or pass the path as the first argument) and run `Warcraft-Coop-v0.2.1.exe`. Saves and `native-settings.cfg` are written to `saves\`.
