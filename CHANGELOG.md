# Changelog

All notable changes to GazeDesk are documented in this file.
Versions follow [Semantic Versioning](https://semver.org/) (pre-1.0 while features evolve rapidly).

## [0.5.0] - 2026-12-27

### Added
- **100% Pure Native C11 Studio Rewrite**: Completely replaced the embedded HTTP server, HTML/CSS/JS frontend, and browser launcher with a zero-dependency native C11 desktop UI (`gazedesk_studio.h`, `gazedesk_ui.h`, `gazedesk_forge.h`, `gazedesk_filepicker.h`) running smoothly on both Windows (Win32 DIB + dark titlebar + drag-and-drop + `GetOpenFileNameW`) and Linux (double-buffered X11 `MIT-SHM` + `_NET_WM_ICON` + native thumbnail file browser).
- **Streamlined 4-Tab Workspace (`Gallery` · `Behavior` · `Backdrop` · `Settings`)**:
  - **Gallery**: Pure visual ASCII art cards (no breed name clutter), `All` / `Soft` / `Sharp` / `Custom` filters, compact palette rail, and crisp **+ New** / **Edit Selected** controls.
  - **Behavior (`Music` | `Animations`)**: Dedicated **Music** section (live 28-bar 3-band equalizer, Now Playing readout, BPM lock, 5 dance styles, beat rim glow & sparkles) paired with an **Animations** section featuring **6 Default Standing Animations** (*Breathing*, *Floating*, *Vibe Bounce*, *Cozy Sleep*, *Alert Scan*, *Happy Purr*), 5 personalities, living habits/auras, gaze speed, and periodic auto-animations.
  - **Backdrop**: 6 ambient scenes + custom photo import with *Fill / Fit / Center* framing, 2-pass *Bokeh Blur*, *Darken*, *Overlay / Hologram* blending, and automatic palette matching.
  - **Settings**: Clean app-wide settings only (Wallpaper toggle & status, Start on Login, Fullscreen Auto-Pause, FPS cap, in-app GitHub Releases updater, config directory, reset defaults).
- **Redesigned 3-Mode Character Forge**:
  - **Build**: Organized into 4 clean sub-tabs (*Shape*, *Head*, *Face*, *Colors*) with larger 2-column selection cards, sliders, starter templates, and crisp procedural SDF editing for both built-in styles and existing `.vgch` characters.
  - **From Image (Living Image Creator)**: No longer assumes a cat face — turns any photo into an animated ASCII companion with 4 extraction pipelines (*Auto Cutout*, *Ink Sketch*, *Luma Pop*, *Soft Frame*), 4 living styles (*Full Color*, *Theme Tint*, *Neon Edges*, *Duotone*), and **Living Motion FX** (*3D Mouse Parallax*, *Beat Neon Rim Glow*, *Energy Scan Wave*, *Orbiting Aura Sparks*, plus optional 0/1/2 living eyes).
  - **Paint**: Direct canvas painting with mirror symmetry, brush size, color swatches, undo, and draggable living eyes.
- **1:1 Live Desktop Stage**: Preview matches exact screen aspect ratio (`1920 × 1080`, etc.) with interactive **Move & Size (`M`)** dragging, corner resize handles, scroll-to-zoom, and magnetic center snap.
- **Clean Pure-C Repository Layout**: Added root `Makefile` (`all`, `assets`, `run`, `benchmark`, `asan`, `windows`, `releases`, `install`, `clean`), dedicated [docs/FORMATS.md](docs/FORMATS.md), standalone `tools/win_diag.c`, and pure-C11 GitHub Actions CI.

### Fixed
- **Instant Live Auto-Sync**: Changes sync automatically to the desktop wallpaper without needing to re-enable it; replaced global Windows stop event with race-free per-PID named events (`Local\GazeDeskStop_<pid>`, `Local\GazeDeskReload_<pid>`) and `SIGUSR1` on Linux.
- **Zero-Flash Linux Rendering**: Eliminated X11 black flashing and blank modal frames via private heap double-buffering (`back_fb`), `XSync` synchronization before SHM copy, `background_pixmap = None`, and skipping background stage rendering while modals are open.
- **Crisp Editing of Built-in Characters**: Fixed blurry/glitchy customization of default cats by generating clean procedural SDF templates in `forge_open_builtin_style()` instead of sampling rasterized ASCII cells.

### Removed
- Removed all obsolete Python package code (`gazedesk/`), HTML/JS web assets (`studio.html`, `eye.html`), `pyproject.toml`, and `docs/API.md` now that GazeDesk is 100% native C11.

## [0.4.0]
- Initial 3-Mode Character Forge, 3-Band Music Intelligence Engine (WASAPI & PulseAudio/PipeWire), 5 Dance Styles, 5 Personalities, 6 Ambient Backdrop scenes, direct visual positioning, and GPLv3 licensing.

## [0.3.2]
- UI polish: sticky section headers, staggered entrance animations, rail tooltips, pulsing live indicator, and refined hover states.

## [0.3.1]
- Consistent pre-1.0 version reporting across binaries, Windows file properties, and docs.

## [0.3.0]
- Studio redesign with live stage, keyboard shortcuts, and real-time audio spectrum telemetry.

## Earlier
- Music-reactive animation via system audio loopback (WASAPI / PulseAudio).
- 12 cat styles, photo backdrop with palette adaptation, and one-click self-updater.
- Fixed desktop icons disappearing on Windows 11 24H2/25H2 using Direct3D 11 + DirectComposition.
