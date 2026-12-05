# Warcraft: Orcs & Humans — Warcraft - Forever (v0.1.2)

Native Win32/SDL2 C11 source port of *Warcraft: Orcs & Humans* (DOS CD v1.22h) with 2-player Campaign Co-op, LAN Skirmish, synchronized UDP Save/Load, and optional modern RTS gameplay enhancements (`GAMEPLAY: NEW`).

**No copyrighted game assets are included in this repository.** You must supply `DATA\` and `DRIVERS\` from your own legal copy of *Warcraft: Orcs & Humans* (DOS CD v1.22h, with patched `DATA.WAR` for the 5-button Multiplayer main menu).

## Features in v0.1.2

- **Single Player:** Full Human & Orc campaigns (briefings, FLIC cutscenes, objectives, victory/defeat EndScreen, statistics & rank, `Next Mission` / `Continue` / `Save` victory flow) plus Custom Game (`Set Race`, `Set Army`, `Set Map`).
- **Co-op Campaign (`Multiplayer -> Coop Game`):** Play all 12 Human and Orc campaign missions in 2-player UDP lockstep (`17771` / `17772`), with dual selection colors (P1 Green, P2 Cyan) and active AI opponents.
- **LAN Skirmish (`Multiplayer -> Network Game`):** Up to 4 slots (`P1`, `P2`, `AI 1`, `AI 2`), Team 1/2 alliances, 4 AI difficulties (`CLASSIC`/`EASY`/`NORMAL`/`HARD`), `Set Army`, `Set Map` (all 21 MP maps), `vs AI` solo mode, and UDP lockstep (`17773` / `17774`).
- **7-Slot Save/Load (SP & MP):** Main Menu `Load existing game`, in-game `F10 -> Save/Load`, Victory dialog `Save`, and Host Lobby `Load` (transfers saved state over UDP with FNV-32 verification).
- **`GAMEPLAY: NEW` & QOL (separately toggleable from `CONTROLS: CLASSIC/NEW`):**
  - 15-item building production queue with 100% cancel refund & semi-transparent global production bar below the top HUD.
  - Live per-minute Gold/Lumber income (`+<n>/m`) on the top resource bar, Food counter (`used/cap`) with roast-meat icon, and configurable Pop Limit (`25/50/100/150/200/OFF`).
  - Shift-queued unit orders, control group badges (`1..4`), singleplayer `P` pause, single-miner gold mine queue with optimal worker overlay, pixel-smooth camera scrolling, attacker fog reveal, and unfinished building fog gating.
- **Controls & Audio:** Switchable `NEW` (default modern RTS: LMB drag box, RMB orders, Shift additive, Ctrl+1..4 groups, wheel scroll) and `CLASSIC` controls, 12-channel audio mixer + XMIDI music (`winmm` + OPL2 fallback), 5-step speed (`5..100`, `30 (NORMAL)`), and persistent `native-settings.cfg`.

## Building (Windows / MinGW-w64 + SDL2)

Set `OPENCODE_TOOLCHAIN` (or `MINGW_GCC` and `SDL2_DIR`), then run:

```powershell
.\build.ps1            # builds build\war-native.exe
.\build.ps1 -Gui       # builds window-only build\Warcraft-Coop-v0.1.2.exe
.\build-tests.ps1      # runs core unit/integration tests against your DATA\ folder
```

## Running

Place `DATA\` and `DRIVERS\` next to the executable (or pass the path as the first argument) and run `Warcraft-Coop-v0.1.2.exe`. Saves and `native-settings.cfg` are written to `saves\`.
