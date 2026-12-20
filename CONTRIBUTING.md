# Contributing to Warcraft Orc & Humans Forever

Thank you for helping improve this unofficial fan source port! Please keep the following rules in mind before opening an issue or pull request.

## 1. Strict Zero-Asset / BYOA Rule (Mandatory)

**Never commit, attach, or link copyrighted Blizzard Entertainment files.** This includes:
- Original game archives, executables, drivers, or media (`DATA\`, `DRIVERS\`, `WAR.EXE`, `*.WAR`, `*.MPQ`, `*.SMK`, `*.WAV`, `*.OGG`, `*.VOC`, `*.PAL`, `*.FLI`, `*.FLC`, `*.MDI`, `*.DIG`, `*.OPL`, `*.AD`, `*.BIN`, `*.CUE`, `*.sav`).
- Local test directories or user dumps (`OriginalInstalls/`, `local/`, `saves/`, `assets/classic/`, `assets/imported/`).
- Copyrighted Blizzard logos, key art, or extracted game icons/sprites.
- Any download scripts or URLs pointing to pirated or copyrighted game files.

All assets required to run the game must come solely from the user's own legal copy via the BYOA installer.

## 2. Code Style & Build Requirements

- Language standard: C11 (`-std=c11 -O2 -Wall -Wextra`). Keep builds warning-free.
- Do not hardcode user-specific absolute paths or personal data (`%USERPROFILE%` / relative paths only).
- Keep UI strings localized through `war_loc_get()` and update `localization/en.json`, `localization/de.json`, and `localization/translation_template.json` when adding UI text.

## 3. Verification Before Opening a PR

Run the test suite and GUI/BYOA build against your own local `DATA\` folder:

```powershell
.\build-tests.ps1 -DataDir "<path-to-your-local-warcraft-folder>"
.\build.ps1 -Gui
.\build-release.ps1 -Version "0.7.2"
.\build\Warcraft-Orc-and-Humans-Forever-Setup-v0.7.2.exe --verify-payload
```

Confirm `git status` shows no untracked assets, saves, `release/`, `Beta/`, or `build/` artifacts before committing. Public release packages must contain **only** the BYOA Setup Installer, docs, and checksums (never playable `Beta/` or `Game/` folders).

## 4. Reporting Bugs & Suggesting Features

Use the issue templates under `.github/ISSUE_TEMPLATE/` and include your game edition (GOG, Battle.net, or DOS CD v1.22h), build version, and steps to reproduce.
