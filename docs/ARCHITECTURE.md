# GlimDesk Architecture & Technical Reference

This document explains GlimDesk's internals for contributors, forkers, and developers extending the native C11 engine.
For binary and JSON file schemas (`config.json`, `.vgch`, `VEBG`), see [docs/FORMATS.md](FORMATS.md).

---

## 1. High-Level Architecture

GlimDesk compiles into a **single standalone C11 binary** (`GlimDesk.exe` on Windows, `GlimDesk-x86_64.AppImage` / `glimdesk-engine` on Linux) containing both the live desktop wallpaper daemon and the native Studio UI — with zero browser engine, zero HTML, and zero external runtime libraries.

```text
┌────────────────────────────────────────────────────────────────────────────┐
│                        Single Native C11 Binary                            │
│                                                                            │
│  ┌────────────────────────────────┐   ┌─────────────────────────────────┐  │
│  │  Wallpaper Daemon (--wallpaper)│   │  Native Studio GUI (default)    │  │
│  │                                │   │                                 │  │
│  │ • Procedural SDF/ASCII Engine  │   │ • Immediate-Mode 2D UI Toolkit  │  │
│  │ • Precomputed Glyph Tile Atlas │◄──┤   (glimdesk_ui.h)               │  │
│  │ • Win11 D3D11 + DirectComp     │IPC│ • 1:1 Live Stage Preview        │  │
│  │ • Linux X11 MIT-SHM Desktop    │   │ • 3-Mode Character Forge        │  │
│  │ • Fullscreen Auto-Pause        │   │ • Native File Picker + DnD      │  │
│  │                                │   │ • In-App GitHub Self-Updater    │  │
│  └───────────────▲────────────────┘   └────────────────▲────────────────┘  │
│                  │                                     │                   │
│                  └──────────────────┬──────────────────┘                   │
│                                     │                                      │
│                     ┌───────────────▼───────────────┐                      │
│                     │  System Audio DSP Thread      │                      │
│                     │  (native/glimdesk_audio.h)    │                      │
│                     │ • Win: WASAPI Loopback        │                      │
│                     │ • Linux: pactl + parec/pw-rec │                      │
│                     │ • 3-Band Crossover + BPM Lock │                      │
│                     └───────────────────────────────┘                      │
└────────────────────────────────────────────────────────────────────────────┘
```

### Module Layout (`native/`)

| File | Responsibility |
| --- | --- |
| `glimdesk_engine.c` | Core SDF & `.vgch` ASCII renderer, Felines (5), tile atlas, animation state machine (`idle_anim`, `vibe_style`, `personality`), backdrop compositor, Windows D3D11/DComp + Linux X11 wallpaper loops, CLI entry point. |
| `glimdesk_collections.h` | Dedicated procedural SDF + ASCII renderers for **Creatures** (+10 beasts), **Mecha** (15 unique robots/machines), and **Cosmic** (15 celestial/arcane entities), sharing the Engine gaze, music DSP, and palette pipeline. |
| `glimdesk_studio.h` | Native Studio application (`Gallery`, `Behavior`, `Backdrop`, `Settings`), 1:1 desktop-aspect interactive stage, Move & Size overlay, Win32 DIB / Linux X11 double-buffered window hosts, and `--qa-shots` headless verification harness. |
| `glimdesk_ui.h` | Self-contained 32-bit ARGB software rasterizer: alpha-blended rounded panels, pills, toggles, sliders, anti-aliased bitmap font rendering, clip stack, and cursor states. |
| `glimdesk_forge.h` | 3-mode Character Forge modal: procedural SDF **Build** (`Shape`/`Head`/`Face`/`Colors`), non-cat-assuming **From Image** converter with Living Motion FX, and **Pro Artist Paint Studio** (8 drawing tools, opacity/hardness, Alpha Lock, Off/H/V/4-Way symmetry, 4× zoom/pan, pixel grid, 24-step Undo/Redo, HSV + 5-step Auto Shade Ramp, built-in companion loader & live ASCII output). |
| `glimdesk_filepicker.h` | Cross-platform image picker: native `GetOpenFileNameW` on Windows; built-in native C thumbnail directory browser on Linux. |
| `glimdesk_platform.h` | Config/character directory management, atomic config writes, race-free daemon reload/stop signaling, OS autostart registration, and WinHTTP/`curl` GitHub Releases self-updater. |
| `glimdesk_audio.h` | Lock-free background audio analyzer (WASAPI loopback on Windows, PulseAudio/PipeWire monitor on Linux) outputting Bass/Mid/Treble energy, beat impulse, locked BPM, mood, and Now Playing metadata. |
| `generate_assets.py` | Build-time script generating `glimdesk_assets.h`, `glimdesk_font.h`, `glimdesk_embedded.h` (default config + window icon), and `assets/glimdesk.ico`. |

