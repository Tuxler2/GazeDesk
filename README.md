<div align="center">

<img src="assets/gazedesk.png" alt="GazeDesk" width="88" />

# GazeDesk

**A lightweight, music-reactive animated cat companion that lives on your desktop wallpaper.**

[![Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=38bdf8)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Tuxler2/GazeDesk/total?style=flat-square&color=22c55e)](https://github.com/Tuxler2/GazeDesk/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20%7C%20Linux-a855f7?style=flat-square)](#installation)
[![Engine](https://img.shields.io/badge/engine-native%20C11-64748b?style=flat-square)](#architecture)
[![License](https://img.shields.io/badge/license-MIT-64748b?style=flat-square)](LICENSE)

[Download](https://github.com/Tuxler2/GazeDesk/releases/latest) · [Features](#features) · [Installation](#installation) · [Architecture](#architecture) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)

<img src="assets/preview-studio.png" alt="GazeDesk Studio" width="100%" />

</div>

---

## Overview

GazeDesk renders a living ASCII-art cat as your desktop wallpaper. It follows your cursor, reacts to whatever audio your system is playing, and can float over any photo you choose. It ships as a single native executable with no installer, runtime or dependencies, and keeps itself up to date.

## Features

| | |
| --- | --- |
| **Music reactivity** | Captures system audio (WASAPI loopback on Windows, PulseAudio/PipeWire on Linux). The cat head-bobs on bass, sways with the groove and pulses a beat-synced aura. |
| **12 cat breeds** | Six *Cozy & Alive* and six *Classic / Fierce* designs, each with 11 colour themes and optional custom palettes. |
| **Companion behaviour** | Cursor tracking, blinking, idle head-tilts, ear twitches, and purring on click. |
| **Photo backdrop** | Import any image; the cat floats over it (or blends as a hologram) and can auto-adapt its palette to the photo. |
| **Studio** | Built-in editor with live preview, real-time audio spectrum, per-effect toggles and keyboard shortcuts. |
| **Low footprint** | Roughly 1–4 % CPU and ~12 MB RAM; pauses automatically when a fullscreen app is running. |
| **Self-updating** | Checks GitHub Releases, shows the changelog, and updates and restarts in one click. |

<p align="center"><img src="assets/preview-vibe.png" alt="Vibe panel" width="80%" /></p>

## Installation

| Platform | Download | Run |
| --- | --- | --- |
| Windows 10 / 11 (x64) | [`GazeDesk.exe`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk.exe) | Double-click to open Studio |
| Linux (x86_64) | [`GazeDesk-x86_64.AppImage`](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk-x86_64.AppImage) | `chmod +x GazeDesk-x86_64.AppImage && ./GazeDesk-x86_64.AppImage` |

Open Studio, pick a cat, then press **Apply Changes**. Enable **Start on Login** under *Setup* to launch automatically.

### Command line

```text
GazeDesk                 Open Studio
GazeDesk --wallpaper     Run the wallpaper engine directly
GazeDesk --stop          Stop the running wallpaper
GazeDesk --status        Print JSON status and version
GazeDesk --benchmark     Measure native render performance
```

## Keyboard shortcuts (Studio)

| Key | Action |
| --- | --- |
| `1`–`4` | Switch section |
| `P` / `B` / `Space` | Purr / test beat / blink |
| `Ctrl+S` | Apply changes |
| Double-click a slider | Reset to default |

## Architecture

- **Engine** — [`native/gazedesk_engine.c`](native/gazedesk_engine.c): procedural glyph renderer in C11.
  - *Windows*: Direct3D 11 + DirectComposition behind the desktop icon layer.
  - *Linux (X11)*: MIT-SHM window lowered beneath all other windows.
- **Audio** — [`native/gazedesk_audio.h`](native/gazedesk_audio.h): dependency-free bass / beat / groove analyser.
- **Studio & updater** — [`native/gazedesk_studio.h`](native/gazedesk_studio.h) and [`gazedesk/web/`](gazedesk/web): embedded loopback HTTP server serving an HTML/CSS/JS interface, plus a GitHub Releases updater.
- **Assets** are generated into C headers by [`native/generate_assets.py`](native/generate_assets.py), so the result is one self-contained binary.

## Building from source

Requirements: `gcc`, `python3` (with Pillow), `zig` (cross-compiles the Windows build), `appimagetool`.

```bash
git clone https://github.com/Tuxler2/GazeDesk.git
cd GazeDesk
bash scripts/build-releases.sh     # outputs to dist/
```

## Releasing

Maintainers publish with a single command; it bumps the version, rebuilds both binaries, pushes and creates the GitHub Release:

```bash
bash scripts/release.sh 0.4.0 $'- Feature one\n- Fix two'
```

## Contributing

Issues and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Released under the [MIT License](LICENSE).
