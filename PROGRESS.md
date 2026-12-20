# TH08 H700 port — progress and validation status

## Current status

- **Current release:** 2.0 English in workspace `releases/th08-2.0/`; earlier
  releases `th08-0.8`, `th08-1.0-beta`, `th08-1.0-beta2` (user-tested working on
  RG35XX H / NextUI 1.6.0) and `th08-1.0-beta3` remain unchanged.
- **Repository:** branch `english`; annotated tag `v2.0`
  (`258ece01cd5f3d41da141ee45cb09a6800332ff3`, code commit
  `336fb9ea07e9eef9c0e8e5a7877599756a6e35dc`); release source archive is from
  documentation commit `095e1db184556eec7d5b3ab395946dd196aa7986` (game code
  identical to tag `v2.0`; later branch commits are docs-only). Upstream base:
  `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`
  (`18137770b586835af4c5d4fcc7f51497b240e51c`); Japanese baseline `h700-port`
  tag `v1.0-beta3`.
- **Source archive:** `th08-2.0-source.tar.gz` from the release documentation
  commit; no game data and no generated `english/` tree.
- **Binary:** `th08.aarch64`, 1,511,088 bytes, ELF64 AArch64 PIE, max
  `GLIBC_2.34`, marker `th08-build: 2.0`, SHA-256
  `50357be827c514ca2c6d3470701c368cfe2e4c704cc2ea1643b76a681d5f7ebf`.
- **Device validation:** **the 2.0 English build was device-tested on an RG35XX H
  under BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working.**
  The muOS/Knulli package is **not device-validated**.

## Implemented features (2.0 and retained 1.0 beta 3/beta 2 work)

- Native H700 aarch64 SDL2/OpenGL ES 3 port (`TH08_GLES3=ON`): 640×480 FBO
  rendering with upright `glBlitFramebuffer`/tagged-quad presentation and 4:3
  letterboxing; streaming VBO/VAO shader compatibility layer;
  `GlesCompat::State` snapshot/restore around `FlushBackbuffer`/`Present`;
  context teardown before GL context recreation; cached fonts/glyphs and direct
  resolution of `fonts/NotoSansJP-Regular.ttf` (optional `fonts/msgothic.ttc`
  takes priority) without a Fontconfig runtime dependency.
- Controls/clean exit: `th08.ini` maps south face (`b`) shoot/Z, east face (`a`)
  bomb/X, faces/L1 focus/skip, Start/Back Escape, Guide F12; direct SDL mapping
  + clean exit on Guide+Start, Back+Start or F12+Esc; D-pad and left analog
  stick (`left_analog = arrow_keys`, deadzone 8000) both move and can be mixed.
- Replay/practice crash fix (`i = MAX_STAGES` in
  `TitleScreen::OnUpdateReplayMenu`), upstream v0.2.2 portable runtime/state
  fixes, item ANM script guard, static libstdc++/libgcc, clean shutdown saving
  `th08.cfg`/score/logs, NextUI H700 launcher fallback and tracked packaging
  sources.
- Optional native English translation layer, no thcrap runtime: `english/`
  overrides archive/external resources via `FileSystem::OpenEnglishFile` and
  embedded ANM textures through alpha-blended overlays; `EnglishTranslation`
  serves generated `ui.dat`, `spells.dat` and `spellcomments.dat` with compiled
  Japanese fallbacks. Covered content: 32 dialogue files, 12 endings,
  `sprt/musiccmt.txt`, 222 spell-card names/owners/two-line comments, menus/
  options/key config/spell-practice/Last Word/result/stats/bombs/characters/
  difficulty/Music Room labels and 49 translated images. Removing `english/`
  restores Japanese 1.0 beta 3 behavior.
- English text rendering: SDL_ttf bundled Noto at 26 px, auto-fit, outline/
  shadow, CP932 fallback; `AnmManager::DrawDialogueText` 0.72 horizontal
  compression for 320 px dialogue sprites with full vertical glyph fit; English
  digits/Music Room labels; enlarged/bounded GUI and ending text buffers.
- Generator: `tools/th08_english.py` + `tools/th08_pbgz.py` (pure Python 3
  stdlib) read `th08.dat` (PBGZ/LZSS + entry decryption) and apply THPatch
  `.jdiff` with native msg08/ending patchers; all 2,325 message jdiff lines and
  548 ending jdiff lines present in generated files. Generated tree (97 files)
  is git-ignored and excluded from source archives; clean packages ship it with
  CC BY-SA 4.0 notices.

## Validation history

| Release | Status | Notes |
|---|---|---|
| `th08-0.8` | Early beta | Pre-replay/practice fix / upstream sync; folder unchanged. |
| `th08-1.0-beta` | Early beta | Predates replay/practice fix and upstream sync; folder unchanged. |
| `th08-1.0-beta2` | Superseded; user-tested working | Device-tested on RG35XX H / BaseOS/NextUI 1.6.0 and reported working; included upstream v0.2.2 fixes, Fontconfig-less H700 build, GL state restore, corrected controller mapping, replay/practice fix. |
| `th08-1.0-beta3` | Superseded | Adds direct SDL left-stick movement alongside D-pad; native checks passed; superseded by 2.0. |
| `th08-2.0` | Current English release; **device-tested working** | Device-tested on RG35XX H / BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working. Native audio-isolated Xvfb/Mesa GLES checks verified English menus/help, Music Room, results, translated overlays, dialogue (including 73-character stress line inside 320 px box) and Japanese fallback with `english/` absent. muOS/Knulli not device-validated. |

## Known limitations / backlog

- Initial loading is still long (~30–40 s on H700) because preloading is
  frame-gated in the game; prior PBG cache/preload-budget experiments were
  reverted and are not included.
- Menu/loading and dense spell-card sections may dip below 60 fps; 2.0 includes
  the `TitleScreen.cpp` optimization and upstream state fixes but makes no claim
  of measured device frame-rate improvement yet.
- muOS/Knulli package has not been device-validated.
- English text uses bundled Noto at 26 px auto-fitted into original sprite
  slots; long stats/result/spell-practice labels may look compact or slightly
  tight compared with the original Aroania font. Dialogue glyphs use 0.72x
  horizontal compression to fit the 320 px box.
- Translated image overlays keep original Japanese text/artwork visible
  underneath English text by design so original character/background art is
  preserved.
- Device docs sync after docs-only updates must preserve user data and must not
  launch the transferred build.

## Release workflow after validation

Record new device results here and in release documentation. Fixes create a new
version folder and tag while prior release folders remain unchanged. Docs-only
updates can commit on `english`, rebuild/repack release documentation as needed,
refresh the Git bundle, and sync only changed files to the device preserving user
data without launching the transferred build.
