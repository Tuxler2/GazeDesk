<div align="center">

<img src="assets/gazedesk.png" alt="GazeDesk" width="88" />

# GazeDesk

**A lightweight, music-reactive ASCII companion and live desktop wallpaper studio — compiled to a single standalone C11 binary for Windows and Linux.**

[![Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=38bdf8)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Tuxler2/GazeDesk/total?style=flat-square&color=22c55e)](https://github.com/Tuxler2/GazeDesk/releases)
[![CI](https://img.shields.io/github/actions/workflow/status/Tuxler2/GazeDesk/ci.yml?style=flat-square&label=build)](https://github.com/Tuxler2/GazeDesk/actions)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20%7C%20Linux-a855f7?style=flat-square)](#installation)
[![Engine](https://img.shields.io/badge/engine-native%20C11-64748b?style=flat-square)](docs/ARCHITECTURE.md)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue?style=flat-square)](LICENSE)

[Download](https://github.com/Tuxler2/GazeDesk/releases/latest) · [Features](#features) · [Installation](#installation) · [Architecture & Modding](docs/ARCHITECTURE.md) · [HTTP API](docs/API.md) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)

<img src="assets/preview-studio.png" alt="GazeDesk Studio" width="100%" />

</div>

---

## Overview

GazeDesk renders a living, procedural ASCII-art companion directly on your desktop wallpaper layer. It tracks your cursor, reacts in real time to system audio (bass, mid, treble, and automatic BPM lock), lets you design or import your own custom characters with living animated eyes, and floats cleanly over built-in ambient scenes or custom wallpaper photos.

Everything compiles into **one zero-dependency executable** (~680 KB on Windows, ~1.2 MB AppImage on Linux) with an embedded Studio UI and one-click self-updater.

---

## Features

| Area | Details |
| --- | --- |
| **Visual Character Gallery** | 12 built-in cat breeds (*Cozy & Alive* + *Classic / Fierce*) plus unlimited custom creations, displayed as rendered portrait cards with live search, category filtering, 11 preset palettes, and custom RGB inks. |
| **Character Forge (3-Mode Creator)** | **Build** modular procedural SDF characters (heads, ears/horns/halos, patterns, mouths, proportions, randomizer), convert **From Image** (4-border Smart Cutout, Sobel ASCII Line Art, Portrait Halo, Dark/Light Key), or fine-tune with **Paint** + mirror symmetry and draggable living eyes — with a real-time animated ASCII preview. |
| **Music Intelligence & 3-Band Audio** | Captures system playback directly (WASAPI loopback with automatic device hot-switching on Windows; PulseAudio/PipeWire monitor on Linux). Computes 3 frequency bands (Bass / Mid / Treble), spectral-flux beat onsets, median **BPM tempo locking**, musical mood (`Chill`, `Groove`, `Hype`, `Bass Drop`), and active media track detection. |
| **Rich Behavior Catalog** | 5 music dance styles (*Headbob*, *Sway & Groove*, *Hyper Rave*, *Chill Lo-Fi*, *Soundwave Aura*), 5 living personalities (*Cozy*, *Playful*, *Sleepy*, *Hunter*, *Zen*), customizable left/right-click actions (*Purr*, *Wink*, *Bounce*, *Alert*, *Nap*, *Blink*, *Ripple*, *Sweep*), and 10 visual effects including treble-reactive *Sparkles*. |
| **Backdrop Studio** | 6 built-in ambient studio scenes (*Pure Solid*, *Spotlight*, *Aurora*, *Synth Grid*, *Starfield*, *Warm Ember*) plus custom photo import with *Fill / Fit / Center* modes, native 2-pass *Bokeh Blur*, *Darken*, *Float / Hologram* blending, and automatic companion palette matching. |
| **Direct Stage Positioning** | Drag your companion anywhere on the live preview, resize from corners or scroll wheel with magnetic center snap, or use the 9-point mini-desktop placement pad. |
| **Ultra-Light Native Engine** | ~1–4% CPU (~5 ms/frame at 1080p) and ~12 MB RAM; automatically pauses at 0% CPU whenever a fullscreen game or video is active. |
| **Open, Forkable & Documented** | GPLv3 licensed with complete [Architecture & Binary Format Specs](docs/ARCHITECTURE.md) and [Local HTTP/SSE API docs](docs/API.md). |

<p align="center">
  <img src="assets/preview-vibe.png" alt="Behavior & Music Intelligence" width="49%" />
  <img src="assets/preview-forge.png" alt="Character Forge 3-Mode Studio" width="49%" />
</p>

---

## Installation

### Prebuilt Binaries

| Platform | Download | Usage |
| --- | --- | --- |
| **Windows 10 / 11 (x64)** | [`GazeDesk.exe`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk.exe) | Double-click to open Studio, then click **Enable on Desktop** |
| **Linux (x86_64)** | [`GazeDesk-x86_64.AppImage`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk-x86_64.AppImage) | `chmod +x GazeDesk-x86_64.AppImage && ./GazeDesk-x86_64.AppImage` |

Enable **Start on Login** under *Settings* to launch your wallpaper automatically on boot.

### Command-Line Interface

```text
GazeDesk                  Open GazeDesk Studio GUI
GazeDesk --wallpaper      Run the live desktop wallpaper engine directly
GazeDesk --stop           Stop the running wallpaper daemon
GazeDesk --status         Print JSON status, PID, platform, and version
GazeDesk --benchmark      Run a headless 1080p native render benchmark
GazeDesk --version        Print version information
```

### Studio Keyboard Shortcuts

| Key | Action |
| --- | --- |
| `1` – `4` | Switch tabs (*Character*, *Behavior*, *Backdrop*, *Settings*) |
| `←` / `→` | Previous / next character |
| `M` | Toggle interactive Move & Resize mode on stage |
| `P` / `W` / `B` / `Space` | Purr / Wink / Preview Beat / Blink |
| `Ctrl+S` | Apply changes to live desktop |
| `Ctrl+Z` | Undo stroke inside Character Forge |
| `Double-click slider` | Reset any slider to its default value |

---

## Building from Source

GazeDesk has **zero runtime library dependencies** beyond standard OS desktop APIs (X11/MIT-SHM on Linux; Win32/D3D11/DirectComposition/WASAPI on Windows).

### Prerequisites

- **Linux native build**: `gcc` (or `clang`), `libx11-dev`, `libxext-dev`, `python3`, `pillow` (`pip install pillow`)
- **Windows cross-compile from Linux** *(optional)*: [`zig`](https://ziglang.org/) (`zig cc -target x86_64-windows-gnu`)
- **Linux AppImage packaging** *(optional)*: [`appimagetool`](https://github.com/AppImage/appimagetool)

### Quick Build (Linux)

```bash
git clone https://github.com/Tuxler2/GazeDesk.git
cd GazeDesk
python3 native/generate_assets.py
gcc -O3 -Wall -Wextra -std=c11 native/gazedesk_engine.c -o native/gazedesk-engine \
    -lX11 -lXext -lm -lpthread -ldl
./native/gazedesk-engine --status
```

### Full Release Build (Linux + Windows `.exe` + `.AppImage`)

```bash
bash scripts/build-releases.sh
# Outputs:
#   native/gazedesk-engine
#   dist/GazeDesk.exe
#   dist/GazeDesk-x86_64.AppImage
```

---

## Repository Structure

```text
GazeDesk/
├── native/
│   ├── gazedesk_engine.c       # Core C11 SDF/ASCII renderer, X11 & Win11 DComp backends, CLI
│   ├── gazedesk_audio.h        # WASAPI & PulseAudio/PipeWire 3-band DSP, BPM tracker, track info
│   ├── gazedesk_studio.h       # Embedded HTTP/SSE server, config/character storage, auto-updater
│   ├── generate_assets.py      # Packs web UI, icons, metadata & glyph masks into C headers
│   ├── gazedesk_assets.h       # Generated glyph/icon C byte arrays
│   └── gazedesk_web_assets.h   # Generated embedded Studio/Preview HTML & metadata
├── gazedesk/
│   ├── web/
│   │   ├── studio.html         # Studio UI, Visual Gallery, Music HUD & 3-Mode Character Forge
│   │   └── eye.html            # OffscreenCanvas Web Worker preview synced with C11 engine
│   └── ...                     # Python helpers & metadata definitions
├── docs/
│   ├── ARCHITECTURE.md         # Deep-dive engine design, Win11 wallpaper hook & binary specs
│   └── API.md                  # Full local HTTP REST & SSE API reference
├── scripts/
│   ├── build-releases.sh       # Reproducible multi-platform build script
│   └── release.sh              # Version bump, build, tag & GitHub Release automation
├── config.default.json         # Canonical default configuration schema
├── LICENSE                     # GNU General Public License v3.0
└── CONTRIBUTING.md             # Contributor & forking guide
```

---

## Forking, Modding & Extending

GazeDesk is intentionally self-contained and easy to study, fork, or extend:

- **Understand the internals & binary formats** (`.vgch` custom characters, `VEBG` backdrops, Windows 11 24H2/25H2 `Progman` + DirectComposition attachment, 3-band audio DSP): read **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**.
- **Build external tools, StreamDeck buttons, or custom frontends** against the running Studio server: read **[docs/API.md](docs/API.md)**.
- **Submit fixes, new breeds, or behaviors**: see **[CONTRIBUTING.md](CONTRIBUTING.md)**.

---

## License

GazeDesk is free software licensed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.
You are free to use, study, modify, fork, and redistribute it under the terms of the GPLv3 — including sharing your modified source code under the same license.
