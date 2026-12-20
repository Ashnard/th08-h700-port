# TH08 English translation (branch `english`, release 2.1)

This branch brings the Touhou Patch Center English TH08 translation to the
native H700 port without requiring thcrap at runtime. It builds on the Japanese
1.0 beta 3 `h700-port` port; the H700 port code remains MIT and the translation
assets keep their own upstream licence (CC BY-SA 4.0).

## How it works

The port keeps loading the user's own Japanese v1.00d `th08.dat` and
`thbgm.dat`. When an `english/` directory is present next to the binary, it
overrides the matching resources from the archives:

```text
english/msg*.dat            English dialogue overrides (32 msg files)
english/end*.end            English ending scripts (12 end files)
english/sprt/musiccmt.txt   English Music Room comments
english/data/**/*.png       English ANM texture overlays (46 files, including
                            data/title/title02.png)
english/info*.jpg           English standalone images (3 files)
english/spells.dat          Enemy spell-card names by ID (222 entries)
english/spellcomments.dat   Spell-card owners and two comment lines by ID
english/ui.dat              Menu, option, key-config, spell-practice, result,
                            bomb, Music Room and stats labels
```

- `FileSystem::OpenEnglishFile` checks `english/<path>` (and a basename
  fallback) before opening archive entries. `FileSystem::OpenFile` uses it for
  non-external resources, and `AnmManager::LoadExternalTextureData` uses it for
  external textures, so messages, endings, Music Room comments and standalone
  images are replaced without modifying `th08.dat`.
- `AnmManager::LoadTextureData` alpha-blends a matching translated PNG overlay
  onto the embedded ANM texture at the original texture dimensions, keeping
  sprite boundaries from the original ANM. The embedded background artwork
  (including character portraits and stage/title art) stays visible under
  transparent pixels of the translated PNG, while the original Japanese text
  remains visible underneath the English overlay (the same intentionally
  preserved overlay style used by the TH06/TH07 ports).
- `EnglishTranslation` lazily loads `english/ui.dat`, `english/spells.dat` and
  `english/spellcomments.dat` and returns compiled-in Japanese fallbacks when
  the tables (or the whole `english/` folder) are absent. `EclManager`/
  `Spellcard` keep the decrypted Japanese `Catk` name in saved score/replay
  records for compatibility, while spell names, owners and comments are looked
  up by spell-card ID at display time. Bomb names, menu/option/key-config help,
  Music Room warnings/titles/comments, spell-practice labels, Last Word
  conditions, result/stats labels, character names and replay spell names use
  the same tables.
- In English mode text is rendered through SDL_ttf with the bundled Noto Sans JP
  font at 26 px, auto-fitted into the target sprite slot, with the original
  outline/shadow treatment. `AnmManager::DrawDialogueText` passes a 0.72
  horizontal compression for the 320 px dialogue sprites so even the longest
  translated lines fit while keeping the 26 px height and full vertical glyph
  fit. Non-UTF-8 strings fall back through a CP932 conversion. When `english/`
  is absent `EnglishTranslation::IsActive()` is false and the original GDI text
  path (and all original Japanese resources) is used unchanged, so the game
  behaves like the Japanese 1.0 beta 3 build.

If `english/` is absent, the game runs in Japanese. To play in Japanese from an
English package, delete or rename `english/` inside the game folder; no rebuild
is needed.

## Generating the override tree

The English tree is generated offline from the user's own `th08.dat` and the
THPatch `lang_en` patch data. The generated files are git-ignored and are not
included in the source archive; clean release packages ship a pre-generated
copy with attribution/licence notices.

```sh
python3 tools/th08_english.py \
  --game-dir "/path/to/Touhou 8 - Imperishable Night" \
  --patch-dir "/path/to/thcrap/lang_en-snapshot" \
  --out "/path/to/th08/english"
```

`--patch-dir` is a snapshot of `thpatch/lang_en` containing `th08/`,
`stringdefs.js` and `themes.js`. The 2.1 release keeps the same 2.0 workspace
snapshot dated 2026-12-19 (`th08/` plus `stringdefs.js` and `themes.js`, 96
files under `th08/`) from `https://srv.thpatch.net/lang_en/`.

What the generator does:

