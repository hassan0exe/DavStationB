# DavStation Changelog - Based on DuckStation (last GPL-3.0 version), commit 14ab642ff, 2024-09-01

## Performance
- Mixed batches (OpenGL + Vulkan): textured/untextured and opaque/semi-transparent primitives now draw in a single batch using framebuffer fetch, cutting draw calls dramatically (OpenGL 41% → 97–100% speed in tested games)
- Threaded presentation for OpenGL: frames are presented on a separate thread
- Vulkan render passes now only cover the area being drawn, so tile-based GPUs (Mali) load/store far less memory per pass (Soul Reaver portal scenes: 26% → 63% speed at 2x)
- Vulkan pipeline cache: created on first run when missing and saved on exit

## BIOS
- Bundled OpenBIOS (open-source BIOS from the PCSX-Redux project, MIT license): games now boot even when no BIOS is installed
- A real BIOS is always used first; OpenBIOS is only the fallback
- OpenBIOS is installed with DavStation (resources folder), so it can't be lost by deleting the BIOS folder

## Fixes
- Vulkan: added synchronization between render passes (fixes flickering/missing graphics with partial render passes, e.g. Rayman first level)
- Audio no longer dies when exiting with Select+Start (default Power Off hotkey removed so shutdown isn't interrupted by an external kill)

## Display
- Vulkan rotated presentation for portrait panels: detects a portrait swap chain and rotates the display, post-processing shaders and menus to landscape
- Menu scale capped at 0.8 so menus aren't oversized on high-resolution panels (layout stays centered)

## Settings
- New "Mixed Batches" toggle (GPU settings, default on)
- New "Threaded Presentation" toggle for OpenGL
- "Use Software Renderer For Readbacks" now defaults to on (fixes slowdown in games that read back VRAM, e.g. Need for Speed: High Stakes)
- "Scaled Dithering" now defaults to on
- "PGXP Geometry Correction" stays off by default (CPU cost)
- "Disable Mailbox Presentation" now defaults to off
- Power Off hotkey (Select+Start) no longer bound by default

## Launcher / Installer
- First run: BIOS folder now found on the first launch (no restart needed)
