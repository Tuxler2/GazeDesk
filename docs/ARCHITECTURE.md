# GazeDesk Architecture & Technical Reference

This document is written for developers, contributors, forkers, and reverse-engineers who want to understand, modify, or build on top of GazeDesk.

---

## 1. High-Level Architecture

GazeDesk compiles into a **single standalone C11 binary** (`GazeDesk.exe` on Windows, `GazeDesk-x86_64.AppImage` / `gazedesk-engine` on Linux) containing three tightly integrated subsystems:

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                       Single Native C11 Binary                          │
│                                                                         │
│  ┌─────────────────────────┐    ┌────────────────────────────────────┐  │
│  │  Wallpaper Daemon       │    │  Studio GUI Launcher               │  │
│  │  (--wallpaper)          │    │  (default / --studio)              │  │
│  │                         │    │                                    │  │
│  │ • Procedural SDF Engine │    │ • Loopback HTTP/SSE Server         │  │
│  │ • Tile-Blit ASCII Atlas │◄──►│   (127.0.0.1:<ephemeral>)          │  │
│  │ • Win11 D3D11 + DComp   │    │ • Embedded studio.html / eye.html  │  │
│  │ • Linux X11 MIT-SHM     │    │ • GPU Chromium/Edge --app window   │  │
│  │ • Fullscreen Auto-Pause │    │ • GitHub Releases Self-Updater     │  │
│  └───────────▲─────────────┘    └────────────────▲───────────────────┘  │
│              │                                   │                      │
│              └─────────────┬─────────────────────┘                      │
│                            │                                            │
│               ┌────────────▼─────────────┐                              │
│               │  System Audio Analyzer   │                              │
│               │  (native/gazedesk_audio.h)                              │
│               │ • Win: WASAPI Loopback   │                              │
│               │ • Linux: pactl + parec   │                              │
│               │ • 3-Band Crossover + BPM │                              │
│               └──────────────────────────┘                              │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Rendering Pipeline (`native/gazedesk_engine.c` & `gazedesk/web/eye.html`)

Both the native C11 desktop engine and the browser Studio preview (`eye.html`, running inside an `OffscreenCanvas` Web Worker) share the **same mathematical rendering model**:

1. **Glyph Tile Atlas (`rebuild_tiles`)**:
   - Precomputes a lookup table indexed by `(region, glyph_idx, hue_idx, lum_idx)`.
   - Native resolution: `192 × 100` character grid × `6 × 7` px glyph tiles = `1152 × 700` internal framebuffer (`eye_buf`).
   - Studio preview resolution: `128 × 68` grid × `5 × 6` px tiles inside a dedicated Web Worker with adaptive idle scheduling so the UI thread never blocks.
2. **Signed Distance Field (SDF) Companion Geometry**:
   - Built-in cats (6 *Cozy & Alive* + 6 *Classic / Fierce*) are evaluated analytically per cell using smooth-minimum (`smin`) SDF primitives for ears, cheeks, whiskers, smiling eyelids, iris caustics, and beat-reactive rim aura.
   - Custom characters evaluate bilinearly sampled `.vgch` cells overlaid with the same live tracking/blinking eye shader, optional animated whiskers, and neon beat rim glow.
3. **Backdrop Compositing (`blit_to_screen`)**:
   - Pre-renders either a custom wallpaper photo (`bg_image.raw`, with `cover`/`contain`/`center` fit, optional 2-pass separable box blur `0..12 px`, and dim factor) OR one of 6 built-in ambient scenes (`solid`, `vignette`, `aurora`, `grid`, `stars`, `ember`) into a cached screen-resolution `bg_scaled` buffer.
   - Composites the ASCII companion over `bg_scaled` using per-cell alpha (`cell_alpha`) in either `overlay` (opaque cutout) or `screen` (additive hologram glow) mode.
   - Typical native frame time on a 2018 laptop i5-8350U at 1080p: **~5.2 ms/frame (~190 FPS capability)**.

---

## 3. Desktop Wallpaper Attachment Internals

### Windows 10 / Windows 11 (including 24H2 & 25H2)

