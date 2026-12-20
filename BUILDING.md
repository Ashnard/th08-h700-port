# Building the H700 aarch64 TH08 port

This describes the build and packaging used for the H700 `th08.aarch64` in release
2.1 (`english` branch, based on the Japanese 1.0 beta 3 `h700-port` branch). The full
source is archived from the release documentation commit following tag `v2.1`; no game
data (`th08.dat`, `thbgm.dat`) is included in the source archive or clean packages. The
generated `english/` translation tree is also excluded from the source archive; clean
packages ship a pre-generated copy with attribution/licence notices.

## Upstream base and branch layout

- Upstream: <https://github.com/N0zoM1z0/th08>.
- Base: tag `v0.2.2-linux-64bit`, commit
  `383e318c278b615e1918b8f59726a4427b3bb6af` on `port/portable-64bit`.
- H700 branch: `english` (release tag `v2.1`), based on the Japanese 1.0 beta 3
  branch `h700-port` (tag `v1.0-beta3`). Upstream v0.2.2 already
  includes the portable-64bit runtime/state fixes through 2026-11-20 (ECL subroutine
  context copy, runtime-sized resets, LastWord replay label, retail state-ownership
  sync, literal repairs, etc.). The H700 branch adds the native GLES3 backend,
  font/input/performance work, packaging sources and the 1.0-beta2/beta3 fixes on top.
- The original 1.0-beta H700 snapshot was based on upstream `65b0a06` (2026-10-15);
  the beta 2 branch was rebased onto `v0.2.2-linux-64bit` so those upstream fixes are
  present in the packaged binary.

## Dependencies

| Dependency | Requirement | Release build tested |
|---|---|---|
| CMake | ≥ 3.20 | 3.22.1 (Ubuntu 22.04.5) |
| C++ compiler | default feature level used by CMake (`cxx_std_98`, GNU extensions accepted); Python 3 for i18n generation | GCC 11.4.0 cross (`aarch64-linux-gnu-g++`) |
| pkg-config | any | 0.29.2 |
| Python | 3.x (generates `i18n.hpp` from `config/i18n.csv`) | Python 3.10 |
| SDL2 | 2.0.x | 2.0.20 dev; 2.28.5 on NextUI, 2.30.9 in muOS stack |
| SDL2_image | 2.0.x | 2.0.5 dev; 2.8.2 in bundled stack |
| SDL2_ttf | 2.0.x | 2.0.18 dev; 2.22.0 in bundled stack |
| FreeType | 2.x | 2.11.1 dev; runtime `libfreetype.so.6` bundled in package |
| OpenGL ES | GLESv2 headers/lib (`glesv2.pc`) | `libgles-dev` / glesv2 3.2; Mali GLES 3.2 on device |
| Fontconfig | **not required for H700 build** (`TH08_USE_FONTCONFIG=OFF`); optional for desktop builds | disabled |
| Ninja | optional | 1.10.1 |

The upstream default `TH08_USE_FONTCONFIG=ON` still links Fontconfig and is available
for desktop builds. The H700 build sets `-DTH08_USE_FONTCONFIG=OFF`: the code resolves
`fonts/NotoSansJP-Regular.ttf` (or `fonts/msgothic.ttc`) directly before the optional
Fontconfig fallback, and `libfontconfig.so.1` is not in the binary's `NEEDED` list.

## Cross-build on Ubuntu 22.04 (exact release build)

Use Ubuntu 22.04 (not 24.04) so the maximum required glibc symbol stays at
`GLIBC_2.34`. The release binary was built in the 22.04.5 `h700-build` WSL environment
with arm64 multiarch packages; the same commands work in an Ubuntu 22.04 arm64/amd64
cross container. Required arm64 packages:

```sh
dpkg --add-architecture arm64
# Add arm64 ports entries for jammy main/restricted/universe/multiverse plus
# -updates and -security, then:
apt-get update
apt-get install -y --no-install-recommends \
  ca-certificates cmake ninja-build pkg-config python3 file \
  g++-aarch64-linux-gnu binutils-aarch64-linux-gnu \
  libsdl2-dev:arm64 libsdl2-image-dev:arm64 libsdl2-ttf-dev:arm64 \
  libfreetype-dev:arm64 libgles-dev:arm64
```

