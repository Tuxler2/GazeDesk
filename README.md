<div align="center">

<img src="assets/veille.png" alt="GazeDesk icon" width="84" />

# GazeDesk

**A lightweight, cursor-tracking ASCII live wallpaper app for Windows 11 & Linux.**

[![Latest Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=38bdf8)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Platform](https://img.shields.io/badge/platform-Windows%2011%20%7C%20Linux-a855f7?style=flat-square)](#download)
[![Engine](https://img.shields.io/badge/engine-Native%20C11-22c55e?style=flat-square)](#how-it-works)
[![License](https://img.shields.io/badge/license-MIT-64748b?style=flat-square)](LICENSE)

*Follows your cursor smoothly across your desktop — with 12 interactive cats, 10 engraved eyes, custom background photo overlays, and built-in one-click updates.*

</div>

---

## Preview

### 12-Cat Collection (`Cozy & Alive` + `Classic / Fierce`)
<p align="center">
  <img src="assets/preview-cats.png" alt="GazeDesk 12 Cat Collection" width="100%" />
</p>

### Normal Eyes (10 Palettes)
<p align="center">
  <img src="assets/preview-eyes.png" alt="GazeDesk Normal Eyes" width="100%" />
</p>

---

## Download

Grab the latest standalone binary from [**GitHub Releases**](https://github.com/Tuxler2/GazeDesk/releases/latest) — single file, zero install or Python required:

| Platform | Download | Notes |
| --- | --- | --- |
| **Windows 10 / 11 (x64)** | [**`GazeDesk.exe`**](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk.exe) | Double-click to open Studio · Native DirectComposition behind desktop icons |
| **Linux (x86_64)** | [**`GazeDesk-x86_64.AppImage`**](https://github.com/Tuxler2/GazeDesk/releases/latest/download/GazeDesk-x86_64.AppImage) | `chmod +x GazeDesk-x86_64.AppImage && ./GazeDesk-x86_64.AppImage` |

> **Auto-Updates Built In:** Once you have `v2.1.0` or newer, you never need to download the `.exe` or `.AppImage` manually again. When a new version is out, GazeDesk shows an **Update** button right in the top bar (and under **Settings → App Updates**) that downloads, swaps, and restarts automatically.

---

## Features

- **12 Interactive Cat Designs** — 6 *Cozy & Alive* breeds (Cozy Tabby, Snow Lynx, Velvet Siamese, Mocha Kitten, Holo-Cat, Midnight Cat) + 6 *Classic / Fierce* breeds (Fierce Tabby, Wild Lynx, Royal Siamese, Fluffy Kitten, Cyber Mecha, Shadow Panther), with head-tilt tracking, blinking, ear twitches, and swaying whiskers.
- **10 Engraved Normal Eyes** — Carmine, Tawny, Prism, Hazel, Verdigris, Vesper, Cinder, Nacre, Glacier, and Solstice — framed cleanly at any zoom level with opposing iris caustics and twin catchlights.
- **Custom Background Image + Auto Color Adapt** — Drop any wallpaper photo into the **Backdrop** tab to float your cat or eye on top of it (`Float on Top` or `Hologram Glow`) and automatically adapt the fur/iris palette to match your photo.
- **Effects & Triggers** — Moving light, night vision, heartbeat dilation, orbit glint, engraving mode, halo, ripples, comets, beams, tears, and click actions.
- **Zero-Overhead Native Engine** — Written in C11 (`~1–4%` CPU, `~12 MB` RAM), pauses automatically when playing fullscreen games or videos, and exits the Studio UI completely when closed.

---

## Publishing a New Update

Whenever you want to ship a new version to yourself and your friend:

```bash
bash scripts/release.sh 2.2.0 "Short description of what changed"
```

This automatically bumps the version, builds both `GazeDesk.exe` and `GazeDesk-x86_64.AppImage`, pushes to GitHub, and creates a new Release so everyone gets the **Update** button inside the app.

---

## Building from Source

Requirements: `gcc`, `python3`, and `zig` (for cross-compiling the Windows `.exe` from Linux).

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

- **Engine**: [`native/veille_engine.c`](native/veille_engine.c) — procedural ASCII/glyph tile renderer with pre-baked color filters.
  - **Windows 11 (24H2 / 25H2)**: Direct3D 11 + DirectComposition (`CreateSwapChainForComposition`) attached inside `Progman`'s native `WorkerW` layer so desktop icons stay 100% visible and clickable.
  - **Linux (X11)**: Zero-copy MIT-SHM desktop window lowered beneath all windows (`dwm`, `i3`, `bspwm`, XFCE, KDE, Openbox).
- **Studio & Updater**: [`native/veille_studio.h`](native/veille_studio.h) + [`veille_wallpaper/web/studio.html`](veille_wallpaper/web/studio.html) — embedded loopback HTTP server, WebView/app-mode window, and native WinHTTP / `curl` GitHub Releases self-updater.

## License

MIT — see [LICENSE](LICENSE).