Windows 11 24H2/25H2 changed the desktop hierarchy so `SHELLDLL_DefView` and `WorkerW` are both direct children of `Progman` (which has `WS_EX_NOREDIRECTIONBITMAP`). Legacy GDI/BitBlt or `DXGI_SWAP_EFFECT_DISCARD` child windows fail to display behind desktop icons on 24H2+.

GazeDesk solves this cleanly with **Direct3D 11 + DirectComposition (`IDCompositionDevice`)**:
1. Sends `0x052C` (`wParam=0xD, lParam=0x1`) to `Progman` via `SendMessageTimeoutW`.
2. Creates a borderless child window with `WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE`.
3. Parents the window to `Progman` and positions it strictly behind `SHELLDLL_DefView` (`SetWindowPos(hwnd, defview, ...)`) while keeping `WorkerW` at the bottom — so desktop icons remain visible, clickable, and never disappear on focus changes.
4. Creates a `DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL` composition swap chain (`CreateSwapChainForComposition`) bound to an `IDCompositionVisual` on the window's `IDCompositionTarget`.
5. Uploads each rendered frame to a dynamic D3D11 staging texture and presents with `Present(1, 0)`.

### Linux (X11)

1. Opens an override-redirect / desktop-typed window (`_NET_WM_WINDOW_TYPE_DESKTOP` + `_NET_WM_STATE_BELOW` + `_NET_WM_STATE_STICKY`) sized to the target display.
2. Uses **MIT-SHM** (`XShmCreateImage` / `XShmPutImage`) for zero-copy shared-memory blitting when available, with standard `XPutImage` fallback.
3. Polls cursor coordinates via `XQueryPointer` and checks active fullscreen windows via `_NET_WM_STATE_FULLSCREEN` to auto-pause at 0% CPU during games or fullscreen video.

---

## 4. System Audio Intelligence Engine (`native/gazedesk_audio.h`)

- **Windows**: Runs a dedicated thread using `IMMDeviceEnumerator` + `IAudioClient` (`AUDCLNT_STREAMFLAGS_LOOPBACK`) supporting IEEE float, 16-bit PCM, and 32-bit PCM. Periodically checks `IMMDevice_GetId` during silence so plugging in headphones or switching outputs hot-switches seamlessly. Best-effort track detection scans media player window titles (Spotify, YouTube, VLC, Apple Music, SoundCloud, MusicBee, foobar2000).
- **Linux**: Resolves the active default sink monitor via `pactl get-default-sink` (`<sink>.monitor`) with fallback to scanning `RUNNING` monitor sources and `pw-record` for pure PipeWire installs. Hot-reconnects if the default sink changes. Detects playing media via `playerctl` or `pactl list sink-inputs`.
- **DSP Pipeline**:
  - 2-pole crossover splits mono audio into **Bass** (`<185 Hz`), **Mid** (`185–2200 Hz`), and **Treble** (`>2200 Hz`).
  - Smooth Automatic Gain Control (AGC) normalizes quiet lo-fi and loud EDM into `0.0..1.0`.
  - Positive spectral-flux onset detector triggers punchy `beat` impulses and records inter-beat intervals (IBI) across an 8-beat median buffer to lock **BPM** (`65–185 BPM`) and advance `phase` in time with the song.
  - Classifies live musical **Mood**: `quiet`, `chill`, `groove`, `hype`, or `drop`.

---

## 5. Binary File Formats (For Tooling, Importers & Modders)

### `.vgch` — GazeDesk Custom Character Format

Stored at `<config_dir>/characters/<id>.vgch` alongside `<config_dir>/characters.json`.

**Header (64 bytes, little-endian):**

