<div align="center">

<img src="assets/glimdesk.png" alt="GlimDesk" width="96" />

# GlimDesk

**A 100% native C11 music-reactive ASCII companion and live desktop wallpaper studio for Windows 11 and Linux.**

[![Release](https://img.shields.io/github/v/release/Tuxler2/GlimDesk?style=flat-square&color=86efac&labelColor=11131a)](https://github.com/Tuxler2/GlimDesk/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/Tuxler2/GlimDesk/total?style=flat-square&color=38bdf8&labelColor=11131a)](https://github.com/Tuxler2/GlimDesk/releases)
[![CI](https://img.shields.io/github/actions/workflow/status/Tuxler2/GlimDesk/ci.yml?style=flat-square&label=build&labelColor=11131a)](https://github.com/Tuxler2/GlimDesk/actions)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20%7C%20Linux-a855f7?style=flat-square&labelColor=11131a)](#download--install)
[![Language](https://img.shields.io/badge/C11-zero%20dependencies-64748b?style=flat-square&labelColor=11131a)](docs/ARCHITECTURE.md)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-3b82f6?style=flat-square&labelColor=11131a)](LICENSE)

[Download](https://github.com/Tuxler2/GlimDesk/releases/latest) · [Collections](#45-built-in-companions-3-collections) · [Features](#features) · [Build from Source](#building-from-source) · [Architecture](docs/ARCHITECTURE.md) · [File Formats](docs/FORMATS.md) · [Changelog](CHANGELOG.md)

<br />

<img src="assets/preview-gallery.png" alt="GlimDesk Native C11 Studio" width="100%" />

</div>

---

## Why GlimDesk?

Most live wallpaper tools bundle Electron, Chromium, or heavy runtimes that eat hundreds of megabytes of RAM. **GlimDesk compiles both the desktop wallpaper engine and the full Studio GUI into a single ~1.4 MB native C11 executable** — zero browser windows, zero external runtime dependencies.

- **45 Built-in Companions Across 3 Collections**: **15 Creatures** (Cats, Kitsune, Owl, Dragon, Wolf, Bunny, Bat, Panda, Moth, Tree Frog, Coral Axolotl), **15 Unique Mecha** (CRT Bot, DJ Synth, Nova AI Core, Gundam V-Fin, Cyber Fox, Cylon Stealth Drone, Byte Cube, Winged Valkyrie, Full-Visor Dome, Arcade Cabinet, Tri-Optic Stealth, Boombox Stereo, Spider Turret, Brass Deep-Sea Mech, Holo-Crystal Matrix), and **15 Cosmic Entities** (Astral Ghost, Oni Mask, Ringed Saturn, Crescent Moon, Solar Eclipse, Ophanim Seraph, Ember Flame, Storm Cloud, Crystal Spire, Void Black Hole, Masquerade Mask, Harvest Lantern, Arcane Wizard Hat, Crowned Slime, Spectral Skull) — plus unlimited custom characters.
- **Customizable Built-in UI & Fonts**: Switch live between 3 embedded UI font families (*Sans*, *Mono*, *Serif*), *Normal* / *Large* text sizes, *Compact* / *Normal* / *Large* control & bar sizing, 6 UI accent colors, and *High Contrast Borders* right inside *Settings*.
- **Living Ambient Particles Around Companions**: Full-screen backdrop-harmonized ambient particles (`Auto`, `Fireflies`, `Stardust` with shooting stars, `Matrix` ASCII streams, `Embers`, `Petals`, `Off`) that drift in your mouse direction with adjustable density & speed, beat-reactive glow, and soft face attenuation so the whole desktop comes alive.
- **Instant Auto-Sync (Zero Dropouts)**: Every click, palette change, standing animation, or stage drag hot-reloads the running desktop wallpaper silently in-place without turning it off or flashing.
- **Character-Aware Animations**: `Behavior → Animations`, quick triggers, and the live stage dock automatically show only the animations, auras, and triggers supported by the currently selected companion.
- **Smart Passive Music Detection (Privacy-First)**: Reads ONLY passive speaker playback loopback audio (zero window-title spying, zero browser-tab scanning, zero microphone access) with a built-in 2-second acoustic classifier that distinguishes real music from silence, hardware DC hum, Windows notifications, and Discord/YouTube voice chat—locking smoothly onto real beats and BPM without ever randomly self-vibing.
- **Independent Character & Backdrop Colors**: Selecting a color in **Gallery** applies strictly to the character (never tinting ambient scenes or particles), while selecting a **Backdrop Tint** or scene in **Backdrop** applies strictly to the background (never tinting the character).
- **3-Mode Character Forge + Pro Paint Studio**: Sculpt custom Creatures, Mecha & Cosmic characters with a crisp full-resolution **Live ASCII** stage, convert **any photo** into an animated ASCII companion with 3D mouse parallax & FX, or sketch from scratch / paint over any of the 45 built-in companions in the **Pro Paint Studio** (8 drawing tools, smooth strokes, opacity & hardness, Alpha Lock, 4-Way symmetry, 4× zoom/pan, pixel grid, 24-step Undo/Redo, and HSV + 5-step Auto Shade Ramp).
- **Native Performance**: Renders 1080p in ~5–10 ms/frame (~12 MB RAM) and automatically pauses at **0% CPU** whenever fullscreen games or videos are running.
- **Built-in Updater**: Checks GitHub Releases in-app and updates itself in one click with release notes.

---

## 45 Built-in Companions (3 Collections)

<div align="center">
  <img src="assets/preview-collections.png" alt="GlimDesk 45 Built-in Companions — 15 Creatures, 15 Mecha, 15 Cosmic" width="90%" />
  <br />
  <sub><b>Rows 1–3:</b> Creatures (15) &nbsp;·&nbsp; <b>Rows 4–6:</b> Mecha (15) &nbsp;·&nbsp; <b>Rows 7–9:</b> Cosmic (15) — every character adapts to all 11 color palettes and custom RGB themes.</sub>
</div>

---

## Features

| Section | What You Can Do |
| --- | --- |
| **Gallery** | Pure visual ASCII gallery organized into **Creatures (15)**, **Mecha (15)**, **Cosmic (15)**, and **Custom** sections with clear section header bars, character-only palette swatches, and one-click **+ New** / **Edit Selected** into Character Forge. |
| **Behavior — Music** | Privacy-first passive audio loopback (WASAPI on Windows with automatic device hot-switching; PulseAudio/PipeWire on Linux — zero window spying or mic access), smart acoustic music detector that ignores silence, hum, notifications & voice chat, live 24-bar spectrum, 5 dance styles (*Headbob*, *Sway & Groove*, *Hyper Rave*, *Chill Lo-Fi*, *Soundwave Aura*), beat rim glow, and sparkle bursts. |
| **Behavior — Animations** | Character-aware animation controls showing only the standing animations, habits, auras, and instant triggers supported by the active companion (e.g., *Happy Purr* / *Cozy Sleep* / *Wink* on Felines, *Standby* / *Happy ^ ^* on Screen-Bots, single-optic filtering on Cyclops/Seraph/Eyeless characters), plus 5 personalities and periodic auto-animations. |
| **Character Forge** | Full-resolution **Live ASCII** stage with large accessible controls: **Build** mode (15 Creature/Mecha/Cosmic presets, 12 head silhouettes, 12 headgear styles, 10 accessories, 8 markings, 8 expressions, 3 color rails), **From Image** (*Auto Cutout*, *Ink Sketch*, *Luma Pop*, *Soft Frame* + *3D Mouse Parallax*, *Energy Scan Wave*, *Orbiting Sparks*), and **Pro Paint Studio** (*Brush*, *Eraser*, *Fill*, *Picker*, *Line*, *Oval*, *Box*, *Shade* Lighten/Darken/Soften, *Alpha Lock*, *Off/H/V/4-Way* symmetry, 4× zoom & pan, pixel grid, 24-step `Ctrl+Z/Y` Undo/Redo, *Color Studio* with 5-step Auto Shade Ramp, *Auto Outline*, and 1-click loading of any built-in companion to paint over). |
| **Backdrop** | 6 built-in ambient scenes (*Pure Solid*, *Spotlight*, *Aurora*, *Synth Grid*, *Starfield*, *Warm Ember*) + 8 backdrop-only **Backdrop Tints**, **Living Ambient Particles** (*Auto*, *Fireflies*, *Stardust*, *Matrix*, *Embers*, *Petals*, *Off* + density & speed sliders), or any custom wallpaper image with *Fill / Fit / Center* framing, 2-pass *Bokeh Blur*, *Darken*, *Overlay / Hologram* blending, and optional companion palette matching. |
| **1:1 Stage & Controls** | Exact desktop-aspect stage showing real screen bounds; press **`M`** or click **Move & Size** to drag, corner-resize, or scroll-zoom your companion directly on screen. |
| **Settings** | Clean application-wide preferences: Built-in UI Font (*Sans* / *Mono* / *Serif*), Text Size (*Normal* / *Large*), Control & Bar Scale, 6 UI Accents, High Contrast Borders, Wallpaper daemon status, Start on Login, Fullscreen Auto-Pause, FPS cap, in-app Update checker, and Config folder quick-open. |

---

## Showcase

<table>
  <tr>
    <td width="50%">
      <img src="assets/preview-cosmic.png" alt="Gallery — Cosmic Collection" width="100%" /><br />
      <sub><b>Gallery · Cosmic</b> — 15 Celestial, Elemental &amp; Supernatural companions</sub>
    </td>
    <td width="50%">
      <img src="assets/preview-forge.png" alt="Character Forge — Pro Artist Paint Studio" width="100%" /><br />
      <sub><b>Character Forge · Pro Paint Studio</b> — 8 drawing tools, Alpha Lock, 4-Way symmetry, Shade Ramp &amp; live ASCII preview</sub>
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
| **Windows 10 / 11 (x64)** | [`GlimDesk.exe`](https://github.com/Tuxler2/GlimDesk/releases/latest/download/GlimDesk.exe) | Double-click `GlimDesk.exe` — Studio opens and syncs live to your desktop |
| **Linux (x86_64)** | [`GlimDesk-x86_64.AppImage`](https://github.com/Tuxler2/GlimDesk/releases/latest/download/GlimDesk-x86_64.AppImage) | `chmod +x GlimDesk-x86_64.AppImage && ./GlimDesk-x86_64.AppImage` |

> **Tip:** Enable **Start on Login** inside *Settings* to launch the wallpaper automatically at startup.
> Windows 11 24H2 & 25H2 are natively supported via Direct3D 11 + DirectComposition behind `SHELLDLL_DefView` so desktop icons stay visible and clickable.

### Quick Install Scripts

- **Windows (PowerShell)**: Installs standalone `GlimDesk.exe` to `%LOCALAPPDATA%\GlimDesk`, creates Start Menu / Desktop shortcuts, and registers optional autostart:
  ```powershell
  powershell -ExecutionPolicy Bypass -File scripts/install-windows.ps1
  ```
- **Linux**: Builds from source, installs to `~/.local/bin/glimdesk`, and adds an application launcher entry:
  ```bash
  bash scripts/install-linux.sh
  ```

---

## Usage & Shortcuts

### CLI Commands

```text
GlimDesk                      Launch GlimDesk Studio (default)
GlimDesk --wallpaper          Run the live desktop wallpaper engine directly
GlimDesk --stop               Stop the running wallpaper daemon
GlimDesk --status             Print JSON status (running, PID, platform, version)
GlimDesk --benchmark          Run a headless 1080p render speed benchmark
GlimDesk --dump-frame out.ppm Render a single frame to PPM for inspection
GlimDesk --config <path>      Run wallpaper engine with a custom config file
```

### Studio Shortcuts

| Input | Action |
| --- | --- |
| `1` – `4` | Switch tabs (*Gallery*, *Behavior*, *Backdrop*, *Settings*) |
| `M` | Toggle interactive **Move & Size** mode on the 1:1 preview stage |
| `Mouse Wheel` | Zoom character (in Move & Size mode), source image (in Image Forge), or canvas (`1×–4×` in Paint Studio) |
| `Esc` | Close Character Forge, File Picker, or exit Move & Size mode |
| `Drag & Drop` *(Windows)* | Drop any PNG/JPG/BMP onto the window to import as Backdrop or Image Forge source |

### Pro Paint Studio Shortcuts *(Character Forge → Paint)*

| Input | Action |
| --- | --- |
| `B` / `E` / `G` / `I` | Select **Brush**, **Eraser**, **Flood Fill**, or **Eyedropper Picker** |
| `L` / `O` / `R` / `S` | Select **Line**, **Oval**, **Box**, or **Shade** (*Lighten / Darken / Soften*) |
| `Right-Click` | Instant Eyedropper color pick anytime without changing tools |
| `Ctrl+Z` / `Ctrl+Y` | 24-step **Undo** / **Redo** (`Ctrl+Shift+Z` also redoes) |
| `[` / `]` | Decrease / increase brush size |
| `X` | Swap Primary & Secondary (*Rim / Outline*) colors |
| `M` | Cycle mirror symmetry (`Off` → `H` → `V` → `4-Way`) |
| `Shift` *(while dragging)* | Constrain **Line** to 45° steps, **Oval** to circle, or **Box** to square |
| `Middle-Drag` / `0` | Pan zoomed canvas / reset zoom to `100%` |

---

## Building from Source

GlimDesk requires **zero external runtime libraries** beyond standard OS desktop APIs (X11 + MIT-SHM on Linux; Win32 + Direct3D 11 + DirectComposition + WASAPI on Windows).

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

### 2. Clone, Compile & Run (Linux)

```bash
git clone https://github.com/Tuxler2/GlimDesk.git
cd GlimDesk

make                # Build native Linux binary (native/glimdesk-engine)
make run            # Launch GlimDesk Studio
make benchmark      # Run 1080p native render benchmark
make asan           # Build with AddressSanitizer + UBSan for development
make install        # Install native binary to ~/.local/bin/glimdesk + desktop launcher
```

### 3. Build for Windows (Native or Cross-Compile)

With [`zig`](https://ziglang.org/) (`0.13+`) installed on Linux, macOS, or Windows, compile `dist/GlimDesk.exe` or build all release artifacts in one command:

```bash
git clone https://github.com/Tuxler2/GlimDesk.git
cd GlimDesk

make windows        # Compile standalone dist/GlimDesk.exe via zig cc
make releases       # Regenerate assets + build Linux binary, dist/GlimDesk.exe & dist/GlimDesk-x86_64.AppImage
```

On Windows with **MSYS2 (MinGW-w64)** instead of Zig:
```bash
windres native/glimdesk_win.rc -O coff -o glimdesk_win.res
gcc -O3 -ffast-math -Wall -Wextra -std=c11 -mwindows native/glimdesk_engine.c glimdesk_win.res -o GlimDesk.exe \
  -ld3d11 -ldxgi -lwinhttp -lole32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -lm
```

---

## Repository Structure

```text
GlimDesk/
├── Makefile                    # Standard build targets (all, assets, run, benchmark, asan, windows, releases)
├── .gitattributes              # Marks generated/vendored headers for accurate GitHub language stats
├── config.default.json         # Canonical default configuration schema
├── native/
│   ├── glimdesk_engine.c       # Core C11 SDF/ASCII renderer, X11 & Win11 D3D11/DComp wallpaper engine, CLI
│   ├── glimdesk_collections.h  # Procedural ASCII renderers for Creatures (10), Mecha (15) & Cosmic (15)
│   ├── glimdesk_studio.h       # Native Studio window (Win32 DIB + X11 double-buffered MIT-SHM), tabs & stage
│   ├── glimdesk_ui.h           # Zero-dependency immediate-mode 2D UI toolkit (AA rounded cards, sliders, fonts)
│   ├── glimdesk_forge.h        # 3-mode Character Forge (Live ASCII Build, Living Image Creator, Pro Paint Studio)
│   ├── glimdesk_filepicker.h   # Native in-app image browser with thumbnails (Linux) & Win32 file dialog bridge
│   ├── glimdesk_platform.h     # Config/character I/O, per-PID daemon signaling, autostart, GitHub self-updater
│   ├── glimdesk_audio.h        # WASAPI & PulseAudio/PipeWire 3-band audio DSP, BPM tracker & Now Playing
│   ├── glimdesk_assets.h       # Generated ASCII glyph & palette tables
│   ├── glimdesk_font.h         # Generated anti-aliased UI bitmap font tables
│   ├── glimdesk_embedded.h     # Generated embedded default config & window icon byte arrays
│   ├── glimdesk_win.rc         # Windows executable icon & version metadata resource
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

GlimDesk is designed to be readable, hackable, and easy to fork:

- Read **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** to understand the rendering loop, Win11 DirectComposition wallpaper hook, and audio DSP.
- Read **[docs/FORMATS.md](docs/FORMATS.md)** to build external `.vgch` character generators, theme tools, or `VEBG` backdrop converters.
- Check **[CONTRIBUTING.md](CONTRIBUTING.md)** for build checks, AddressSanitizer workflow, and PR guidelines.

---

## License

GlimDesk is free software licensed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.
You are free to use, study, modify, fork, and redistribute it under the terms of the GPLv3.
