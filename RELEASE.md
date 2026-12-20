# TH08 H700 port — release documentation, requirements and steps

This repository is the H700 port of **Touhou 8: Imperishable Night** v1.00d
(MIT), based on upstream `N0zoM1z0/th08` tag `v0.2.2-linux-64bit`
(`18137770b586835af4c5d4fcc7f51497b240e51c`) and the Japanese 1.0 beta 3
H700 port (`h700-port`, tag `v1.0-beta3`), with an optional native THPatch
`lang_en` English translation layer.

- **Current release:** 2.0 English in the workspace release folder
  `releases/th08-2.0/` (release notes and package hashes:
  `releases/th08-2.0/README.md`, `SHA256SUMS.txt`).
- **Port branch/tag:** `english`; annotated tag `v2.0`
  (`258ece01cd5f3d41da141ee45cb09a6800332ff3`, code commit
  `336fb9ea07e9eef9c0e8e5a7877599756a6e35dc`). The release source archive
  `th08-2.0-source.tar.gz` is from the release documentation commit
  `095e1db184556eec7d5b3ab395946dd196aa7986` (game code identical to tag
  `v2.0`; later branch commits are documentation-only).
- **Release binary:** `th08.aarch64`, 1,511,088 bytes, ELF64 AArch64 PIE, max
  `GLIBC_2.34`, marker `th08-build: 2.0`, SHA-256
  `50357be827c514ca2c6d3470701c368cfe2e4c704cc2ea1643b76a681d5f7ebf`.
- **Device validation:** the 2.0 English build was device-tested on an RG35XX H
  under BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and reported working;
  muOS/Knulli is not device-validated.
- Related docs: [H700_PORT.md](H700_PORT.md) (port features and history),
  [BUILDING.md](BUILDING.md) (exact build/toolchain details),
  [ENGLISH.md](ENGLISH.md) (translation layer/generator), and
  [PROGRESS.md](PROGRESS.md) (validation history and status).

## 1. Player requirements

- Anbernic H700 handheld (Allwinner H700, Mali-G31 MP2, 640×480; e.g. RG35XX H).
- **NextUI / BaseOS:** clean `th08-nextui.zip`. It intentionally does **not**
  bundle `libSDL2-2.0.so.0`; NextUI supplies its own SDL2 2.28.5 (`mali`
  driver). Bundled support libraries: SDL2_image, SDL2_ttf, FreeType, libpng,
  zlib, Brotli.
- **muOS / Knulli:** clean `th08-muos.zip`, bundling the clean KMSDRM/Wayland
  SDL2 2.30.9 stack plus the same support libraries. The muOS/Knulli package is
  **not device-validated**.
- **Original Japanese v1.00d data (not distributed):** copy `th08.dat`
  (46,838,025 bytes) and `thbgm.dat` (449,961,024 bytes) into the `th08/` game
  folder. Do **not** copy `th08.exe`. Clean packages contain **no game data,
  BGM or MS Gothic**.
- **English translation:** clean packages include the pre-generated `english/`
  override tree from THPatch `lang_en` (CC BY-SA 4.0); no thcrap runtime is
  needed. Keep `english/` for English; delete or rename `th08/english/` for
  Japanese (no rebuild needed). Saved score/replay `Catk` records keep decrypted
  Japanese names; English spell names/owners/comments are applied at display
  time by spell ID.
- **Fonts:** bundled `fonts/NotoSansJP-Regular.ttf` (SIL OFL 1.1). An optional
  `fonts/msgothic.ttc` takes priority for the Japanese path. No Fontconfig
  runtime library is required (`TH08_USE_FONTCONFIG=OFF` for H700 builds).
- **Translation/image notes:** translated ANM image overrides are alpha-blended
  over embedded originals so character/background artwork remains visible; the
  original Japanese text remains underneath the English overlay by design. Keep
  `licenses/TH08-English-NOTICE.txt` and
  `licenses/TH08-English-CC-BY-SA-4.0.txt` when redistributing.
- **Internal test packages:** `th08-nextui-test.zip` and `th08-muos-test.zip`
  include copyrighted `th08.dat`/`thbgm.dat` for local device tests only. **Never
  publish, share or redistribute them.**

Known limitations: initial loading is frame-gated (~30–40 s on H700); dense
spell-card/menu sections may dip below 60 fps; Noto 26 px labels may look
compact/tight; no measured device frame-rate improvement is claimed for 2.0.

## 2. Install and update steps

