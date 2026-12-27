<div align="center">

<img src="assets/gazedesk.png" alt="GazeDesk" width="92" />

# GazeDesk

**A 100% native C11 music-reactive ASCII companion and live desktop wallpaper studio for Windows 11 and Linux.**

[![Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=86efac&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Tuxler2/GazeDesk/total?style=flat-square&color=38bdf8&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/releases)
[![CI](https://img.shields.io/github/actions/workflow/status/Tuxler2/GazeDesk/ci.yml?style=flat-square&label=build&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/actions)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20%7C%20Linux-a855f7?style=flat-square&labelColor=11131a)](#download--install)
[![Language](https://img.shields.io/badge/C11-zero%20dependencies-64748b?style=flat-square&labelColor=11131a)](docs/ARCHITECTURE.md)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-3b82f6?style=flat-square&labelColor=11131a)](LICENSE)

[Download](https://github.com/Tuxler2/GazeDesk/releases/latest) · [Features](#features) · [Screenshots](#showcase) · [Build from Source](#building-from-source) · [Architecture](docs/ARCHITECTURE.md) · [File Formats](docs/FORMATS.md) · [Changelog](CHANGELOG.md)

<br />

<img src="assets/preview-gallery.png" alt="GazeDesk v0.5.0 Native C11 Studio" width="100%" />

</div>

---

## Why GazeDesk?

Most live wallpaper studios bundle Chromium, Electron, or heavy runtime frameworks that eat hundreds of megabytes of RAM. **GazeDesk compiles both the desktop wallpaper engine and the complete Studio GUI into a single ~730 KB native C11 executable** — zero browser windows, zero HTML, zero external runtime dependencies.

- **Instant Auto-Sync**: Every click, color change, animation toggle, or drag on the 1:1 stage syncs live to your desktop wallpaper automatically.
- **Music-Reactive & Alive**: Real-time 3-band audio analysis (Bass / Mid / Treble), spectral-flux beat detection, median BPM locking, and 6 standing idle animations.
- **Create Anything**: Design modular characters in **Character Forge**, convert **any photo** into a living animated ASCII companion (with 3D mouse parallax, scan waves, and orbiting sparks), or paint pixel-by-pixel with symmetry.
- **Native Performance**: Renders 1080p in ~5 ms/frame (~12 MB RAM) and automatically pauses at **0% CPU** when fullscreen games or videos run.
- **Built-in Updater**: Checks GitHub Releases in-app and updates itself in one click with release notes.

---

## Features

| Section | What You Can Do |
| --- | --- |
| **Gallery** | Pure visual ASCII art gallery featuring 12 built-in feline styles (*Soft* & *Sharp*) plus unlimited custom creations, instant palette swatches, and one-click **+ New** / **Edit Selected** into Character Forge. |
| **Behavior — Music** | System audio loopback (WASAPI on Windows with automatic device hot-switching; PulseAudio/PipeWire on Linux), live 28-bar spectrum & Now Playing readout, 5 dance styles (*Headbob*, *Sway & Groove*, *Hyper Rave*, *Chill Lo-Fi*, *Soundwave Aura*), beat rim glow, and sparkle bursts. |
| **Behavior — Animations** | 6 default standing animations (*Breathing*, *Floating*, *Vibe Bounce*, *Cozy Sleep*, *Alert Scan*, *Happy Purr*), 5 personalities (*Cozy*, *Playful*, *Sleepy*, *Hunter*, *Zen*), gaze tracking speed, living auras, periodic auto-animations, and left/right-click desktop reactions. |
| **Character Forge** | **Build** modular procedural SDF characters across 4 clean sub-tabs (*Shape*, *Head*, *Face*, *Colors*) with presets and a randomizer; **From Image** turns any photo into living ASCII (*Auto Cutout*, *Ink Sketch*, *Luma Pop*, *Soft Frame* × *Full Color*, *Theme Tint*, *Neon Edges*, *Duotone* + *3D Mouse Parallax*, *Energy Scan Wave*, *Orbiting Sparks*, optional living eyes); or **Paint** freely with mirror symmetry and undo. |
| **Backdrop** | 6 built-in ambient scenes (*Pure Solid*, *Spotlight*, *Aurora*, *Synth Grid*, *Starfield*, *Warm Ember*) or any custom wallpaper image with *Fill / Fit / Center* framing, 2-pass *Bokeh Blur*, *Darken*, *Overlay / Hologram* blending, and automatic companion palette matching. |
| **1:1 Stage & Controls** | Exact desktop-aspect stage showing real screen bounds; press **`M`** or click **Move & Size** to drag, corner-resize, or scroll-zoom your companion directly on screen. |
| **Settings** | Clean application-wide preferences: Wallpaper daemon status, Start on Login, Fullscreen Auto-Pause, FPS cap, in-app Update checker, Config folder quick-open, and reset defaults. |

---

## Showcase

<table>
  <tr>
    <td width="50%">
      <img src="assets/preview-behavior.png" alt="Behavior — Music Reactivity" width="100%" /><br />
      <sub><b>Behavior · Music</b> — Live 3-band spectrum, BPM lock, Now Playing & 5 dance styles</sub>
    </td>
    <td width="50%">
      <img src="assets/preview-animations.png" alt="Behavior — Standing Animations" width="100%" /><br />
      <sub><b>Behavior · Animations</b> — 6 standing animations, personalities, auras & periodic triggers</sub>
    </td>
  </tr>
  <tr>
    <td width="50%">
      <img src="assets/preview-forge.png" alt="Character Forge — Build Mode" width="100%" /><br />
      <sub><b>Character Forge · Build</b> — Procedural SDF sculpting with live animated ASCII preview</sub>
    </td>
    <td width="50%">
      <img src="assets/preview-image-forge.png" alt="Character Forge — Living Image Creator" width="100%" /><br />
      <sub><b>Character Forge · From Image</b> — Turn any image into a living ASCII companion with 3D parallax & FX</sub>
    </td>
  </tr>
</table>

---

## Download & Install

### Prebuilt Releases (Recommended)

| Platform | Download | Run |
| --- | --- | --- |
| **Windows 10 / 11 (x64)** | [`GazeDesk.exe`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk.exe) | Double-click `GazeDesk.exe` — Studio opens and syncs live to your desktop |
| **Linux (x86_64)** | [`GazeDesk-x86_64.AppImage`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk-x86_64.AppImage) | `chmod +x GazeDesk-x86_64.AppImage && ./GazeDesk-x86_64.AppImage` |

> **Tip:** Enable **Start on Login** inside *Settings* to launch the wallpaper automatically at startup.
> Windows 11 24H2 & 25H2 are natively supported via Direct3D 11 + DirectComposition behind `SHELLDLL_DefView` so desktop icons stay visible and clickable.

### Quick Install Scripts

- **Windows (PowerShell)**: Installs standalone `GazeDesk.exe` to `%LOCALAPPDATA%\GazeDesk`, creates Start Menu / Desktop shortcuts, and registers optional autostart:
  ```powershell
  powershell -ExecutionPolicy Bypass -File scripts/install-windows.ps1
  ```
- **Linux**: Builds from source, installs to `~/.local/bin/gazedesk`, and adds an application launcher entry:
  ```bash
  bash scripts/install-linux.sh
  ```

---

## Usage & Shortcuts

### CLI Commands

```text
GazeDesk                      Launch GazeDesk Studio (default)
GazeDesk --wallpaper          Run the live desktop wallpaper engine directly
GazeDesk --stop               Stop the running wallpaper daemon
GazeDesk --status             Print JSON status (running, PID, platform, version)
GazeDesk --benchmark          Run a headless 1080p render speed benchmark
GazeDesk --dump-frame out.ppm Render a single frame to PPM for inspection
GazeDesk --config <path>      Run wallpaper engine with a custom config file
```

### Studio Shortcuts

| Input | Action |
| --- | --- |
| `1` – `4` | Switch tabs (*Gallery*, *Behavior*, *Backdrop*, *Settings*) |
| `M` | Toggle interactive **Move & Size** mode on the 1:1 preview stage |
| `Mouse Wheel` | Zoom character (in Move & Size mode) or source image (in Image Forge) |
| `Esc` | Close Character Forge, File Picker, or exit Move & Size mode |
| `Drag & Drop` *(Windows)* | Drop any PNG/JPG/BMP onto the window to import as Backdrop or Image Forge source |

---

## Building from Source

GazeDesk requires **zero external runtime libraries** beyond standard OS desktop APIs (X11 + MIT-SHM on Linux; Win32 + Direct3D 11 + DirectComposition + WASAPI on Windows).

### Dependencies

```bash
# Debian / Ubuntu
sudo apt install gcc make libx11-dev libxext-dev python3 python3-pil fonts-dejavu-core

# Arch Linux
sudo pacman -S gcc make libx11 libxext python python-pillow ttf-dejavu
```

### Compile & Run

```bash
git clone https://github.com/Tuxler2/GazeDesk.git
cd GazeDesk

make                # Build native Linux binary (native/gazedesk-engine)
make run            # Launch GazeDesk Studio
make benchmark      # Run 1080p native render benchmark
make asan           # Build with AddressSanitizer + UBSan for development
```

### Cross-Compile Windows `.exe` & Linux `.AppImage`

With [`zig`](https://ziglang.org/) (`0.13+`) installed on Linux, you can build both release binaries in one command:

```bash
make windows        # Cross-compile dist/GazeDesk.exe via zig cc
make releases       # Regenerate assets + build Linux binary, dist/GazeDesk.exe & dist/GazeDesk-x86_64.AppImage
```

---

## Repository Structure

```text
GazeDesk/
├── Makefile                    # Standard build targets (all, assets, run, benchmark, asan, windows, releases)
├── config.default.json         # Canonical default configuration schema
├── native/
│   ├── gazedesk_engine.c       # Core C11 SDF/ASCII renderer, X11 & Win11 D3D11/DComp wallpaper engine, CLI
│   ├── gazedesk_studio.h       # Native Studio window (Win32 DIB + X11 double-buffered MIT-SHM), tabs & stage
│   ├── gazedesk_ui.h           # Zero-dependency immediate-mode 2D UI toolkit (AA rounded cards, sliders, fonts)
│   ├── gazedesk_forge.h        # 3-mode Character Forge (procedural SDF Build, Living Image Creator, Paint)
│   ├── gazedesk_filepicker.h   # Native in-app image browser with thumbnails (Linux) & Win32 file dialog bridge
│   ├── gazedesk_platform.h     # Config/character I/O, per-PID daemon signaling, autostart, GitHub self-updater
│   ├── gazedesk_audio.h        # WASAPI & PulseAudio/PipeWire 3-band audio DSP, BPM tracker & Now Playing
│   ├── gazedesk_assets.h       # Generated ASCII glyph & palette tables
│   ├── gazedesk_font.h         # Generated anti-aliased UI bitmap font tables
│   ├── gazedesk_web_assets.h   # Generated embedded default config & window icon byte arrays
│   ├── gazedesk_win.rc         # Windows executable icon & version metadata resource
│   ├── generate_assets.py      # Self-contained asset header generator (Pillow / Cairo)
│   └── stb_image.h             # Single-header PNG/JPG/BMP decoder (public domain)
├── docs/
│   ├── ARCHITECTURE.md         # Rendering pipeline, Win11 DComp hook, X11 double-buffering & audio DSP
│   └── FORMATS.md              # Binary & JSON specs for config.json, .vgch characters & VEBG backdrops
├── tools/
│   └── win_diag.c              # Standalone Windows 11 Progman/WorkerW/DComp diagnostic utility
├── scripts/
│   ├── build-releases.sh       # Reproducible multi-platform release builder
│   ├── install-linux.sh        # Native Linux source installer
│   ├── install-windows.ps1     # Standalone Windows installer & shortcut creator
│   └── release.sh              # Version tag & GitHub Release helper
├── assets/                     # App icons and Studio screenshots
├── CONTRIBUTING.md             # Contributor, developer & forking guide
├── CHANGELOG.md                # Release history
└── LICENSE                     # GNU General Public License v3.0
```

---

## Contributing & Modding

GazeDesk is designed to be readable, hackable, and easy to fork:

- Read **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** to understand the rendering loop, Win11 DirectComposition wallpaper hook, and audio DSP.
- Read **[docs/FORMATS.md](docs/FORMATS.md)** to build external `.vgch` character generators, theme tools, or `VEBG` backdrop converters.
- Check **[CONTRIBUTING.md](CONTRIBUTING.md)** for build checks, AddressSanitizer workflow, and PR guidelines.

---

## License

GazeDesk is free software licensed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.
You are free to use, study, modify, fork, and redistribute it under the terms of the GPLv3.
