<div align="center">

<img src="assets/gazedesk.png" alt="GazeDesk icon" width="84" />

# GazeDesk

**A lightweight, music-reactive ASCII cat companion live wallpaper for Windows 11 & Linux.**

[![Latest Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=38bdf8)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Platform](https://img.shields.io/badge/platform-Windows%2011%20%7C%20Linux-a855f7?style=flat-square)](#download)
[![Engine](https://img.shields.io/badge/engine-Native%20C11-22c55e?style=flat-square)](#how-it-works)
[![License](https://img.shields.io/badge/license-MIT-64748b?style=flat-square)](LICENSE)

*Follows your cursor across the screen, head-bobs & vibes live to whatever music is playing on your laptop, purrs with happy `^ ^` eyes when clicked, floats over any custom wallpaper photo, and updates itself with one click.*

</div>

---

## 12-Cat Collection (`Cozy & Alive` + `Classic / Fierce`)

<p align="center">
  <img src="assets/preview-cats.png" alt="GazeDesk 12 Cat Collection" width="100%" />
</p>

---

## Download

Grab the latest standalone binary from [**GitHub Releases**](https://github.com/Tuxler2/GazeDesk/releases/latest) — single file, zero install or Python required:

| Platform | Download | Notes |
| --- | --- | --- |
| **Windows 10 / 11 (x64)** | [**`GazeDesk.exe`**](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk.exe) | Double-click to open Studio · DirectComposition behind desktop icons · WASAPI live music capture |
| **Linux (x86_64)** | [**`GazeDesk-x86_64.AppImage`**](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk-x86_64.AppImage) | `chmod +x GazeDesk-x86_64.AppImage && ./GazeDesk-x86_64.AppImage` · PipeWire/PulseAudio live music capture |

> **Built-In Auto-Updates & Changelog Pop-up:** Whenever a new release is published, GazeDesk pops up a mini dialog showing **What's New** with a one-click **Update & Restart** button — downloads, swaps, and restarts both Studio and your live wallpaper automatically.

---

## Features

- **Live Music Vibe (Real System Audio)** — Captures audio directly from your laptop (Spotify, YouTube, Discord, games) using native Windows **WASAPI Loopback** / Linux **PipeWire-PulseAudio** (`~0.1%` CPU). Your cat head-bobs on every kick drum, tilts left-right with the groove, bounces its ears, and pulses a beat-synced neon aura.
- **12 Interactive Cat Designs** — 6 *Cozy & Alive* breeds (Cozy Tabby, Snow Lynx, Velvet Siamese, Mocha Kitten, Holo-Cat, Midnight Cat) + 6 *Classic / Fierce* breeds (Fierce Tabby, Wild Lynx, Royal Siamese, Fluffy Kitten, Cyber Mecha, Shadow Panther) with 11 color themes.
- **Alive Companion Animations** — Click to **Pet / Purr** (happy `^ ^` smiling eyes + warm purr wiggle), curious idle head-tilts, natural blinking, independent ear twitches, and swaying whiskers.
- **Custom Photo Backdrop + Auto Color Adapt** — Drop any wallpaper photo into the **Photo** tab to float your cat on top (`Float on Top` or `Hologram Glow`) and automatically adapt your cat's coat & eyes to match the photo.
- **Zero-Overhead Native C11 Engine** — Runs at `~1–4%` CPU and `~12 MB` RAM, pauses automatically when playing fullscreen games/videos, and exits the Studio UI completely when closed.

---

## Publishing a New Update

Whenever you want to push a new update to yourself and your friend:

```bash
bash scripts/release.sh 0.4.0 $'- New feature 1\n- New feature 2'
```

This bumps the version, rebuilds both `GazeDesk.exe` and `GazeDesk-x86_64.AppImage`, pushes to GitHub, and publishes the Release so the **Update Available** pop-up with your changelog appears automatically inside GazeDesk.

---

## Building from Source

Requirements: `gcc`, `python3`, and `zig` (for cross-compiling `GazeDesk.exe` from Linux).

```bash
git clone https://github.com/Tuxler2/GazeDesk.git
cd GazeDesk
bash scripts/build-releases.sh
```

Outputs are placed in `dist/GazeDesk.exe` and `dist/GazeDesk-x86_64.AppImage`.

### CLI Flags (Both Platforms)
```text
GazeDesk                 Open GazeDesk Studio UI
GazeDesk --wallpaper     Run wallpaper engine directly
GazeDesk --stop          Stop running wallpaper
GazeDesk --status        Print JSON status & version
GazeDesk --benchmark     Measure native render FPS
```

---

## How It Works

- **Engine**: [`native/gazedesk_engine.c`](native/gazedesk_engine.c) — procedural ASCII/glyph tile renderer with pre-baked color filters.
  - **Windows 11 (24H2 / 25H2)**: Direct3D 11 + DirectComposition (`CreateSwapChainForComposition`) attached inside `Progman`'s native `WorkerW` layer so desktop icons stay 100% visible and clickable.
  - **Linux (X11)**: Zero-copy MIT-SHM desktop window lowered beneath all windows (`dwm`, `i3`, `bspwm`, XFCE, KDE, Openbox).
- **Audio Engine**: [`native/gazedesk_audio.h`](native/gazedesk_audio.h) — zero-dependency real-time bass/beat/groove analyzer (`WASAPI Loopback` on Windows, `parec` monitor on Linux).
- **Studio & Updater**: [`native/gazedesk_studio.h`](native/gazedesk_studio.h) + [`gazedesk/web/studio.html`](gazedesk/web/studio.html) — embedded loopback HTTP server, native WebView/app-mode window, and GitHub Releases self-updater.

## License

MIT — see [LICENSE](LICENSE).
