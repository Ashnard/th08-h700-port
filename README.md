# Touhou 8: Imperishable Night — H700 port

H700 handheld port (`english` branch, release 2.1) for Anbernic H700 devices
(RG35XX H and related 640×480 H700 models). It builds on the `h700-port` 1.0
beta 3 port and upstream `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`, and adds an
optional native Touhou Patch Center English translation layer (no thcrap
runtime) alongside the native GLES3 H700 renderer. Release 2.1 is a targeted
fix release for replay-name overflow when saving or displaying replays with a
full 8-character name; all 2.0 features are retained.

![Touhou 8: Imperishable Night running on H700 in English](screenshots/h700-english.jpg)

## What you need to bring

- Your own Japanese **Touhou 8 v1.00d** game data: copy `th08.dat` and
  `thbgm.dat` into the `th08/` game folder.
- Do **not** copy the original `th08.exe`; it is not needed at runtime.
- Use the clean package for your platform: **`th08-nextui.zip`** for
  NextUI/BaseOS or **`th08-muos.zip`** for muOS/Knulli. Clean packages do not
  include game data, music or MS Gothic.

## Setup on NextUI / BaseOS

1. Download the clean **`th08-nextui.zip`** package.
2. Extract `Touhou 8.sh` and the `th08/` folder into
   `Roms/Ports (PORTS)/.ports/` (giving `.ports/Touhou 8.sh` and
   `.ports/th08/`).
3. Copy `Touhou 8.sh` to `Roms/Ports (PORTS)/Touhou 8.sh` so it appears in the
   Ports menu.
4. Copy your own Japanese v1.00d `th08.dat` and `thbgm.dat` into
   `Roms/Ports (PORTS)/.ports/th08/`.
5. Launch **Touhou 8** from the Ports menu.

## Setup on muOS / Knulli

1. Download the clean **`th08-muos.zip`** package (bundles the KMSDRM/Wayland
   SDL2 stack).
2. Copy `Touhou 8.sh` to `/roms/ports/`.
3. Copy the contents of `th08/` into `/roms/ports/th08/`.
4. Copy `th08.dat` and `thbgm.dat` into `/roms/ports/th08/`.
5. Launch **Touhou 8** from the Ports menu. The muOS/Knulli package is not
   device-validated.

## English language and fonts

English is enabled by the bundled `english/` folder in the clean package. Delete
or rename `th08/english/` to play with the original Japanese text/resources; no
rebuild is needed and no thcrap runtime is required. Bundled font is Noto Sans JP
in `fonts/` (SIL OFL 1.1); an optional `fonts/msgothic.ttc` takes priority for
the Japanese path. No Fontconfig runtime library is required. Keep the licence
notices in `th08/licenses/` when redistributing.

## Controls

| Input | Action |
|---|---|
| D-pad / left stick | Move |
| South face (`b`) / `Z` | Shoot / confirm |
| East face (`a`) / `X` | Bomb / cancel |
| L1 / West face (`x`) / Left Shift | Focus |
| R1 / North face (`y`) / Left Ctrl | Skip dialogue |
| Start / Back/Select / Esc | Pause / menu |
| **Menu (Guide) + Start** | **Exit cleanly and save `th08.cfg`** |

## Documentation

- [RELEASE.md](RELEASE.md) — release notes and changelog
- [PROGRESS.md](PROGRESS.md) — validation history and known limitations
- [BUILDING.md](BUILDING.md) — build and toolchain steps
- [ENGLISH.md](ENGLISH.md) — English translation layer and generator
- [H700_PORT.md](H700_PORT.md) — port features and history

## Credits and license

- Original game: Team Shanghai Alice / ZUN. Game data and music are not
  distributed.
- Upstream reconstruction and portable 64-bit port:
  [N0zoM1z0/th08](https://github.com/N0zoM1z0/th08) tag `v0.2.2-linux-64bit`.
  See the upstream README for upstream reconstruction documentation, history and
  credits.
- License: **MIT**, the same license as upstream. H700 port and reconstruction
  changes are MIT; see [LICENSE](LICENSE).
- English translation and translated images: Touhou Patch Center `thpatch/lang_en`
  contributors, CC BY-SA 4.0; see [ENGLISH.md](ENGLISH.md) and the release
  packages' `licenses/` notices.
- Noto Sans JP: SIL OFL 1.1 (bundled in release packages). Bundled runtime
  libraries retain their own licenses.
---

*AI disclosure: Parts of this H700 port's code, documentation, and release packaging were developed with assistance from AI coding agents under maintainer review and testing.*