---

## 2. Rendering Pipeline (`native/glimdesk_engine.c`)

1. **Glyph Tile Atlas (`rebuild_tiles`)**:
   - Precomputes a packed RGB tile table indexed by `(region, glyph_idx, hue_idx, lum_idx)` whenever the palette or color adjustments change.
   - Internal grid: `192 × 100` cells × `6 × 7` px glyph tiles = `1152 × 700` RGBA companion framebuffer (`eye_buf`).
2. **Unified Renderer (Studio = Desktop 1:1)**:
   - Studio embeds the exact same `Engine` struct directly in memory — there is zero duplication between preview and desktop wallpaper rendering.
   - Built-in companions (**15 Creatures**, **15 Mecha**, **15 Cosmic** — 45 total) evaluate analytic smooth-minimum (`smin`) SDF primitives for silhouettes, visors, horns, feathers, gills, planetary rings, headphones, orbital rings, smiling eyelids, caustics, and beat rim glow.
   - Custom `.vgch` characters bilinearly sample the stored cell grid and layer optional live mouse-tracking eyes, animated whiskers, beat rim glow, 3D mouse parallax (`flags & 0x04`), energy scan waves (`flags & 0x08`), and orbiting aura sparks (`flags & 0x10`).
3. **Animation State Machine**:
   - Combines 6 **Default Standing Animations** (`breathing`, `floating`, `bounce`, `sleep`, `scan`, `purr`), 5 **Personalities** (`cozy`, `playful`, `sleepy`, `hunter`, `zen`), 5 **Music Dance Styles** (`headbob`, `groove`, `rave`, `lofi`, `aura`), and interactive click/periodic reactions (`purr`, `wink`, `bounce`, `alert`, `nap`, `blink`, `ripple`, `beam`).
4. **Backdrop Compositing & Color Isolation (`blit_to_screen`)**:
   - Character ASCII tiles (`rebuild_tiles`) and RGB `.vgch` cells are anchored to a fixed neutral dark base `(6, 7, 11)` so **Backdrop Tints** never bleed into the character.
   - Ambient scenes (`solid`, `vignette`, `aurora`, `grid`, `stars`, `ember`) and full-screen mouse-steered ambient particles derive their accent strictly from `bg_r/g/b` via `engine_backdrop_accent()`, so **Gallery** character color swatches never re-tint the backdrop.
   - Composites `eye_buf` over solid tints, ambient scenes, or custom `VEBG` photos (with `cover`/`contain`/`center` framing, optional 2-pass separable box blur `0..12 px`, and dim factor) via per-cell alpha in `overlay` (crisp cutout) or `screen` (additive hologram) mode.
   - Typical 1080p render time: **~5–11 ms/frame** on CPU.

---

## 3. Desktop Wallpaper Attachment & Studio Windowing

### Windows 10 / Windows 11 (including 24H2 & 25H2)

Windows 11 24H2/25H2 restructured the desktop window tree so `SHELLDLL_DefView` and `WorkerW` are both direct children of `Progman` (which carries `WS_EX_NOREDIRECTIONBITMAP`). Legacy GDI `BitBlt` or `DXGI_SWAP_EFFECT_DISCARD` child windows fail to display behind desktop icons on 24H2+.

GlimDesk uses **Direct3D 11 + DirectComposition (`IDCompositionDevice`)**:
1. Sends `0x052C` (`wParam=0xD, lParam=0x1`) to `Progman` via `SendMessageTimeoutW`.
2. Creates a click-through child window with `WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE`.
3. Parents the window to the child `WorkerW` (or behind `SHELLDLL_DefView` under `Progman`) so desktop icons remain visible, interactive, and unaffected by focus changes.
4. Creates a `DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL` swap chain via `CreateSwapChainForComposition` bound to an `IDCompositionVisual` on the window's `IDCompositionTarget`.
5. Uploads rendered frames to a dynamic D3D11 texture and presents via `Present(1, 0)`.

Studio on Windows uses a native Win32 window with dark titlebar (`DWMWA_USE_IMMERSIVE_DARK_MODE`), 32-bit top-down DIB presentation, `DragAcceptFiles` drag-and-drop, and native `GetOpenFileNameW` file picking.

