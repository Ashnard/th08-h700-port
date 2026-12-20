# TH08 H700 release notes (2.1 English)

Current release: **2.1 English** — workspace folder `releases/th08-2.1/`.
- Repository: branch `english`; annotated tag `v2.1`
  (`3361593c0d0329de8a96c02924fd6916e670046f`, code commit
  `8315933ce61b98c750a803ea22658bfb8ba68062`; the replay-name overflow fix
  itself is commit `4cf0741c1c44ef4bd8912785c7b1c19ce7e36d78`). Upstream base:
  `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`
  (`383e318c278b615e1918b8f59726a4427b3bb6af`); Japanese baseline `h700-port`
  tag `v1.0-beta3`.
- Earlier releases: `releases/th08-0.8/`, `1.0-beta/`, `1.0-beta2/`,
  `1.0-beta3/` and `releases/th08-2.0/` (kept unchanged).
- Source archive: `th08-2.1-source.tar.gz` from `english` at release
  documentation commit `79fce0d31e62727be20b3185907d0f26aceb2c45` following tag
  `v2.1` (no game data or generated `english/` tree).
- Release binary: `th08.aarch64`, 1,506,968 bytes, ELF64 AArch64 PIE, max
  `GLIBC_2.34`, marker `th08-build: 2.1`, SHA-256
  `cf577367c5f60b195bf805a6a34822a7430916e53bbc29bf31bc65cb642ac61f`.

## In the release folder
- Clean, publishable packages: `th08-nextui.zip` (NextUI/BaseOS; no bundled
  SDL2) and `th08-muos.zip` (muOS/Knulli; bundled SDL2 stack).
- `th08-2.1-source.tar.gz`, `README.md`, `VERSION`, `screenshot.jpg`,
  `SHA256SUMS.txt`.

## Changelog
- **2.1:**
  - Fixed the replay-name overflow crash on H700. `ReplayManager::SaveReplay`
    now copies at most 8 bytes from the 9-byte result-screen name into the
    fixed 8-byte `ReplayData::playerName` field (file format unchanged), so
    saving a replay with a full 8-character name no longer trips
    `__strcpy_chk`. Replay list name display is bounded with `%8.8s` in
    `ResultScreen` and `TitleScreen`.
  - Bumped the H700 diagnostic build marker to `th08-build: 2.1`. The binary
    differs from the previous fix build only in the marker character and the
    ELF build-id; all gameplay and text-rendering code is unchanged.
  - The pre-generated `english/` translation tree, fonts and package layout are
    unchanged from 2.0.
- **2.0:** Added the optional native THPatch `lang_en` English translation
  layer (no thcrap runtime): 32 dialogue files, 12 endings, Music Room
  comments, 222 spell-card names/owners/two-line comments, menus/options/key-
  config/spell-practice/Last Word/result/stats/bomb/Music Room labels and 49
  translated images. English text rendering uses bundled Noto at 26 px,
  auto-fit, outline/shadow, CP932 fallback, 0.72x dialogue compression and full
  vertical glyph fit; GUI and ending buffers are enlarged and bounded.
  Retained H700 port work from 1.0 beta 2/beta 3: native GLES3 renderer/FBO
  presentation/letterboxing, GL state restore, cached fonts, direct Noto
  resolution without Fontconfig, replay/practice crash fix, upstream v0.2.2
  runtime/state fixes, item ANM guard, D-pad plus left-stick movement and clean
  exit/config save.
- Device validation: 2.0 English was device-tested on an RG35XX H under
  BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working; 2.1 is
  built from the 2.0 source plus the replay-name overflow fix. The
  muOS/Knulli package is not device-validated.
- Known limits: initial loading is frame-gated (~30-40 s on H700); dense
  spell-card/menu sections may dip below 60 fps; translated image overlays keep
  original artwork visible with Japanese text underneath by design.

## User setup and documentation
See [README.md](README.md) for what to bring and NextUI/BaseOS/muOS/Knulli setup.
Build and toolchain details: [BUILDING.md](BUILDING.md); translation generator:
[ENGLISH.md](ENGLISH.md); port features/history: [H700_PORT.md](H700_PORT.md);
validation history and limitations: [PROGRESS.md](PROGRESS.md).
