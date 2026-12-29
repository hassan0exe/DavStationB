# DavStationB

<img src="data/resources/images/logoB.png" alt="DavStationB logo" width="150"/>

**DavStationB** is a packaged and adapted Sony PlayStation (PSX) emulator setup for RK3326 handhelds (R36S and similar running ArkOS / dArkOSen), built on **DavStation** and its SDL3 frontend.

Current upstream base: **DavStation 1.0.0**

## Fork & Credits Notice

**DavStationB** is an independent, non-commercial community build/package based on [DavStation](https://github.com/djparentx/DavStation) by **djparentx**. It is not affiliated with or endorsed by the DuckStation project.

Full credit for the underlying emulator and components goes to:
- **djparentx** — Creator of [DavStation](https://github.com/djparentx/DavStation) (November–December 2026), including the SDL3 frontend, RK3326/Mali performance optimizations, and display/BIOS improvements.
- **Stenzek** and the **[DuckStation contributors](CONTRIBUTORS.md)** — Original [DuckStation](https://github.com/stenzek/duckstation) emulator (based on its last GPL-3.0 version, commit `14ab642ff`, 2024-09-01).
- **PCSX-Redux** ([nugget](https://github.com/pcsx-redux/nugget)) — Bundled open-source **OpenBIOS** (MIT license).
- **Simple DirectMedia Layer (SDL3)** ([libsdl-org/SDL](https://github.com/libsdl-org/SDL)) — SDL3 runtime and KMSDRM/Vulkan/input backend.
- **ArkOS / dArkOSen & RK3326 handheld community** — System environment, EmulationStation integration, and Mali-G31 Vulkan (`malisx2`) support.

## License

DavStationB is licensed under the **GNU General Public License v3.0 (GPL-3.0)**, matching the license of DavStation and the DuckStation version it is based on. See [LICENSE](LICENSE).

The bundled OpenBIOS is licensed under the **MIT License** by the [PCSX-Redux](https://github.com/pcsx-redux/nugget) project.

## What's Added / Changed in DavStationB

- **ArkOS / dArkOSen R36S Integration:** Custom `DavStationB.sh` launcher wrapper and EmulationStation (`es_systems.cfg`) integration as a standalone `davstationb` PSX emulator.
- **Vulkan Support on Mali-G31:** Configured with a Vulkan-enabled `libSDL3.so.0` and `malisx2` Vulkan rendering support.
- **R36S Controller & Hotkey Fixes:**
  - Enables `SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1` so SDL3 reliably reads gamepad input in fullscreen KMSDRM/Vulkan mode.
  - Built-in **Select + Start** exit watcher supporting R36S hardware evdev codes (`704`/`705` as well as standard `314`/`315`) and path-based process cleanup (`-f`) to handle the emulator's `CPU Thread` process name.
  - Pre-configured R36S controller and hotkey bindings in `/home/ark/.local/share/davstation/settings.ini` (including **D-Pad Up + X** for the in-game pause menu and **Select + Start** to exit cleanly back to EmulationStation).

## Build Upstream DavStation from Source (Linux)

These steps build the upstream `DavStation` binary on Debian Trixie (`aarch64`).

### Dependencies

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends build-essential git curl ca-certificates unzip perl python3 file cmake ninja-build pkg-config patchelf clang-19 lld-19 llvm-19 zlib1g-dev libzstd-dev libpng-dev libjpeg-dev libwebp-dev libfreetype-dev libcurl4-openssl-dev libudev-dev libdrm-dev libgbm-dev libegl-dev libgles-dev libasound2-dev libdbus-1-dev

```

### Build a Release Tag

```bash
git clone --branch v1.0.0 [https://github.com/djparentx/DavStation.git](https://github.com/djparentx/DavStation.git)
cd DavStation
DEPS="$PWD/deps"
mkdir deps-work && cd deps-work
../scripts/deps/build-dependencies-linux.sh -system-freetype -system-harfbuzz -system-libjpeg -system-libpng -system-libwebp -system-zstd -system-qt "$DEPS"
git clone --depth 1 -b release-3.4.16 [https://github.com/libsdl-org/SDL.git](https://github.com/libsdl-org/SDL.git) SDL3
cmake -S SDL3 -B SDL3/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$DEPS" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=ON -DSDL_VULKAN=ON -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON -DSDL_ALSA=ON -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF
cmake --build SDL3/build --parallel
cmake --install SDL3/build
cd ..
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-19 -DCMAKE_CXX_COMPILER=clang++-19 -DCMAKE_AR=/usr/bin/llvm-ar-19 -DCMAKE_RANLIB=/usr/bin/llvm-ranlib-19 -DCMAKE_C_FLAGS="-mcpu=cortex-a35+nocrypto" -DCMAKE_CXX_FLAGS="-mcpu=cortex-a35+nocrypto" -DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld" -DCMAKE_SHARED_LINKER_FLAGS="-fuse-ld=lld" -DCMAKE_MODULE_LINKER_FLAGS="-fuse-ld=lld" -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON -DCMAKE_PREFIX_PATH="$DEPS" -DBUILD_DAVSTATION_FRONTEND=ON -DBUILD_QT_FRONTEND=OFF -DENABLE_X11=OFF -DENABLE_WAYLAND=OFF -DENABLE_VULKAN=ON -DENABLE_OPENGL=ON -DHOST_PAGE_SIZE=4096 -DHOST_CACHE_LINE_SIZE=64
cmake --build build --parallel --target davstation

```

The binary and its `resources` folder are in `build/bin`.

### OpenBIOS (Optional)

OpenBIOS is not stored in this repository. To bundle it, build it on `x86_64` Ubuntu 24.04, then copy `nugget/openbios/openbios.bin` to `build/bin/resources/`:

```bash
sudo apt-get install -y --no-install-recommends make g++-mipsel-linux-gnu
git clone --depth 1 [https://github.com/pcsx-redux/nugget.git](https://github.com/pcsx-redux/nugget.git)
make -C nugget/openbios PREFIX=mipsel-linux-gnu FORMAT=elf32-tradlittlemips
truncate -s 524288 nugget/openbios/openbios.bin

```

To use the tag in a build file or workflow, clone with `--branch v1.0.0` instead of `main`.

## Upstream Changes in DavStation 1.0.0 (by djparentx)

### Performance

* Mixed batches (OpenGL + Vulkan): textured/untextured and opaque/semi-transparent primitives now draw in a single batch using framebuffer fetch, cutting draw calls dramatically (OpenGL 41% → 97–100% speed in tested games)
* Threaded presentation for OpenGL: frames are presented on a separate thread
* Vulkan render passes now only cover the area being drawn, so tile-based GPUs (Mali) load/store far less memory per pass (Soul Reaver portal scenes: 26% → 63% speed at 2x)
* Vulkan pipeline cache: created on first run when missing and saved on exit

### BIOS

* Bundled OpenBIOS (open-source BIOS from the PCSX-Redux project, MIT license): games now boot even when no BIOS is installed
* A real BIOS is always used first; OpenBIOS is only the fallback
* OpenBIOS is installed with DavStation (`resources` folder), so it can't be lost by deleting the BIOS folder

### Fixes

* Vulkan: added synchronization between render passes (fixes flickering/missing graphics with partial render passes, e.g. Rayman first level)
* Audio no longer dies when exiting with Select+Start (default Power Off hotkey removed so shutdown isn't interrupted by an external kill)

### Display

* Vulkan rotated presentation for portrait panels: detects a portrait swap chain and rotates the display, post-processing shaders and menus to landscape
* Menu scale capped at 0.8 so menus aren't oversized on high-resolution panels (layout stays centered)

### Settings

* New "Mixed Batches" toggle (GPU settings, default on)
* New "Threaded Presentation" toggle for OpenGL
* "Use Software Renderer For Readbacks" now defaults to on (fixes slowdown in games that read back VRAM, e.g. Need for Speed: High Stakes)
* "Scaled Dithering" now defaults to on
* "PGXP Geometry Correction" stays off by default (CPU cost)
* "Disable Mailbox Presentation" now defaults to off
* Power Off hotkey (Select+Start) no longer bound by default

### Launcher / Installer

* First run: BIOS folder now found on the first launch (no restart needed)

### Folders

* Settings: `/home/ark/.local/share/davstation`
* Game Savestates: `/home/ark/.local/share/davstation/savestates`

```
