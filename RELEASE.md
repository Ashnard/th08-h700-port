# TH08 H700 release notes (2.0 English)

Current release: **2.0 English** — workspace folder `releases/th08-2.0/`.
- Repository: branch `english`; annotated tag `v2.0`
  (`258ece01cd5f3d41da141ee45cb09a6800332ff3`, code commit
  `336fb9ea07e9eef9c0e8e5a7877599756a6e35dc`); release source archive commit
  `095e1db184556eec7d5b3ab395946dd196aa7986` (game code identical to tag
  `v2.0`; later branch commits are documentation-only).
- Upstream base: `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`
  (`18137770b586835af4c5d4fcc7f51497b240e51c`); Japanese baseline `h700-port`
  tag `v1.0-beta3`.
- Earlier releases: `releases/th08-0.8/`, `1.0-beta/`, `1.0-beta2/`,
  `1.0-beta3/` (kept unchanged).
- Source archive: `th08-2.0-source.tar.gz` (no game data or generated `english/`
  tree).
- Release binary: `th08.aarch64`, 1,511,088 bytes, ELF64 AArch64 PIE, max
  `GLIBC_2.34`, marker `th08-build: 2.0`, SHA-256
  `50357be827c514ca2c6d3470701c368cfe2e4c704cc2ea1643b76a681d5f7ebf`.

## In the release folder
- Clean, publishable packages: `th08-nextui.zip` (NextUI/BaseOS; no bundled
  SDL2) and `th08-muos.zip` (muOS/Knulli; bundled SDL2 stack).
- `th08-2.0-source.tar.gz`, `README.md`, `VERSION`, `screenshot.jpg`,
  `SHA256SUMS.txt`.
- Internal test packages are local-only and are not included in the release
  folder.

## Changelog
- Added optional native THPatch `lang_en` English translation layer (no thcrap
  runtime): 32 dialogue files, 12 endings, Music Room comments, 222 spell-card
  names/owners/two-line comments, menus/options/key-config/spell-practice/Last
  Word/result/stats/bomb/Music Room labels and 49 translated images. Removing
  `english/` restores Japanese 1.0 beta 3 behavior.
- English text rendering with bundled Noto at 26 px, auto-fit, outline/shadow,
  CP932 fallback, 0.72 dialogue horizontal compression and full vertical glyph
  fit; enlarged/bounded GUI and ending buffers.
- Retained H700 port work from 1.0 beta 2/beta 3: native GLES3 renderer/FBO
  presentation/letterboxing, GL state restore, cached fonts, direct Noto
  resolution without Fontconfig, replay/practice crash fix, upstream v0.2.2
  runtime/state fixes, item ANM guard, D-pad plus left-stick movement and clean
  exit/config save.
- Device validation: 2.0 English was device-tested on an RG35XX H under
  BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working;
  muOS/Knulli is not device-validated.
- Known limits: initial loading is frame-gated (~30–40 s on H700); dense
  spell-card/menu sections may dip below 60 fps; translated image overlays keep
  original artwork visible with Japanese text underneath by design.

## User setup and documentation
See [README.md](README.md) for what to bring and NextUI/BaseOS/muOS/Knulli setup.
Build and toolchain details: [BUILDING.md](BUILDING.md); translation generator:
[ENGLISH.md](ENGLISH.md); port features/history: [H700_PORT.md](H700_PORT.md);
validation history and limitations: [PROGRESS.md](PROGRESS.md).