`cmake/linux-aarch64-toolchain.cmake` sets the cross compiler and find roots. CMake's
`FindPkgConfig` runs the host `pkg-config`, so point its search path at the arm64
`.pc` files; explicit `CMAKE_LIBRARY_PATH`/`CMAKE_INCLUDE_PATH`/FreeType paths are
needed on CMake 3.22 (as in `tools/build_th08_h700_docker.sh`):

```sh
export PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig

cmake -S . -B build-aarch64 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DTH08_GLES3=ON \
  -DTH08_H700_OPT_GAME=ON \
  -DTH08_USE_FONTCONFIG=OFF \
  -DCMAKE_LIBRARY_PATH=/usr/lib/aarch64-linux-gnu \
  -DCMAKE_INCLUDE_PATH=/usr/include \
  -DFREETYPE_LIBRARY=/usr/lib/aarch64-linux-gnu/libfreetype.so \
  -DFREETYPE_INCLUDE_DIRS=/usr/include/freetype2 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/linux-aarch64-toolchain.cmake
cmake --build build-aarch64 -j"$(nproc)"
```

Build options:

- `TH08_GLES3=ON` selects the H700 GLES3 backend (`d3d8_gles.cpp` + `gles_compat.cpp`)
  instead of the upstream desktop-OpenGL 2.1 compatibility backend.
- `TH08_H700_OPT_GAME=ON` compiles the 18 hot gameplay/draw TUs at `-O2` with
  `-fno-strict-aliasing -fwrapv`, plus `TitleScreen.cpp` at `-O2` (19 TUs total) for
  the loading/menu path. `AsciiManager.cpp` intentionally stays at `-O0`: it provides the shared inline
  `AnmVmBase::Initialize`, and `-fkeep-inline-functions` would emit libstdc++
  `std::hypot` wrappers that pull in `hypotf@GLIBC_2.35`. The GLES platform adapter
  files and PBG/LZSS decoders are also `-O2`; other reconstructed game TUs stay `-O0`.
- `TH08_USE_FONTCONFIG=OFF` removes the Fontconfig dependency; `fonts/` Noto is
  resolved directly by `ResolveJapaneseFont()` in `linux_compat.cpp`.
- `TH08_ENABLE_REPLAY_TRACE` remains available for upstream replay-parity work and is
  off for the release build.

The build links `-static-libstdc++ -static-libgcc -rdynamic` and produces
`build-aarch64/th08-modern`, which is packaged as `th08/th08.aarch64` without renaming
its contents or stripping symbols.

Release binary verification:

- ELF64 AArch64 PIE, 1,506,968 bytes, SHA-256
  `cf577367c5f60b195bf805a6a34822a7430916e53bbc29bf31bc65cb642ac61f`
- max `GLIBC_2.34`
- 2.1 rebuild: only `src/main.cpp`'s diagnostic marker and the resulting ELF build-id
  changed relative to the tested 2.0/replay-fix code; the 2.1 package keeps the replay
  name overflow fix (`4cf0741c1c44ef4bd8912785c7b1c19ce7e36d78`).
- `NEEDED`: `libfreetype.so.6`, `libSDL2_image-2.0.so.0`, `libSDL2_ttf-2.0.so.0`,
  `libSDL2-2.0.so.0`, `libGLESv2.so.2`, `libm.so.6`, `libc.so.6` (plus the AArch64 ELF
  interpreter); libstdc++/libgcc are static, and there is no Fontconfig dependency.

```sh
file build-aarch64/th08-modern
aarch64-linux-gnu-readelf -d build-aarch64/th08-modern | grep NEEDED
aarch64-linux-gnu-objdump -T build-aarch64/th08-modern | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1
# expected: GLIBC_2.34
aarch64-linux-gnu-strings build-aarch64/th08-modern | grep 'th08-build:'
# expected: th08-build: 2.1
sha256sum build-aarch64/th08-modern
```

## English translation tree (offline generation)

The clean packages include a pre-generated `english/` override tree generated offline
from the user's own Japanese v1.00d `th08.dat` and the THPatch `lang_en` snapshot
(`th08/`, `stringdefs.js`, `themes.js`; workspace snapshot dated 2026-12-19). The
generator uses only the Python 3 standard library and is included in the source tree:

