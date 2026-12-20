# TH08 H700 port — progress and validation status

## Current status

- **Current release:** 2.1 English in workspace `releases/th08-2.1/`; earlier
  releases `th08-0.8`, `th08-1.0-beta`, `th08-1.0-beta2` (user-tested working on
  RG35XX H / NextUI 1.6.0), `th08-1.0-beta3` and `th08-2.0` remain unchanged.
- **Repository:** branch `english`; annotated tag `v2.1`
  (`3361593c0d0329de8a96c02924fd6916e670046f`, code commit
  `8315933ce61b98c750a803ea22658bfb8ba68062`; replay-name fix commit
  `4cf0741c1c44ef4bd8912785c7b1c19ce7e36d78`); release source archive is from
  release documentation commit `79fce0d31e62727be20b3185907d0f26aceb2c45`
  following tag `v2.1`. Upstream base:
  `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`
  (`383e318c278b615e1918b8f59726a4427b3bb6af`); Japanese baseline `h700-port`
  tag `v1.0-beta3`.
- **Source archive:** `th08-2.1-source.tar.gz` from the release documentation
  commit; no game data and no generated `english/` tree.
- **Binary:** `th08.aarch64`, 1,506,968 bytes, ELF64 AArch64 PIE, max
  `GLIBC_2.34`, marker `th08-build: 2.1`, SHA-256
  `cf577367c5f60b195bf805a6a34822a7430916e53bbc29bf31bc65cb642ac61f`.
  The 2.1 rebuild differs from the previous replay-fix build
  (`c719c96270736bcb9949d4d7ec54f61815954a59e569b6a58880f7a798baf6b3`) only
  in the version marker byte and ELF build-id.
- **Device validation:** **the 2.0 English build was device-tested on an RG35XX H
  under BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working.**
  The 2.1 release adds the replay-name overflow fix on top of that build; the
  muOS/Knulli package is **not device-validated**.

## Implemented features (2.1, 2.0 and retained 1.0 beta 3/beta 2 work)

- 2.1 replay-name overflow fix: `ReplayManager::SaveReplay` copies at most 8
  bytes from the 9-byte result-screen name into the fixed 8-byte
  `ReplayData::playerName` field (file format unchanged); result-screen and
  title-screen replay list displays are bounded with `%8.8s`. Diagnostic build
  marker is `th08-build: 2.1`.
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
| `th08-2.0` | Superseded English release; **device-tested working** | Device-tested on RG35XX H / BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working. Native audio-isolated Xvfb/Mesa GLES checks verified English menus/help, Music Room, results, translated overlays, dialogue (including 73-character stress line inside 320 px box) and Japanese fallback with `english/` absent. muOS/Knulli not device-validated. Folder remains unchanged. |
| `th08-2.1` | Current English release | Adds the replay-name overflow fix in `ReplayManager::SaveReplay` and bounded `%8.8s` replay-name displays, plus the `th08-build: 2.1` marker. Rebuilt from the 2.0 source plus the fix; differs from the fix build only in the marker and ELF build-id. 2.0 device test applies to the retained code; muOS/Knulli not device-validated. |

## Known limitations / backlog

- Initial loading is still long (~30-40 s on H700) because preloading is
  frame-gated in the game; prior PBG cache/preload-budget experiments were
  reverted and are not included.
- Menu/loading and dense spell-card sections may dip below 60 fps; 2.0/2.1
  includes the `TitleScreen.cpp` optimization and upstream state fixes but
  makes no claim of measured device frame-rate improvement yet.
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
