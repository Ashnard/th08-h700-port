# H700 handheld port (Touhou 8: Imperishable Night)

Release source archive: `th08-2.1-source.tar.gz` (`git archive` of the `english`
branch at release documentation commit
`79fce0d31e62727be20b3185907d0f26aceb2c45` following tag `v2.1`; game code is
tag `v2.1`, no game data or generated `english/` tree).

This branch (`english`) adds an Anbernic H700 / RG35XX H handheld port to the
upstream [N0zoM1z0/th08](https://github.com/N0zoM1z0/th08) native 64-bit Linux port,
plus an optional native Touhou Patch Center English translation layer. The current
release is **2.1**, based on the Japanese 1.0 beta 3 port (`h700-port`, tag
`v1.0-beta3`) and upstream tag `v0.2.2-linux-64bit`
(`383e318c278b615e1918b8f59726a4427b3bb6af`). See [ENGLISH.md](ENGLISH.md) for the
translation layer.

The upstream reconstruction itself is unchanged. The H700-specific renderer, input,
font handling, packaging sources and fixes live in this branch; see
[BUILDING.md](BUILDING.md) for the exact build and package layout.

## What the H700 port adds

- **Native OpenGL ES 3 renderer** (`src/modern/linux/d3d8_gles.cpp`,
  `gles_compat.cpp`, `gles_compat.hpp`) selected with `-DTH08_GLES3=ON`. The existing
  desktop-OpenGL compatibility backend remains unchanged for non-GLES3 builds.
  The GLES path renders at 640×480 into an FBO and presents with an upright
  `glBlitFramebuffer` (or the tagged-quad fallback), letterboxing to a 4:3 image on
  non-4:3 drawables. The compatibility layer collects TH08's CPU-transformed
  immediate-mode calls into a streaming VBO/VAO drawn by one GLSL ES 3.00 shader and
  emulates the used fixed-function state: texture-stage RGB/alpha select/modulate/replace
  and texture factor, alpha test, linear vertex fog, texture filtering/wrap (clamped to
  `GL_CLAMP_TO_EDGE` on ES) and blend/depth/scissor/viewport.
  `GlesCompat::Shutdown()` deletes the shader program, VAO and VBO
  before `LinuxDevice` deletes its SDL GL context, so SDL context recreation on the
  device initializes fresh objects instead of reusing stale GL names (the first device
  test hit `GL_INVALID_VALUE` on every draw after the context transition).
- **Tracked GL state safety.** GLES has no `glPushAttrib`/`glPopAttrib`; the
  compatibility helpers are no-ops. `FlushBackbuffer` and `Present` now snapshot and
  restore `GlesCompat::State` instead of leaving `GL_REPLACE`, disabled alpha/fog or
  texture state behind for following game draws.
- **Cached text and glyph rendering.** `CreateFontA` caches loaded faces by
  path/size/weight, glyphs are cached per character, and the bundled
  `fonts/NotoSansJP-Regular.ttf` (or optional `fonts/msgothic.ttc`) is resolved
  directly in the game directory. `AsciiManager`'s shared inline definition stays at
  `-O0`, while `TitleScreen.cpp` is compiled at `-O2` with `TH08_H700_OPT_GAME=ON` for
  the loading/menu paths. PBG/LZSS decoding and the hot gameplay TUs are at `-O2`.
- **Optional Fontconfig.** `TH08_USE_FONTCONFIG` defaults to `ON` for upstream desktop
  builds; the H700 release is built with `-DTH08_USE_FONTCONFIG=OFF`, so it has no
  `libfontconfig.so.1` load-time dependency. The bundled Noto font is always found
  directly; `fonts.conf` is kept for Fontconfig-enabled builds.
- **Correct controller mapping and clean exit.** `th08.ini` maps south face (`b`) to
  shoot (`z`), east face (`a`) to bomb (`x`), faces/L1 to focus/skip, Start and
  Back/Select to Escape (`esc`), and Guide to F12; both the D-pad (`up`/`down`/`left`/
  `right`) and left analog stick (`left_analog = arrow_keys`) move. The direct SDL
  controller path in `linux_compat.cpp` maps A/B/X/Y to shoot/bomb/focus/skip,
  combines D-pad buttons and left-stick axes (deadzone 8000, ~25%) for movement, and
  maps Start/Back/Guide to the same clean-exit logic. Menu (Guide)+Start (`F12+Esc`),
  native Back+Start/Guide+Start or a clean SDL_QUIT writes `th08.cfg` and exits
  through the game's normal shutdown.
- **Launcher support for NextUI's H700 layout.** `Touhou 8.sh` finds
  `/mnt/SDCARD/Emus/h700/PORTS.pak/PortMaster`, checks for the data/font files and
  keeps gptokeyb2's force-kill hotkey on L3. Clean packages include metadata
  and `screenshot.jpg` both at root and inside `th08/` so NextUI's `.ports/` layout
  and artwork scan both work.
- **Optional native English translation layer (2.0).** When an `english/` directory
  is present next to the binary, `FileSystem::OpenFile` / `OpenEnglishFile` override
  the matching archive resources (dialogue, endings, Music Room comments and images),
  `AnmManager::LoadTextureData` alpha-blends translated image overlays onto embedded
  ANM textures, and `EnglishTranslation` serves generated `ui.dat`, `spells.dat` and
  `spellcomments.dat` tables for UI, bombs, spell names/owners/comments and results.
  Dialogue/UI text is rendered with bundled Noto at 26 px via SDL_ttf, with 0.72
  horizontal compression and auto-fit for dialogue; the Japanese GDI path is used
  when `english/` is absent. No thcrap runtime is required. Deleting `english/`
  restores the Japanese 1.0 beta 3 behavior without a rebuild.
- **Upstream v0.2.2 sync.** All fixes through upstream tag `v0.2.2-linux-64bit` are
  included (ECL subroutine whole-context copy, runtime-sized resets/ECL position
  reads, LastWord replay label, retail state-ownership sync, literal/evidence
  repairs). `TH08_USE_FONTCONFIG=OFF`, static libstdc++/libgcc and the
  `TitleScreen` optimization are H700 package choices; the default upstream build
  options remain available.

## Changes in 2.1, 2.0, 1.0 beta 3 and beta 2

- **Replay-name overflow fix (2.1).** `ReplayManager::SaveReplay` copies at most
  8 bytes from the 9-byte result-screen name into the fixed 8-byte
  `ReplayData::playerName` field (file format unchanged), preventing
  `__strcpy_chk` aborts when saving a replay with a full 8-character name.
  Result-screen and title-screen replay list names are displayed with `%8.8s`.
  The diagnostic build marker is `th08-build: 2.1`; the binary differs from the
  replay-fix build only in the marker byte and ELF build-id.
- **English translation layer (2.0).** Optional pre-generated THPatch `lang_en`
  override tree for 32 dialogue files, 12 endings, Music Room comments, 222 spell
  cards (names, owners, two-line comments), menus/options/key-config/bombs/results and
  49 translated images; see [ENGLISH.md](ENGLISH.md). Score/replay `Catk` records
  keep the decrypted Japanese names and English names are applied at display time.
- **Dialogue/UI buffer and width fixes.** `Gui::RunMsg` and ending text buffers are
  enlarged and bounded for English lines; translated ANM textures use alpha-overlay
  blending so original characters and background artwork remain visible, and
  dialogue text uses 0.72 horizontal compression plus auto-fit to the 320 px box.
- **Left analog stick moves alongside the D-pad (beta 3).** `th08.ini` keeps
  `up`/`down`/`left`/`right` and `left_analog = arrow_keys`; the direct SDL path now
  also reads `SDL_CONTROLLER_AXIS_LEFTX`/`LEFTY` (8000 deadzone) and ORs each
  direction with the D-pad buttons. Either input works alone, and both can be mixed.
- **Replay/practice crash fix is in the packaged binary.** In
  `TitleScreen::OnUpdateReplayMenu`, the portable build compiles out the
  `for (i = 0; i < MAX_STAGES; i++)` rebasing loop, leaving `i` at 15 or 45 from the
  replay enumeration loops. The spell-card name sprite index `i + 2` then indexes
  past `resulttext.anm` and crashes in `SetSprite`. The portable branch now restores
  the loop post-condition (`i = MAX_STAGES`), so the index is `11` as intended.
- **Item ANM script guard retained.** `AnmLoaded::SetAndExecuteScriptByIdx` keeps the
  per-slot script-count side table and validates the index/pointer before executing a
  script, preventing the earlier item-subscript crash while staying out of the
  reconstructed struct layout.
- **Fontconfig is no longer a hard dependency** of the H700 package.
- **No GLIBC_2.35 floor.** The release binary's maximum required symbol version is
  `GLIBC_2.34`, matching the H700 BaseOS floor. `AsciiManager.cpp` deliberately stays
  at `-O0`: emitting its kept inline functions at `-O2` pulls in libstdc++
  `std::hypot` wrappers that require `hypotf@GLIBC_2.35`.
- **libstdc++/libgcc are linked statically** (`-static-libstdc++ -static-libgcc`), so
  the packages do not depend on the CFW C++ runtime libraries.

## Data and fonts

Supply your own Japanese Touhou 8 v1.00d files in the game directory:

- `th08.dat` (46,838,025 bytes)
- `thbgm.dat` (449,961,024 bytes)

Do not copy the original `th08.exe`; it is not needed at runtime. The clean packages
include `fonts/NotoSansJP-Regular.ttf` and its OFL licence. A `fonts/msgothic.ttc` file
is optional and takes priority when present. An optional `english/` folder enables the
English translation; delete or rename it to play in Japanese. The game creates
`th08.cfg`, `score.dat`, `backup/`, `replay/` and logs as needed.

## Controls

| Input | Action |
|---|---|
| D-pad / left stick | Move |
| South face (`b`) / `Z` | Shoot / confirm |
| East face (`a`) / `X` | Bomb / cancel |
| L1 / West face (`x`) / Left Shift | Focus |
| R1 / North face (`y`) / Left Ctrl | Skip dialogue |
| Start / Back/Select / Esc | Pause / menu |
| Menu (Guide) + Start | Exit cleanly and save `th08.cfg` |

Under gptokeyb2, physical `a` is the east/right face button and `b` is the
south/bottom face button; both Start and Back map to Escape. Direct SDL controller
input additionally recognizes Back+Start and Guide+Start as clean exit combinations
when the controller is visible to SDL. Physical keyboard `F12+Esc` is also handled.

## Known limitations

- Initial loading is still long (~30–40 s on the H700) due to the game's
  frame-gated preloading; the upstream PBG cache / preload-budget experiments were
  reverted and are not included.
- Menu/loading and dense spell-card sections may still dip below 60 fps. 1.0 beta 2
  and beta 3 add the upstream state fixes and `TitleScreen.cpp` optimization but make
  no claim of measured device frame-rate improvement yet.
- muOS/Knulli packages use the bundled KMSDRM/Wayland SDL2 stack and are not
  device-validated. NextUI/BaseOS 1.0 beta 2 was device-tested on an RG35XX H
  (BaseOS/NextUI 1.6.0) and reported working by the user.
- **The 2.0 English build was device-tested on an RG35XX H under BaseOS/NextUI 1.6.0
  by the user on 2026-12-19 and reported working; 2.1 adds the replay-name overflow
  fix on top of that build and updates the diagnostic marker to `th08-build: 2.1`.**
  1.0 beta 2 was also device-tested and reported working; 2.0 is based on 1.0 beta 3
  (direct SDL left-stick movement added to beta 2) and adds the optional English
  layer. Native audio-isolated Xvfb/Mesa GLES checks verified the English
  title/menu/options/key-config/Music Room/result screens, translated dialogue
  (including the longest 73-character line inside the 320 px box), image overlays
  and the Japanese fallback when `english/` is absent.

## Performance notes and historical experiments

- Measured 0.9b profile on RG35XX H: stable gameplay `calc≈2.5 ms`, `draw≈4 ms`,
  `present≈10 ms`; the menu was similar (`calc≈1.5 ms`, `draw≈3 ms`, `present≈11 ms`).
  `present` is dominated by the ~16.7 ms vsync wait rather than GPU work, and dense
  frames exceeded 16.7 ms by only a few ms; the initial loading transition showed
  `draw≈20–32 ms`.
- A `SDL_GL_SetSwapInterval(0)` experiment (`TH08_GLES_NO_VSYNC=1`, 0.9c) did not reduce
  present/swap time on this Mali/SDL stack, so it was reverted and is not present in
  current builds.
- A decompressed-PBG disk cache (`th08/cache`) and a preload-budget experiment (up to 8
  `ServicePreloadedAnims` entries per frame via `TH08_PRELOAD_BUDGET`, 0.9d/0.9e) were
  tested and reverted: loading is frame-gated (one ANM entry per frame, with `PreloadAnm`
  sleeping waiting for it) and per-entry work dominates, so neither changed the ~30–40 s
  load. Current releases do not include the cache, preload budget or no-vsync code.

## Credits and licence

- Original game: Team Shanghai Alice / ZUN. The game data and music are not
  distributed; supply your own Japanese v1.00d `th08.dat` and `thbgm.dat`.
- TH08 reconstruction and upstream portable 64-bit port:
  [N0zoM1z0/th08](https://github.com/N0zoM1z0/th08), MIT licence (KSS / N0zoM1z0 and
  contributors). See `LICENSE`.
- H700 GLES3 renderer and port changes: this branch, MIT.
- TH08 English translation and translated images: Touhou Patch Center
  `thpatch/lang_en` contributors, Creative Commons Attribution-ShareAlike 4.0
  International (CC BY-SA 4.0). See [ENGLISH.md](ENGLISH.md) and, in release
  packages, `licenses/TH08-English-NOTICE.txt` and
  `licenses/TH08-English-CC-BY-SA-4.0.txt`.
- Noto Sans JP Regular: SIL OFL 1.1.
- No game data or MS Gothic is redistributed in the clean packages.