| Offset | Size | Type | Field | Description |
| --- | --- | --- | --- | --- |
| `0x00` | 4 | `char[4]` | `magic` | ASCII `"VGCH"` (`0x56 0x47 0x43 0x48`) |
| `0x04` | 2 | `uint16` | `width` | Grid width (default `192`, valid `32..256`) |
| `0x06` | 2 | `uint16` | `height` | Grid height (default `100`, valid `32..256`) |
| `0x08` | 1 | `uint8` | `color_mode` | `0` = follow active theme palette, `1` = preserve original RGB |
| `0x09` | 1 | `uint8` | `eye_count` | Number of living eyes (`0`, `1`, or `2`) |
| `0x0A` | 1 | `uint8` | `eye_shape` | `0`=Round, `1`=Cat Slit, `2`=Fierce, `3`=Cyber Visor, `4`=Starry |
| `0x0B` | 1 | `uint8` | `flags` | Bit `0` (`0x01`) = animated whiskers, Bit `1` (`0x02`) = beat rim glow |
| `0x0C` | 4 | `float32` | `eye0_x` | Eye 0 X coordinate in normalized stage space (`-0.823..+0.823`) |
| `0x10` | 4 | `float32` | `eye0_y` | Eye 0 Y coordinate (`-0.50..+0.50`) |
| `0x14` | 4 | `float32` | `eye1_x` | Eye 1 X coordinate |
| `0x18` | 4 | `float32` | `eye1_y` | Eye 1 Y coordinate |
| `0x1C` | 4 | `float32` | `eye_w` | Eye half-width (default `0.112`) |
| `0x20` | 4 | `float32` | `eye_h` | Eye half-height (default `0.082`) |
| `0x24` | 4 | `float32` | `eye_tilt` | Eye slant in radians (`-0.30..+0.30`) |
| `0x28` | 24 | `uint8[24]` | `reserved` | Zero-filled for future expansion |

**Cell Payload (`width × height × 6` bytes, row-major starting at `0x40`):**

Each cell is 6 bytes: `[r, g, b, alpha, region, luminance]` (`0..255` each):
- `r, g, b`: Original RGB color (used when `color_mode == 1`).
- `alpha`: Opacity / silhouette coverage (`0` = transparent).
- `region`: Theme tint channel when `color_mode == 0` (`0`=Body/Fur, `1`=Accent/Glow, `2`=Detail/Whiskers).
- `luminance`: Shading intensity (`0..255`) driving ASCII glyph density.

---

### `VEBG` — Raw Wallpaper Backdrop Format

Stored at `<config_dir>/bg_image.raw`:
- Bytes `0..3`: ASCII `"VEBG"`
- Bytes `4..7`: `uint32` width (`16..4096`, little-endian)
- Bytes `8..11`: `uint32` height (`16..4096`, little-endian)
- Bytes `12..end`: Tightly packed `width × height × 3` RGB24 pixels.

---

## 6. Configuration & Data Paths

| OS | Config Directory | Runtime Directory |
| --- | --- | --- |
| **Linux** | `$XDG_CONFIG_HOME/gazedesk` (fallback `~/.config/gazedesk`) | `$XDG_CACHE_HOME/gazedesk` (fallback `~/.cache/gazedesk`) |
| **Windows** | `%APPDATA%\GazeDesk` | `%LOCALAPPDATA%\GazeDesk` |

Files inside `<config_dir>`:
- `config.json` — live user configuration (auto-reloaded by daemon on mtime change)
- `characters.json` + `characters/<id>.vgch` — custom character index and binary data
- `bg_image.raw` + `bg_image.jpg` — native wallpaper backdrop + Studio thumbnail

---

## 7. How to Add a New Feature When Forking

1. **Adding a new configuration option**:
   - Add default value to `config.default.json` and `set_default_config()` / `load_config_file()` in `native/gazedesk_engine.c`.
   - Mirror the behavior in `gazedesk/web/eye.html` so Studio preview matches desktop 1:1.
   - Add controls in `gazedesk/web/studio.html`.
   - Run `python3 native/generate_assets.py` to regenerate embedded headers, then recompile.
2. **Adding a new trigger action**:
   - Handle it in `trigger_action()` in `native/gazedesk_engine.c` and the `m.type === 'trigger'` switch in `gazedesk/web/eye.html`.
   - Expose it in `studio.html`'s action dock or click dropdowns.
3. **Adding a new Character Forge part**:
   - Add an SDF case in `crBuildFromParts()` inside `gazedesk/web/studio.html` and a matching chip button — no C changes required since it saves to standard `.vgch`!