Clean package layout: package-root `README.md`, `Touhou 8.sh`, `port.json`,
`gameinfo.xml`, `screenshot.jpg`; `th08/` contains `th08.aarch64`, `th08.ini`,
`fonts.conf`, `fonts/NotoSansJP-Regular.ttf`, `BUILDING.md`, `ENGLISH.md`,
`H700_PORT.md`, `english/`, `licenses/` and `libs.aarch64/`. `README.md`,
`port.json`, `gameinfo.xml` and `screenshot.jpg` are duplicated inside `th08/`
so NextUI's `.ports/` artwork scan finds them.

### NextUI / BaseOS

1. Extract `Touhou 8.sh` and the `th08/` folder into
   `Roms/Ports (PORTS)/.ports/` (giving `.ports/Touhou 8.sh` and
   `.ports/th08/`).
2. Copy `Touhou 8.sh` to `Roms/Ports (PORTS)/Touhou 8.sh`; NextUI scans that
   folder for Port entries and refreshes the copy from `.ports/` when starting.
3. Copy your own Japanese v1.00d `th08.dat` and `thbgm.dat` into
   `.ports/th08/`. Do not copy `th08.exe`.
4. Launch **Touhou 8** from the Ports menu. Keep `english/` for English or
   delete/rename it for Japanese.

### muOS / Knulli

1. Copy `Touhou 8.sh` to `/roms/ports/`.
2. Copy `th08/` to `/roms/ports/th08/` (contents into `/roms/ports/th08/`).
3. Copy `th08.dat` and `thbgm.dat` into `/roms/ports/th08/`.
4. Launch **Touhou 8** from the Ports menu.

### Updating without losing user data

Copy the new clean package's `Touhou 8.sh` (to `.ports/` and the root NextUI
Ports folder) and `th08/` files over the existing install **without deleting**
the game folder. Preserve `th08.cfg`, `score.dat`, `backup/`, `replay/`, logs
(`launch.log`, `log.txt`, etc.), `th08.dat`, `thbgm.dat`, optional custom fonts/
files and any user data. Do not disturb other ports or `.media/Touhou 8.png`.
Automated device transfers must only copy/verify hashes; do **not** launch the
transferred build for self-validation.

### Controls

| Input | Action |
|---|---|
| D-pad / left stick | Move |
| South face (`b`) / `Z` | Shoot / confirm |
| East face (`a`) / `X` | Bomb / cancel |
| L1 / West face (`x`) / Left Shift | Focus |
| R1 / North face (`y`) / Left Ctrl | Skip dialogue |
| Start / Back/Select / Esc | Pause / menu |
| **Menu (Guide) + Start** | **Exit cleanly and save `th08.cfg`** |

## 3. Build requirements and steps

### Requirements

- **Ubuntu 22.04** cross-build environment (WSL distro `h700-build` in this
  workspace or Ubuntu 22.04 Docker). Do not use Ubuntu 24.04 for release builds:
  it raises the glibc floor to `GLIBC_2.38`; release binaries must stay at
  `GLIBC_2.34`.
- Packages: `ca-certificates cmake ninja-build pkg-config python3 file`,
  `g++-aarch64-linux-gnu binutils-aarch64-linux-gnu`, arm64 multiarch
  `libsdl2-dev:arm64 libsdl2-image-dev:arm64 libsdl2-ttf-dev:arm64
  libfreetype-dev:arm64 libgles-dev:arm64` (or `libgles2-mesa-dev:arm64`).
- CMake/Ninja with `cmake/linux-aarch64-toolchain.cmake`,
  `PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig`,
  `-DTH08_GLES3=ON -DTH08_H700_OPT_GAME=ON -DTH08_USE_FONTCONFIG=OFF`,
  explicit multiarch library/include paths and FreeType paths (CMake 3.22 on
  Ubuntu 22.04 needs explicit paths). Release flags link `libstdc++`/`libgcc`
  statically and `AsciiManager.cpp` stays at `-O0` to keep `GLIBC_2.34`.
  See [BUILDING.md](BUILDING.md) for the exact commands.
- For native smoke tests: host CMake + SDL2/SDL2_image/SDL2_ttf/FreeType/GLES
  dev packages, Xvfb, ImageMagick, xdotool, Mesa software GLES, and the
  audio-isolation setup below.

### Cross-build