```sh
python3 tools/th08_english.py \
  --game-dir "/path/to/Touhou 8 - Imperishable Night" \
  --patch-dir "/path/to/thcrap/lang_en-snapshot" \
  --out "/path/to/th08/english"
```

It writes 32 patched `msg*.dat` files, 12 patched `end*.end` files,
`sprt/musiccmt.txt`, `spells.dat` (222 entries), `spellcomments.dat`, `ui.dat` and 49
translated images (97 files total). The generated directory is `.gitignore`d and must
not be committed to the source repository; clean packages include it along with
`TH08-English-NOTICE.txt` and `TH08-English-CC-BY-SA-4.0.txt` under `licenses/`. See
`ENGLISH.md` for runtime behavior and the generator details.

## Native build and smoke test

A native build is useful for verifying the merge and renderer without a device. Host
packages needed: `cmake ninja-build pkg-config python3 g++ libsdl2-dev
libsdl2-image-dev libsdl2-ttf-dev libfreetype-dev libgles-dev` (plus Xvfb/Mesa/ImageMagick
for the Xvfb smoke run). Fontconfig is disabled here too unless the host has its
development package.

```sh
cmake -S . -B build-native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DTH08_GLES3=ON -DTH08_H700_OPT_GAME=ON \
  -DTH08_USE_FONTCONFIG=OFF
cmake --build build-native -j"$(nproc)"
```

Run from a writable test directory containing symlinks/copies of `th08.dat`,
`thbgm.dat` and `fonts/NotoSansJP-Regular.ttf` (the game accepts `--data-dir DIR`, or
uses the current directory if omitted):

```sh
SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 \
  xvfb-run -a -s "-screen 0 640x480x24" ./th08-modern --data-dir "$PWD"
```

The 2026-12-19 2.0 native smoke runs reached `th08-build: 2.0`, initialized Mesa
GLES3 on llvmpipe, loaded `th08.dat`/font data and ran with audio isolation
(`SDL_AUDIODRIVER=dummy`, invalid `PULSE_SERVER`, dummy ALSA config and `/mnt/wslg`
masked) so no host audio is produced. English-mode runs verified the title/menu help,
Options and KeyConfig help, Music Room titles/comments/spoiler warnings, Result Stage
menu, translated image overlays and forced English dialogue (including the longest
73-character line inside the 320 px dialogue box); a run with `english/` absent
showed the original Japanese title and text fallback with no crash. The first-load
phase is frame-gated, so it takes about 30-40 seconds even under Xvfb. The packaged
clean NextUI and muOS zips contain no game data.

## Diagnostic environment variables (native builds)

The GLES backend and frame loop keep several diagnostic switches:

- `TH08_GLES_TRACE=1` — logs every present enter/exit to stderr.
- `TH08_GLES_DUMP=<present_count>` — writes the 640×480 FBO as a PPM to
  `/tmp/th08-gles.ppm` at that present.
- `TH08_GLES_DUMP_DEFAULT=1` — writes the default framebuffer to
  `/tmp/th08-gles-default.ppm` at present 30.
- `TH08_GLES_NO_BLIT=1` — bypasses the `glBlitFramebuffer` present path and uses the
  compatibility fullscreen-quad fallback.
- `TH08_FRAME_PROFILE=1` — prints rolling 60-frame `calc`/`draw`/`present` millisecond
  averages to stderr.

## Runtime packaging

Clean packages contain `th08.aarch64`, `Touhou 8.sh`, `th08.ini`, `fonts.conf`,
`fonts/NotoSansJP-Regular.ttf`, `BUILDING.md`, `H700_PORT.md`, `licenses/`,
`port.json`, `gameinfo.xml`, package README and `screenshot.jpg`, with **no**
`th08.dat`, `thbgm.dat` or MS Gothic. Clean packages also duplicate `README.md`,
`port.json`, `gameinfo.xml` and `screenshot.jpg` inside `th08/` so NextUI's
`.ports/<port>/` artwork/metadata scan finds them.

