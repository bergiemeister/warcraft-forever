# Warcraft Orc & Humans Forever (v0.4)

Native Win32/SDL2/Vulkan C11 source port of *Warcraft: Orcs & Humans* (DOS CD v1.22h) with Online & LAN 2-player Campaign Co-op, Online & LAN Skirmish, a lightweight Docker/C11 UDP Relay Server (`Server/`), synchronized UDP Save/Load, Vulkan presentation (`OFF` / `INTEGER` / `SHARP`), optional 16:9 ingame widescreen & 2x zoom (`GRAPHICS: NEW`), and optional modern RTS gameplay enhancements (`GAMEPLAY: NEW`).

**No copyrighted game assets are included in this repository.** You must supply `DATA\` and `DRIVERS\` from your own legal copy of *Warcraft: Orcs & Humans* (DOS CD v1.22h, with patched `DATA.WAR` for the 5-button Multiplayer main menu).

## Features in v0.4

- **AI Economy, Pathfinding, Formations & Gameplay Polish (`v0.4`):**
  - **Difficulty-Aware AI Gold Mines & Fair Economy (`CLASSIC` / `EASY` / `NORMAL` / `HARD`):** `CLASSIC` preserves 1994 script resources & behavior; `EASY`/`NORMAL`/`HARD` check reachable mines via 8-way BFS, deterministically place missing mines (`18k`/`30k`/`45k`), and operate without cheat resources (Hard AI saturates mines to `optimal`, replaces lost workers immediately, builds Lumber Mills near distant forests, and switches to explored mines upon depletion).
  - **Automatic Faster Town Hall Drop-Off & Queue-Free Mine Optimal:** Newly built Town Halls automatically become the resource drop-off point when faster by road-aware travel time (`find_depot_for()` + `on_depot_completed()`), updating `war_sim_mine_worker_stats()` (`(round_trip_ticks + 24) / (WAR_SIM_HARVEST_TICKS + 11)`). Workers queue strictly by distance & wait time without cutting or zero-wait gold, and keep a `+4 px` right-hand lane both on roads (`+15%` speed, `prefer_roads = 2`) and while harvesting/returning.
  - **Large-Army Collision & Yielding (`depth <= 5`):** Allied standing/stop/guard units ripple-yield outward simultaneously (`yield_step_blocked_at()`), while moving units & workers squeeze forward through allies (`allied_only_blocked_at()`) instead of ping-ponging or trapping center units.
  - **Formations, Caster Sight & Build Rules:** Improved `LINE`/`SPREAD`/`BOX` formations (`BOX` places all ranged/casters inside the center core shielded by melee), caster sight >= full attack range including diagonals (`Conjurer`/`Warlock` `11x11`, `Cleric`/`Necrolyte`/`Daemon` `9x9`), bridge placement block (`0x0010` / `0x03dc`) for roads/walls/buildings, 14-tile wall radius + radius-2 wall sight (`WALL` chunk), Town Hall in `Build Advanced` (swapped with Tower slots 3/4), last Town Hall demolish guard, ingame difficulty lock, `F1` help removal, 1-press `ESC` cutscene skip, Co-op group locks (`CGRP` + `Shift+1..4`), Food HUD warning colors, `56x38` formation button, and separate `key_scroll_speed` (`Shift+Arrows` 2x).

## Features in v0.3.3

- **Army Control, Pathfinding, Economy & QoL (`v0.3.3`):**
  - **40-Unit Selection & `8x5` Group Roster:** Raised max selection limit in `GAMEPLAY: NEW` to `40` (`WAR_SIM_MAX_SELECTED = 40`), with `0.5`-tile overlap (`8 px` half-tile spacing), `50+`-unit performance optimization (`tick_mobile_idx`, `tick_penalty`, 8-tick `path_ttl` cache), and idle ally yield-and-return when pulling an inner unit out of a group.
  - **3 Group Formations Submenu (`FRM` / `F` -> `LINE [1]`, `BOX [2]`, `SPREAD [3]`):** Compact command-panel submenu (`0x39`) with Line, protected-ranged Box, and anti-splash Spread formations persisted via `FORM` save chunk.
  - **Worker Road Preference & `1.6x` Road Speed:** Workers strongly prefer paved roads (`6`/`8` vs `15`/`21` off-road) and move at `1.6x` speed on roads (`10` vs `16` ticks/tile), with `war_sim_mine_worker_stats()` reflecting the exact road/off-road travel time for optimal mine saturation.
  - **Line-Drag Road & Wall Building, Direct Demolish Bomb & Auto-Explore:** Drag LMB lines for Roads & Walls (clearing own units off build tiles), custom Bomb pixel-art icon on `WAR_COMMAND_DEMOLISH` (works directly on selected buildings or `Delete`), `E` Auto-Explore, clickable Idle Worker indicator + `TAB`, `CTRL + LMB` Team Ping (`MP_NET_PKT_PING`), `()` upgrade effect tooltips (`661` localization entries), and Cleric auto-heal without AI (`>= 3` mana).
  - **Co-op Permissions, Match Epoch & SP Speed Hotkeys:** In-lobby & in-game **Co-op Unit Permissions** (`UI_STATE_COOP_ROLES` for `WORKERS`/`MELEE`/`RANGED`/`CASTERS`/`BUILDINGS`), Co-op `match_epoch` restart desync protection, compact `152x136` in-game Quit dialog, and Singleplayer `Num +` / `Num -` speed control.
  - **Audio, MIDI & Save Stability:** Decoupled Windows MIDI volume from waveOut SFX, bounded SFX mixer (`<= 4` active channels, `~72 ms` dedup, `1/sqrt(n)` multi-channel normalization so large battles obey `Master x Sounds` without clipping), and expanded `.sav` slot unit payload to `64 KB` (`0x1c20eu`, backwards-compatible with legacy saves) fixing post-victory `SAVE FAILED` in large missions.

## Features in v0.3.2

- **Co-op Gameplay, Pathfinding & Production Fixes + QOL (`v0.3.2`):**
  - Raised `WAR_SIM_MAX_UNITS` to `512` with dead/corpse slot reuse (`alloc_unit_slot()`), fixed `0x35` wall placement/blocking/damage, fixed Kennel (`0x2c/0x2d`) & Tower (`0x26/0x27`) spell research rows & Orc tooltips, and added stationary AI guard mode when the AI has no base.
  - Added octile A* pathfinding (`next_path_step_ex`), gold mine bottom-entrance routing (`(mine->tx + 1, mine->ty + 3)`), multi-row tactical group formations, Spearman target-switch facing rotation, exact `DATA.WAR` (`0xd6`) animations (Catapult/Warlock/Skeleton/Archer/Spearman), and idle auto-cast for Cleric Heal & Necrolyte Raise Dead.
  - Added shared player gold pool (`WarSim.gold[5]` + `PLGL` save chunk) for no-Town-Hall missions, campaign unlock persistence (`unlocked_human`/`unlocked_orc`), `EndScreen` relay keepalives/net pump, synced `F12` debug gold/lumber/win, and reliable Co-op partner restart handshake.
  - Added **32-unit selection** (`7x5` HUD grid), **overhead HP & Mana bars** + **multi-select Mana bars**, **+10% speed on roads**, **Lumber Mill drop-off**, and **Co-op colored global production queue** (P1 Green / P2 Cyan) with **click-to-cancel**.

## Features in v0.3.1

- **2-Step Multiplayer Menu & Online Multiplayer (`Server/`, `src/war_net.c`, `src/war_mp_ui.c`, `src/host.c`):**
  - **LAN vs Online First:** `Multiplayer` first asks whether to play over **LAN** or **ONLINE**, then selects **Co-op Campaign** or **Skirmish** (plus **Ranked (Soon)** under Online), so both Co-op and Skirmish work seamlessly over LAN and Internet.
  - **Transparent UDP Relay & Room Browser (`WAR_RELAY_DEFAULT_PORT = 25566`):** Connects in the background without exposing server IPs in the UI or settings; supports Public Rooms (mode-filtered list) and Private Rooms (6-character room codes), NAT-rebind, 4s keepalives, and clean peer-disconnect handling.
  - **Self-Contained `Server/` Folder:** Includes `war_relay_server.c`, `war_relay_proto.h`, `Dockerfile`, `docker-compose.yml`, `install-docker.sh`, and `README.md` for one-step Ubuntu Docker deployment (`build.ps1` bundles `Server/` into `build/Server/`).
- **Modernized Multiplayer Hub, Co-op & LAN Skirmish Lobbies (v0.3):**

- **Modernized Multiplayer Hub, Co-op & LAN Skirmish Lobbies (`src/war_mp_ui.h/.c`, `src/war_input.h/.c`, `src/host.c`):**
  - **640x400 Compact Refresh over Warcraft Artwork:** Keeps the original Warcraft banner/stone backdrop (`0x104` + `0xf5`) behind translucent gold-framed panels, compatible with `OFF` / `INTEGER` / `SHARP` Vulkan scaling.
  - **Player Names (`NAME:`):** Editable and persisted player name in the Multiplayer Hub (`settings.cfg` `player_name=`), synced over UDP (`HELLO`/`WELCOME`/`START`/`CLIENT_PREFS`) and shown in lobby cards, lobby chat, and ingame HUD badges instead of `P1`/`P2`.
  - **Live Minimap Previews (`war_mp_map_preview_load`):** Real-time 64x64 terrain, gold mine, and starting position previews for every Co-op campaign mission and LAN Skirmish map (plus Random).
  - **Auto-Host, Port `25565`, Chat & 10s Ready Countdown:** Entering Co-op or LAN Skirmish automatically starts hosting on UDP `25565` (`SO_EXCLUSIVEADDRUSE`); lobby chat supports `SDL_TEXTINPUT` (`[T]` / click), announces all Host setting changes (`[SYS] HOST SET ...`), blocks Start unless all players are Ready (`Need Ready`), and automatically runs a 10-second start countdown once all players are Ready (cancelling immediately if anyone un-readies or settings change).
  - **Host Gameplay Options & Ingame Lock:** Host-only `Options` button inside Co-op & LAN lobbies syncs Speed, Pop Limit, and Gameplay Mode (`NEW`/`CLASSIC`) and locks them ingame for all players (`GAMEPLAY (LOCKED)`).
  - **Co-op Cutscene Briefing, Objectives Sync, `P` Pause & Synced Restart:** Co-op launches into the animated mission briefing cutscene followed by a synchronized Mission Objectives screen showing both players' `Start Mission` readiness; `P` toggles lockstep pause (`WAR_ORDER_PAUSE`, Co-op only, opening menus/options never pauses Co-op/LAN); ingame `Restart` requests partner approval (`ACCEPT` / `DECLINE`) and restarts both players with a shared seed and 5-second pause countdown (`RESTARTING IN 5...`).
  - **LAN Skirmish 4-Slot Roster (`Open` / `AI` / `Closed`):** Configurable slot modes, `T1..T4` teams for every slot (including AI), individual 4-level AI difficulty per AI slot (`CLASSIC`/`EASY`/`NORMAL`/`HARD`), and strict P2 self-selection (Host cannot alter connected P2's race/team).
- **Vulkan Renderer & Scaling Modes (`SCALE: OFF / INTEGER / SHARP`):**
  - Encapsulated Vulkan 1.0 presenter via `SDL_Vulkan_CreateSurface` (portable across Windows & Linux, embedded SPIR-V 1.0 shaders, swapchain resize handling, automatic SDL software fallback).
  - `OFF` (default) uses `VK_FILTER_NEAREST` with standard aspect-fit / 16:9 viewport; `INTEGER` computes exact integer `scale = max(1, min(floor(w / base_w), floor(h / base_h)))` centered in swapchain pixels (adapting 16:9 width cleanly e.g. `768x400 -> 3840x2000` at 4K); `SHARP` uses a Vulkan Sharp-Bilinear fragment shader (`war_vk_frag_sharp_spv` with `min(vp / tex, 1.75)`) for crisp pixel blocks with subpixel edge antialiasing.
  - **`MODE: NEW / CLASSIC`**, **`BORDERLESS`** default display mode, **Resolution Dropdown up to 4K (`3840x2160`)**, **Ingame-only 16:9 Widescreen**, and **2x Mouse-Wheel Zoom** (`100%`–`200%`).
- **JSON Localization (`localization/`):** `579` structured entries across `en.json`, `translation_template.json`, and `de.json`.
- **Single Player, Co-op, LAN & Audio:** Full Human & Orc campaigns with full intro & briefing voiceovers, Custom Game, 7-slot SP/MP UDP Save/Load, `GAMEPLAY: NEW` (12-unit selection, double-click type select, rally points, 15-item queue, global production bar, live `+/m` income, pop limit, building keybindings, scroll speed), and 12-channel audio + XMIDI music.

## Building (Windows / MinGW-w64 + SDL2)

Set `OPENCODE_TOOLCHAIN` (or `MINGW_GCC` and `SDL2_DIR`), then run:

```powershell
.\build.ps1            # builds build\war-native.exe, build\uninstall.exe, build\Warcraft-BYOA-Installer.exe
.\build.ps1 -Gui       # builds window-only build\Warcraft Orc & Humans Forever.exe, build\uninstall.exe, build\Warcraft-BYOA-Installer.exe, and self-contained build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe
.\build-tests.ps1      # runs core unit/integration tests against your DATA\ folder
.\build-beta.ps1       # builds parallel public BYOA package + standalone Beta (both include Setup.exe, no ZIP files)
```

## Bring Your Own Assets (BYOA) Setup & Uninstaller

`Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe` (and `Warcraft-BYOA-Installer.exe`) are native Windows GUI wizards (no console window; CLI automation also supported) containing **zero copyrighted Blizzard files**. They detect, validate, and set up *Warcraft Orc & Humans Forever* from your legal **GOG**, **Battle.net**, or **DOS CD v1.22h** copy:

- **Integrate cleanly into Original Game Directory (Recommended / `--mode integrate`):**
  Installs all port files cleanly into `<OriginalDir>\Warcraft Forever\` (plus `<OriginalDir>\Play Warcraft Forever.bat` and `<OriginalDir>\Uninstall Warcraft Forever.bat`), writes a 5-button patched `DATA\DATA.WAR` copy inside `Warcraft Forever\DATA\`, links the untouched original `DATA\*.WAR` + `DRIVERS\*` via `byoa-assets.cfg`, and registers `Warcraft Orc & Humans Forever` in per-user Windows Uninstall (`HKCU`). Original files in `<OriginalDir>` are **never modified or deleted**.
- **Standalone Directory (`--mode standalone`):**
  Copies all 40 `DATA\*.WAR` + 19 `DRIVERS\*` + port files into a separate folder and patches `DATA\DATA.WAR`.
- **Manifest & Uninstaller (`uninstall.exe` / `Uninstall Warcraft Forever.bat` / `--uninstall`):**
  Every installation records a SHA-256 manifest (`.byoa-manifest.json`, v2) and backs up any pre-existing colliding files to `.byoa-backup\`. Running `uninstall.exe` (or `Uninstall Warcraft Forever.bat` or `Setup.exe --uninstall --target "<dir>"`) cleanly removes only installer-added files, restores backups, removes the `HKCU` Uninstall entry, preserves or optionally purges `saves\`, and leaves original Warcraft files 100% untouched.

GUI Wizard (double-click `Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe` without arguments) or CLI options:
```powershell
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe --verify-payload
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe --list
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --target "C:\GOG Games\Warcraft Orcs & Humans" --dry-run --verbose
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe --source "C:\GOG Games\Warcraft Orcs & Humans" --target "C:\GOG Games\Warcraft Orcs & Humans" --mode integrate
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe --uninstall --target "C:\GOG Games\Warcraft Orcs & Humans" --yes
```

Supported flags: `--source` (`-s`), `--target` / `--output` (`-t` / `-o`), `--mode` (`-m`: `auto|integrate|standalone`), `--auto` (`-a`), `--list` (`-l`), `--dry-run` (`-n`), `--force` (`-f`), `--no-patch`, `--no-launcher`, `--uninstall`, `--purge-saves`, `--yes` (`-y`), `--verify-payload`, `--quiet` (`-q`), `--verbose` (`-v`), `--help` (`-h`).

## Running

Run `Warcraft-Orc-and-Humans-Forever-Setup-v0.7.1.exe` (or `Warcraft-BYOA-Installer.exe`), then launch `Play Warcraft Forever.bat` or `Warcraft Orc & Humans Forever.exe`. Saves and `native-settings.cfg` are written to `saves\`.