```sh
# Docker wrapper from the workspace root (set TH08_H700_OPT_GAME=ON for release):
docker run --rm --mount "type=bind,source=$PWD,target=/src" \
  -e TH08_H700_OPT_GAME=ON -e TH08_H700_BUILD_DIR=build/h700 \
  -w /src/th08-h700-port ubuntu:22.04 \
  bash /src/tools/build_th08_h700_docker.sh
# Output: th08-h700-port/build/h700/th08-modern; packaged as th08/th08.aarch64.

# Equivalent Ubuntu 22.04 WSL command (inside th08-h700-port):
export PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
cmake -S . -B /root/th08-build-aarch64 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DTH08_GLES3=ON -DTH08_H700_OPT_GAME=ON \
  -DTH08_USE_FONTCONFIG=OFF \
  -DCMAKE_LIBRARY_PATH=/usr/lib/aarch64-linux-gnu \
  -DCMAKE_INCLUDE_PATH=/usr/include \
  -DFREETYPE_LIBRARY=/usr/lib/aarch64-linux-gnu/libfreetype.so \
  -DFREETYPE_INCLUDE_DIRS=/usr/include/freetype2 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/linux-aarch64-toolchain.cmake
cmake --build /root/th08-build-aarch64 -j 8
```

Verify the release binary:

```sh
file /root/th08-build-aarch64/th08-modern      # ELF64 AArch64 PIE
aarch64-linux-gnu-readelf -d /root/th08-build-aarch64/th08-modern | grep -E 'NEEDED|RPATH|RUNPATH'
aarch64-linux-gnu-objdump -T /root/th08-build-aarch64/th08-modern | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1
# expected: GLIBC_2.34
aarch64-linux-gnu-strings /root/th08-build-aarch64/th08-modern | grep 'th08-build:'
# expected: th08-build: 2.0
sha256sum /root/th08-build-aarch64/th08-modern
# expected: 50357be827c514ca2c6d3470701c368cfe2e4c704cc2ea1643b76a681d5f7ebf
```

### Generate the English override tree (offline)

```sh
python3 tools/th08_english.py \
  --game-dir "/path/to/Touhou 8 - Imperishable Night" \
  --patch-dir "/path/to/thcrap/lang_en-snapshot" \
  --out "/path/to/th08/english"
```

`--patch-dir` is a snapshot of `thpatch/lang_en` containing `th08/`,
`stringdefs.js` and `themes.js` (workspace snapshot 2026-12-19 has 96 files
under `th08/` plus those JS files). The generator reads `th08.dat` (PBGZ/LZSS
plus entry decryption via `tools/th08_pbgz.py`), patches 32 `msg*.dat` and 12
`end*.end` files with native TH08 patchers, builds `sprt/musiccmt.txt`,
converts 222 spell names/owners/two-line comments (`spells.dat`,
`spellcomments.dat`) and UI/help/spell-practice/result/bomb tables (`ui.dat`),
and copies 49 images. Generated tree: 97 files total (32 msg, 12 end,
`sprt/musiccmt.txt`, `spells.dat`, `spellcomments.dat`, `ui.dat`, 46
`data/**/*.png` including `data/title/title02.png`, 3 `info*.jpg`). It is
git-ignored and excluded from the source archive; clean packages ship a
pre-generated copy with CC BY-SA 4.0 notices. See [ENGLISH.md](ENGLISH.md).

### Native build and smoke test (audio-isolated)

```sh
# Native host build (inside th08-h700-port; no cross toolchain file):
cmake -S . -B build-native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DTH08_GLES3=ON -DTH08_H700_OPT_GAME=ON \
  -DTH08_USE_FONTCONFIG=OFF
cmake --build build-native -j"$(nproc)"
# Binary: build-native/th08-modern
```

Prepare a writable run directory with symlinks/copies of `th08.dat`,
`thbgm.dat`, `fonts/NotoSansJP-Regular.ttf` and (for English) the generated
`english/` tree, then run with `--data-dir "$PWD"`. **Never produce host audio
in tests.** Use Xvfb + WSL audio isolation:

```sh
mkdir -p /tmp/noaudio
cat > /tmp/alsa-null.conf <<'EOF'
pcm.!default { type null }
ctl.!default { type null }
EOF
unshare -m bash -c '
  mount --bind /tmp/noaudio /mnt/wslg
  export PULSE_SERVER=unix:/tmp/noaudio/pulse
  export XDG_RUNTIME_DIR=/tmp/noaudio
  export ALSA_CONFIG_PATH=/tmp/alsa-null.conf
  export SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=x11 DISPLAY=:97
  export LIBGL_ALWAYS_SOFTWARE=1
  Xvfb :97 -screen 0 640x480x24 -nolisten tcp >/tmp/xvfb.log 2>&1 &
  sleep 1
  ./th08-modern --data-dir "$PWD" >stdout.txt 2>stderr.txt &
  sleep 45
  # capture/stop as needed; kill game and Xvfb when done
'
```