1. Reads `th08.dat` and extracts the original PBGZ/LZSS entries with the built-in
   reader in `tools/th08_pbgz.py`, including TH08 entry decryption. It patches
   all 32 `msg*.dat` files and all 12 `end*.end` files using a native TH08 msg08
   patcher (XOR-0x77 text commands, hard/auto/end line handling including the
   opcode 8 hard-line intro text and exhausted auto-line boxes across time
   changes) and the ending patcher. All 2,325 `lang_en` jdiff message lines and
   548 ending lines are present in the generated files. THPatch display tags are
   reduced to display text and `\x14NOTE:` translator notes are omitted. Output
   text is UTF-8.
2. Builds `sprt/musiccmt.txt` from `musiccmt.js` and `themes.js`, wrapping
   comment lines to fit the fixed descriptor buffers.
3. Converts `lang_en/th08/spells.js` to `spells.dat` (222 spell-card entries,
   `id<TAB>name`), spell owners/two-line comments to `spellcomments.dat`
   (`id<TAB>owner<TAB>line1<TAB>line2`), and `stringdefs.js` to `ui.dat`
   (menus, options, key config, spell-practice, Last Word conditions, results,
   stats, Music Room warnings, character and difficulty names and bomb names).
4. Copies the 49 translated image overrides under their runtime texture names,
   including `data/title/title02.png`, the `data/**` ANM textures and the root
   `info*.jpg` files.

## Current status and limits

- The port renders text with bundled Noto Sans JP at 26 px rather than Aroania;
  long English stats/result or spell-practice labels are auto-fitted into their
  original sprite slots and may look compact or slightly tight. Dialogue text is
  compressed horizontally to 0.72x and auto-fitted so long lines stay inside
  the 320 px dialogue box.
- On translated image overlays the original Japanese text/artwork remains
  visible underneath the English overlay (kept intentionally so original
  characters and backgrounds are preserved).
- Score/replay compatibility: saved `Catk` records keep the decrypted Japanese
  names and checksums; English spell names/owners/comments are applied only at
  display time by spell ID. Ending and GUI text buffers were enlarged and
  bounded for English lines.
- Optional `fonts/msgothic.ttc` still takes priority over bundled Noto for the
  Japanese GDI path; no MS Gothic is included in any package.
- Native Xvfb/Mesa GLES checks (audio-isolated, `SDL_AUDIODRIVER=dummy`) of the
  2.0 build confirmed English title/menu help, Options and KeyConfig help, Music
  Room titles/comments/spoiler warnings, Result Stage menu and translated image
  overlays, forced dialogue including the 73-character line "Even night
  sparrows are silent in the Bamboo Forest in the dead of night." fully inside
  the 320 px dialogue box, and the unchanged Japanese title/fallback when
  `english/` is absent. **The 2.0 build was device-tested on an RG35XX H under
  BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working.**
- Release 2.1 keeps the same English tree, font renderer and text behavior as
  2.0; it fixes the replay-name overflow crash, bounds replay-name displays,
  and bumps the diagnostic marker to `th08-build: 2.1`.
- The muOS/Knulli package is not device-validated.

## Credits and licensing

- Translation and translated images: Touhou Patch Center English language pack
  `thpatch/lang_en` (<https://www.thpatch.net/wiki/Patch:Lang_en>, patch server
  <https://srv.thpatch.net/lang_en/>) contributors, licensed under Creative
  Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0). The full
  licence accompanies release packages as
  `licenses/TH08-English-CC-BY-SA-4.0.txt`; see also
  `licenses/TH08-English-NOTICE.txt`.
- The generated `english/` files are modified versions of that data converted
  for the native override loader: `.jdiff` patches are applied to the user's
  own archive files, text is re-encoded as UTF-8, JSON tables are converted to
  `spells.dat`/`spellcomments.dat`/`ui.dat`, and images are copied into the
  override tree.
- TH08 reconstruction and upstream portable 64-bit port:
  [N0zoM1z0/th08](https://github.com/N0zoM1z0/th08), MIT licence (KSS / N0zoM1z0
  and contributors). H700 and English-integration changes in this repository
  are MIT.
- Noto Sans JP Regular: SIL OFL 1.1. SDL2/FreeType/libpng/zlib/Brotli notices
  accompany the runtime libraries in release packages.
- Original game: Team Shanghai Alice / ZUN. Game data and music are not
  distributed; supply your own Japanese v1.00d `th08.dat` and `thbgm.dat`.
