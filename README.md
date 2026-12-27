<div align="center">

<img src="assets/gazedesk.png" alt="GazeDesk" width="96" />

# GazeDesk

**A 100% native C11 music-reactive ASCII companion and live desktop wallpaper studio for Windows 11 and Linux.**

[![Release](https://img.shields.io/github/v/release/Tuxler2/GazeDesk?style=flat-square&color=86efac&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Tuxler2/GazeDesk/total?style=flat-square&color=38bdf8&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/releases)
[![CI](https://img.shields.io/github/actions/workflow/status/Tuxler2/GazeDesk/ci.yml?style=flat-square&label=build&labelColor=11131a)](https://github.com/Tuxler2/GazeDesk/actions)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20%7C%20Linux-a855f7?style=flat-square&labelColor=11131a)](#download--install)
[![Language](https://img.shields.io/badge/C11-zero%20dependencies-64748b?style=flat-square&labelColor=11131a)](docs/ARCHITECTURE.md)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-3b82f6?style=flat-square&labelColor=11131a)](LICENSE)

[Download](https://github.com/Tuxler2/GazeDesk/releases/latest) · [Collections](#30-built-in-companions-3-collections) · [Features](#features) · [Build from Source](#building-from-source) · [Architecture](docs/ARCHITECTURE.md) · [File Formats](docs/FORMATS.md) · [Changelog](CHANGELOG.md)

<br />

<img src="assets/preview-gallery.png" alt="GazeDesk Native C11 Studio" width="100%" />

</div>

---

## Why GazeDesk?

Most live wallpaper tools bundle Electron, Chromium, or heavy runtimes that eat hundreds of megabytes of RAM. **GazeDesk compiles both the desktop wallpaper engine and the full Studio GUI into a single ~740 KB native C11 executable** — zero browser windows, zero external runtime dependencies.

- **30 Built-in Companions Across 3 Collections**: **10 Cats**, **10 Mecha** (CRT bots, DJ synth-helms, Gundam V-fin armor, orbital AI cores, stealth drones), and **10 Mythic** creatures (Kitsune, Night Owl, Ember Dragon, Frost Wolf, Astral Ghost, Moon Bunny, Shadow Bat, Oni Guardian, Cosmic Panda, Lunar Moth) — plus unlimited custom characters.
- **Instant Auto-Sync**: Every click, palette change, standing animation, or stage drag syncs live to your desktop wallpaper automatically.
- **Music-Reactive & Alive**: Real-time 3-band system audio analysis (Bass / Mid / Treble), beat onset detection, median BPM locking, live equalizer mouths on Mecha screens, and 6 standing idle animations.
- **3-Mode Character Forge**: Sculpt custom Cats, Mecha & Mythic characters with a crisp full-resolution **Live ASCII** stage, convert **any photo** into an animated ASCII companion with 3D mouse parallax & FX, or paint freely with mirror symmetry.
- **Native Performance**: Renders 1080p in ~5–10 ms/frame (~12 MB RAM) and automatically pauses at **0% CPU** whenever fullscreen games or videos are running.
- **Built-in Updater**: Checks GitHub Releases in-app and updates itself in one click with release notes.

---

## 30 Built-in Companions (3 Collections)

<div align="center">
  <img src="assets/preview-collections.png" alt="GazeDesk 30 Built-in Companions — 10 Cats, 10 Mecha, 10 Mythic" width="92%" />
  <br />
  <sub><b>Top 2 rows:</b> Cats (10) &nbsp;·&nbsp; <b>Middle 2 rows:</b> Mecha (10) &nbsp;·&nbsp; <b>Bottom 2 rows:</b> Mythic (10) — every character adapts to all 11 color palettes and custom RGB themes.</sub>
</div>

---

## Features

| Section | What You Can Do |
| --- | --- |
| **Gallery** | Pure visual ASCII gallery organized into **Cats**, **Mecha**, **Mythic**, and **Custom** sections (`All` view shows sectioned groups), instant palette swatches, and one-click **+ New** / **Edit Selected** into Character Forge. |
| **Behavior — Music** | System audio loopback (WASAPI on Windows with automatic device hot-switching; PulseAudio/PipeWire on Linux), live 28-bar spectrum & Now Playing readout, 5 dance styles (*Headbob*, *Sway & Groove*, *Hyper Rave*, *Chill Lo-Fi*, *Soundwave Aura*), beat rim glow, and sparkle bursts. |
| **Behavior — Animations** | 6 default standing animations (*Breathing*, *Floating*, *Vibe Bounce*, *Cozy Sleep*, *Alert Scan*, *Happy Purr*), 5 personalities (*Cozy*, *Playful*, *Sleepy*, *Hunter*, *Zen*), gaze tracking speed, living auras, periodic auto-animations, and left/right-click desktop reactions. |
| **Character Forge** | Full-resolution **Live ASCII** center stage (zero blurry upscaling) with **Build** mode (12 Cat/Mecha/Mythic presets, 10 head silhouettes, 10 headgear, 10 accessories, 8 markings, 8 expressions, 3 color rails), **From Image** (*Auto Cutout*, *Ink Sketch*, *Luma Pop*, *Soft Frame* + *3D Mouse Parallax*, *Energy Scan Wave*, *Orbiting Sparks*), and mirror-symmetry **Paint** mode. |
| **Backdrop** | 6 built-in ambient scenes (*Pure Solid*, *Spotlight*, *Aurora*, *Synth Grid*, *Starfield*, *Warm Ember*) or any custom wallpaper image with *Fill / Fit / Center* framing, 2-pass *Bokeh Blur*, *Darken*, *Overlay / Hologram* blending, and automatic companion palette matching. |
| **1:1 Stage & Controls** | Exact desktop-aspect stage showing real screen bounds; press **`M`** or click **Move & Size** to drag, corner-resize, or scroll-zoom your companion directly on screen. |
| **Settings** | Clean application-wide preferences: Wallpaper daemon status, Start on Login, Fullscreen Auto-Pause, FPS cap, in-app Update checker, Config folder quick-open, and reset defaults. |

---

## Showcase

<table>
  <tr>
    <td width="50%">
      <img src="assets/preview-mythic.png" alt="Gallery — Mythic Collection" width="100%" /><br />
      <sub><b>Gallery · Mythic</b> — 10 Mythic &amp; Cosmic companions with pure visual ASCII browsing</sub>
    </td>
    <td width="50%">
      <img src="assets/preview-forge.png" alt="Character Forge — Live ASCII Build Stage" width="100%" /><br />
      <sub><b>Character Forge · Build</b> — Crisp Live ASCII stage with Cat, Mecha &amp; Mythic modular parts</sub>
    </td>
  </tr>
  <tr>
    <td width="50%">
      <img src="assets/preview-behavior.png" alt="Behavior — Music Reactivity" width="100%" /><br />
      <sub><b>Behavior · Music</b> — Live 3-band spectrum, BPM lock, Now Playing &amp; 5 dance styles</sub>
    </td>
    <td width="50%">
      <img src="assets/preview-animations.png" alt="Behavior — Standing Animations" width="100%" /><br />
      <sub><b>Behavior · Animations</b> — 6 standing animations, personalities, auras &amp; periodic triggers</sub>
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

### 1. Install Build Dependencies (by Linux Distribution)

#### Debian / Ubuntu / Linux Mint / Pop!_OS
```bash
sudo apt update && sudo apt install -y gcc make libx11-dev libxext-dev python3 python3-pil fonts-dejavu-core
```

#### Arch Linux / Manjaro / EndeavourOS / CachyOS
```bash
sudo pacman -S --needed gcc make libx11 libxext python python-pillow ttf-dejavu
```

#### Fedora / Nobara / RHEL / CentOS Stream
```bash
sudo dnf install -y gcc make libX11-devel libXext-devel python3 python3-pillow dejavu-sans-mono-fonts dejavu-sans-fonts
```

#### openSUSE Tumbleweed / Leap
```bash
sudo zypper install -y gcc make libX11-devel libXext-devel python3 python3-Pillow dejavu-fonts
```

#### Void Linux
```bash
sudo xbps-install -Sy gcc make libX11-devel libXext-devel python3 python3-Pillow dejavu-fonts-ttf
```

#### Alpine Linux
```bash
sudo apk add gcc musl-dev make libx11-dev libxext-dev python3 py3-pillow font-dejavu
```

#### NixOS (temporary build shell)
```bash
nix-shell -p gcc gnumake xorg.libX11 xorg.libXext python3 python3Packages.pillow dejavu_fonts
```

#### Gentoo
```bash
sudo emerge --ask sys-devel/gcc dev-build/make x11-libs/libX11 x11-libs/libXext dev-python/pillow media-fonts/dejavu
```

> **Note:** `python3`, `pillow`, and `dejavu` fonts are only needed if you run `make assets` to regenerate embedded headers. To simply compile the checked-in C sources, only `gcc`, `make`, `libX11`, and `libXext` headers are required!
> For music reactivity on Linux, ensure `pulseaudio-utils` (`pactl` / `parec`) or `pipewire-pulse` is installed (default on most desktop distros).

### 2. Clone, Compile & Run

```bash
git clone https://github.com/Tuxler2/GazeDesk.git
cd GazeDesk

make                # Build native Linux binary (native/gazedesk-engine)
make run            # Launch GazeDesk Studio
make benchmark      # Run 1080p native render benchmark
make asan           # Build with AddressSanitizer + UBSan for development
make install        # Install native binary to ~/.local/bin/gazedesk + desktop launcher
```

### 3. Cross-Compile Windows `.exe` & Linux `.AppImage`

With [`zig`](https://ziglang.org/) (`0.13+`) installed on Linux, build all release artifacts in one command:

```bash
make windows        # Cross-compile dist/GazeDesk.exe via zig cc
make releases       # Regenerate assets + build Linux binary, dist/GazeDesk.exe & dist/GazeDesk-x86_64.AppImage
```

---

## Repository Structure

```text
GazeDesk/
├── Makefile                    # Standard build targets (all, assets, run, benchmark, asan, windows, releases)
├── .gitattributes              # Marks generated/vendored headers for accurate GitHub language stats
├── config.default.json         # Canonical default configuration schema
├── native/
│   ├── gazedesk_engine.c       # Core C11 SDF/ASCII renderer, X11 & Win11 D3D11/DComp wallpaper engine, CLI
│   ├── gazedesk_collections.h  # Dedicated procedural ASCII renderers for Mecha (10) & Mythic (10)
│   ├── gazedesk_studio.h       # Native Studio window (Win32 DIB + X11 double-buffered MIT-SHM), tabs & stage
│   ├── gazedesk_ui.h           # Zero-dependency immediate-mode 2D UI toolkit (AA rounded cards, sliders, fonts)
│   ├── gazedesk_forge.h        # 3-mode Character Forge (Live ASCII Build stage, Living Image Creator, Paint)
│   ├── gazedesk_filepicker.h   # Native in-app image browser with thumbnails (Linux) & Win32 file dialog bridge
│   ├── gazedesk_platform.h     # Config/character I/O, per-PID daemon signaling, autostart, GitHub self-updater
│   ├── gazedesk_audio.h        # WASAPI & PulseAudio/PipeWire 3-band audio DSP, BPM tracker & Now Playing
│   ├── gazedesk_assets.h       # Generated ASCII glyph & palette tables
│   ├── gazedesk_font.h         # Generated anti-aliased UI bitmap font tables
│   ├── gazedesk_embedded.h     # Generated embedded default config & window icon byte arrays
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