### Linux (X11)

- **Wallpaper Daemon**: Creates a desktop-layer window (`_NET_WM_WINDOW_TYPE_DESKTOP`, `_NET_WM_STATE_BELOW`, `_NET_WM_STATE_STICKY`) and blits via **MIT-SHM** (`XShmPutImage`) with `XPutImage` fallback. Polls cursor via `XQueryPointer` and checks `_NET_WM_STATE_FULLSCREEN` to auto-pause at 0% CPU during fullscreen apps.
- **Native Studio Window**: Uses **true double-buffered MIT-SHM** — frames rasterize into a private heap `back_fb`, synchronize with `XSync(dpy, False)` before `memcpy` into the shared-memory image, and set `background_pixmap = None` to completely eliminate flicker or black flashes. Sets `_NET_WM_ICON` from the embedded 32×32 ARGB icon.

---

## 4. Instant Auto-Sync & Daemon IPC

Whenever a setting, character, or backdrop changes in Studio:
1. Studio atomically writes `config.json` (unique per-PID `.tmp` + `MoveFileExW` retry backoff with shared-read `_wfsopen(..., _SH_DENYNO)` on Windows; atomic `rename` on Linux).
2. Studio signals the running daemon directly — no restart required:
   - **Windows**: Per-PID named Win32 events (`Local\GlimDeskReload_<pid>` and `Local\GlimDeskStop_<pid>`) created before daemon registration eliminate race conditions where a stale global stop event could kill a freshly spawned daemon.
   - **Linux**: Persistent `sigaction(SA_RESTART)` handler receives `SIGUSR1` (using PID from `daemon.json`), triggering immediate hot-reload on the next frame without resetting the handler; `SIGTERM` stops cleanly.

---

## 5. Passive System Audio & Smart Music Classifier (`native/glimdesk_audio.h`)

GlimDesk's music engine is **100% passive and privacy-respecting**: it reads only the OS speaker playback mix, with **zero window-title scanning**, **zero browser-tab inspection**, **zero microphone access**, and **zero process snooping**.

- **Windows**: Dedicated thread using standard `IMMDeviceEnumerator` + `IAudioClient` (`AUDCLNT_STREAMFLAGS_LOOPBACK`) supporting IEEE float, 16-bit PCM, and 32-bit PCM. Automatically rebinds if the default playback device changes (e.g., plugging in headphones).
- **Linux**: Resolves the active default sink monitor via `pactl get-default-sink` (`<sink>.monitor`) with fallback to scanning `RUNNING` monitor sources and `pw-record` on pure PipeWire systems, plus optional passive MPRIS (`playerctl`) status hints for opt-in desktop media players.
- **Smart Passive Music Classifier & DSP Pipeline**:
  - **28 Hz DC-blocking high-pass filter** eliminates hardware DC offset and sub-audible hum.
  - **2-pole crossover** splits mono PCM into **Bass** (`28–185 Hz`), **Mid** (`185–2200 Hz`), and **Treble** (`>2200 Hz`).
  - **Sliding ~2.0-second Music Classifier** evaluates continuity, multi-band harmonic fullness, envelope modulation depth, rhythmic beat coherence, and speech-cadence rejection to filter out silence, static fan/hum noise, short UI notifications, and Discord/Zoom/YouTube talking.
  - **Smooth Hysteresis Lock (`music_conf` + `vibe_gate`)** prevents random self-vibing while easing naturally into real tracks (Pop, EDM, Hip-Hop, Lo-Fi, Acoustic, Rock, Jazz) and settling cleanly back to idle when paused.
  - Positive spectral-flux onset detector fires `beat` impulses and tracks an 8-beat median inter-beat interval (IBI) to lock **BPM** (`65–185 BPM`) and classify live **Mood** (`quiet`, `chill`, `groove`, `hype`, `drop`).

---

## 6. Windows Diagnostics (`tools/win_diag.c`)

If you are debugging Windows desktop hierarchy or D3D11/DirectComposition attachment on a new Windows build, compile and run `tools/win_diag.c`:

```bash
zig cc -target x86_64-windows-gnu -O2 tools/win_diag.c -o dist/GlimDeskDiag.exe \
  -ld3d11 -ldxgi -luser32 -lgdi32 -ldwmapi
```

It dumps the full `Progman` / `SHELLDLL_DefView` / `WorkerW` hierarchy and tests multiple D3D11/DirectComposition attachment permutations automatically.