| Package | SDL2 | `th08/libs.aarch64/` |
|---|---|---|
| `th08-nextui.zip` | NextUI/BaseOS's own mali SDL2 2.28.5 (do **not** bundle SDL2) | `libSDL2_image-2.0.so.0`, `libSDL2_ttf-2.0.so.0`, `libfreetype.so.6`, `libpng16.so.16`, `libz.so.1`, `libbrotlidec.so.1`, `libbrotlicommon.so.1` |
| `th08-muos.zip` | bundled KMSDRM/Wayland SDL2 2.30.9 stack | same libraries plus `libSDL2-2.0.so.0` |

The bundled SDL2_image 2.8.2 / SDL2_ttf 2.22.0 / FreeType 2.11.1 / libpng / zlib /
Brotli stack is the clean H700 SDL stack shared with the TH06/TH07 packages and is ABI
compatible with NextUI's SDL2 2.28.5. Do not add `libSDL2-2.0.so.0` to the NextUI
package.

`Touhou 8.sh` checks for `th08.dat`, `thbgm.dat` and a local font, sets
`LD_LIBRARY_PATH` and `SDL_GAMECONTROLLERCONFIG`, and starts gptokeyb2 with `th08.ini`
and `HOTKEY=l3`. It also contains the NextUI H700 PortMaster fallback path. `th08.ini`
maps south face (`b`) to shoot (Z), east face (`a`) to bomb (X), `x`/L1 to focus, `y`/R1
to skip, Start and Back to Escape, and Guide to F12; both the D-pad and left analog
stick (`left_analog = arrow_keys`) move. The direct SDL controller path maps A/B/X/Y
to shoot/bomb/focus/skip, reads both D-pad buttons and left-stick axes (8000
deadzone) for movement, maps Start/Back to Escape, and exits cleanly on Guide+Start,
Back+Start or F12+Esc when SDL sees the controller. A clean exit writes
`th08.cfg`, runs the normal result/score save path and flushes `log.txt`.

## Device target and validation status

Device used for previous H700 builds/tests: Anbernic RG35XX H, Allwinner H700
(4× Cortex-A53 up to 1.5 GHz), Mali-G31 MP2, 1 GB LPDDR4, 640×480, BaseOS/NextUI
(glibc 2.34+), SDL2 `mali` driver.
The 1.0-beta 1 build was device-tested on NextUI 1.6.0 for boot, renderer, BGM, input,
normal-stage gameplay and clean exit, but had the replay/practice crash and the
Fontconfig dependency described in the 1.0-beta notes.

1.0 beta 2 was device-tested on RG35XX H / BaseOS/NextUI 1.6.0 by the user and
reported working. 1.0 beta 3 added direct SDL left-stick movement; 2.0 builds on beta 3
and adds the optional English translation layer. Source review/build/ELF checks and
audio-isolated native smoke checks pass for 2.0, and **the 2.0 English build was
device-tested on an RG35XX H under BaseOS/NextUI 1.6.0 by the user on 2026-12-19 and
reported working**. The 2.1 rebuild adds the replay-name overflow fix and updates the
diagnostic marker to `th08-build: 2.1`; its binary differs from the previous replay-fix
build only in that marker byte and the ELF build-id. The muOS/Knulli packages are not
device-validated. When reporting further device results, include `th08/launch.log`,
`th08/log.txt`, whether `th08-build: 2.1` appears, D-pad/left-stick behavior, English
dialogue/menu behavior with `english/` present, Japanese behavior with it removed,
replay/practice menu behavior, and `modern-crash.txt` if present.

## Source archive and provenance

The release source archive (`th08-2.1-source.tar.gz`) is `git archive` of the `english`
branch at release documentation commit
`79fce0d31e62727be20b3185907d0f26aceb2c45` following tag `v2.1` (game code is tag
`v2.1`, which builds on the `h700-port` commits/tag `v1.0-beta3` and retains upstream
history/tag `v0.2.2-linux-64bit`). The source archive does not contain the generated
`english/` tree. The exact source commit and hashes are recorded in
`licenses/SOURCE.txt`, `VERSION` and `SHA256SUMS.txt` in the release folder.
`tools/build_th08_h700_docker.sh` in the workspace wraps the same Ubuntu 22.04
cross-build for Docker (pass `TH08_H700_BUILD_DIR` to choose an output directory; it
uses `-DTH08_USE_FONTCONFIG=OFF`).