Checks: startup marker `th08-build: 2.0`, GLES3 Mesa initialization, English
title/menu help, Options/KeyConfig help, Music Room titles/comments/warnings,
Result Stage menu, translated image overlays, forced/dialogue text with
auto-fit/0.72 compression (73-character stress line fits 320 px box), and the
unchanged Japanese fallback with `english/` absent; no `modern-crash.txt`.
First load is frame-gated (~30–40 s under Xvfb). Do not launch the transferred
device build for automated validation; the user performs device testing.

## 4. Release assembly, verification and device transfer

Create `releases/th08-<version>/` containing:

- Clean publishable packages: `th08-nextui.zip`, `th08-muos.zip`.
  - NextUI: no `th08/libs.aarch64/libSDL2-2.0.so.0`; muOS: bundled SDL2 stack;
    both include the clean SDL2_image/SDL2_ttf/FreeType/libpng/zlib/Brotli
    libraries.
  - No `th08.dat`, `thbgm.dat` or MS Gothic. Include `th08.aarch64`,
    `Touhou 8.sh`, `th08.ini`, `fonts.conf`, `fonts/NotoSansJP-Regular.ttf`,
    `BUILDING.md`, `ENGLISH.md`, `H700_PORT.md`, `english/` (97 files +
    `README.txt`), `licenses/` (MIT, NotoSansJP-OFL, TH08-English notice +
    CC BY-SA 4.0, SOURCE, library notices), metadata/README/screenshot at root
    and inside `th08/`, and the bundled libraries.
- Local-only test packages: `th08-nextui-test.zip`, `th08-muos-test.zip` with
  game `th08.dat`, WAV `thbgm.dat`, English tree, Noto and libraries; explicit
  `DO NOT REDISTRIBUTE` warnings. Keep them **outside** `releases/` (outside the
  release/upload tree); never publish or put them in a release folder.
- `th08-<version>-source.tar.gz`: `git archive` of the release tag or
  documented branch docs commit (game code identical to tag); no game data,
  generated `english/` tree or build products.
- `README.md`, `VERSION`, `screenshot.jpg` (640×480), `SHA256SUMS.txt`.

Verification checklist:
- [ ] All four zips carry the same `th08/th08.aarch64` matching size/SHA-256;
      ELF64 AArch64 PIE; max `GLIBC_2.34`; marker `th08-build: 2.0`; no
      Fontconfig dependency.
- [ ] Clean packages contain no game data archives/MS Gothic; test packages
      include exact data/BGM hashes; NextUI has no bundled SDL2; muOS includes it.
- [ ] Exact 97-file English tree + `README.txt` in every package; source archive
      has no generated `english/`.
- [ ] Licences/attribution notices, `SOURCE.txt`, metadata (`port.json`,
      `gameinfo.xml`), README warnings, `VERSION`, 640×480 screenshot and
      `SHA256SUMS.txt` are valid.
- [ ] Release folder contains no `*-test.zip` local-only packages and no
      original game data/exe/BGM/MS Gothic; test packages live outside `releases/`.
- [ ] Earlier release folders (`th08-0.8`, `th08-1.0-beta`, `1.0-beta2`,
      `1.0-beta3`) remain untouched and match their own `SHA256SUMS.txt`.
- [ ] Repo working tree clean at expected commit; tag `v2.0` and refreshed
      `git-bundles/th08-h700-port.bundle` contain the release.

Device transfer (NextUI/BaseOS via ADB, no launching):
1. Confirm device connected (`adb devices`) and no game process running.
2. Snapshot hashes of `.ports/th08/`, other ports and `.media/Touhou 8.png`.
3. Push `Touhou 8.sh` to `.ports/Touhou 8.sh` and the root NextUI Ports folder,
   and push clean `th08/` files over `.ports/th08/` without deleting user
   files; `chmod 755` binary, libraries and launcher.
4. Verify every new clean package file matches its hash, all preserved user
   files (`th08.cfg`, `score.dat`, `backup/`, `replay/`, logs, data, etc.) are
   unchanged, other ports/media are untouched, and no process was started.
   Never launch.
5. After user device testing (the 2.0 build was reported working on 2026-12-19),
   record results in [PROGRESS.md](PROGRESS.md) and release documentation.
   Docs-only updates can commit on the branch, rebuild/repack the release docs,
   and sync only changed docs to the device preserving user data (no launch).
   If fixes are needed, create a new version folder/tag; keep prior release
   folders unchanged.
