# Third-Party Notices & Legal Disclaimers

## Unofficial Fan & BYOA Project Disclaimer

**Warcraft Orc & Humans Forever** is an unofficial, non-commercial fan source-port
and co-op/multiplayer enhancement project. It is **not affiliated with, endorsed
by, or supported by Blizzard Entertainment, Inc.**

*Warcraft* and *Warcraft: Orcs & Humans* are trademarks or registered trademarks
of Blizzard Entertainment, Inc. All original game assets (`DATA\*.WAR`,
`DRIVERS\*`, `WAR.EXE`, audio, sprites, maps, and cinematics) remain the
copyrighted property of their respective owners and are **not** distributed with
this repository or its public BYOA installers. Players must supply assets from
their own legal copy of the game (GOG, Battle.net, or DOS CD v1.22h).

---

## Included & Referenced Components

### 1. coop-anything (MIT License)
- Origin: `cranebeaker/coop-anything`
- License: MIT License (`Copyright (c) 2026 cranebeaker and contributors`)
- Used for project architecture, BYOA/playbook methodology, and deterministic
  co-op sync design patterns.

### 2. Simple DirectMedia Layer (SDL2) (zlib License)
- Origin: https://www.libsdl.org/ (SDL2 2.32.10)
- License: zlib License (`Copyright (C) 1997-2025 Sam Lantinga <slouken@libsdl.org>`)
- Binary builds redistribute `SDL2.dll` unmodified under the terms of the zlib
  License:
  1. The origin of this software must not be misrepresented.
  2. Altered source versions must be plainly marked as such.
  3. This notice may not be removed or altered from any source distribution.

### 3. Vulkan 1.0 C ABI Definitions (`src/war_vk_abi.h`)
- Minimal clean C11 ABI declarations and SPIR-V 1.0 shader bytecode in
  `src/war_vulkan.c`, dynamically loading the system's Vulkan ICD loader at
  runtime (with automatic SDL software fallback).

### 4. Behavioral & Format Reference (`NSArtem/warcraft-i-decompile`)
- Used as a clean-room structural/behavioral reference for DOS CD v1.22h
  (`WAR.EXE`) resource IDs, scenario layouts, and game mechanics.
- Note: Upstream `warcraft-i-decompile` had no top-level `LICENSE` file at the
  time of reference; no verbatim decompiled DOS binaries or proprietary Watcom
  runtime objects are shipped here.

### 5. MinGW-w64 / WinLibs Runtime (Windows Builds)
- Built with WinLibs MinGW-w64 GCC (`x86_64-posix-seh-ucrt`), linking standard
  Windows system libraries (`winmm`, `ws2_32`, `gdi32`, `comctl32`, `ole32`,
  `shell32`, `uuid`).
