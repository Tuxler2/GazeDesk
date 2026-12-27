# Changelog

All notable changes to GazeDesk are documented in this file.
Versions follow [Semantic Versioning](https://semver.org/) (pre-1.0 while features evolve rapidly).

## [Unreleased / 0.4.0]
### Added
- **Character Forge (3-Mode Character Creator)**:
  - **Build mode**: Modular procedural SDF character builder with 9 head shapes, 9 ear/headgear styles, 9 face patterns, 6 nose/mouth styles, proportion sliders, custom colors, 8 curated presets, and a 1-click Randomizer.
  - **From Image mode**: 4 intelligent conversion pipelines (*Smart Cutout* 4-border BFS flood-fill, *ASCII Line Art* Sobel edge extractor, *Portrait Halo*, and *Dark / Light Key*) with contrast, cutout threshold, zoom, Y-shift, and invert controls.
  - **Paint mode**: Zero-lag dirty-rect sculpted brush, hard pen, eraser, mirror symmetry, undo (`Ctrl+Z`), and draggable living eyes.
  - **Live Animated ASCII Preview** inside the Forge modal that blinks and tracks your cursor while you design.
- **Visual Character Gallery**: Replaced text-only breed buttons with rendered portrait thumbnail cards and live search/filtering.
- **3-Band Music Intelligence Engine**: Upgraded `gazedesk_audio.h` with 2-pole Bass/Mid/Treble crossover, spectral-flux beat onset detection, 8-beat median **BPM tempo locking**, musical mood classification (`Quiet`, `Chill`, `Groove`, `Hype`, `Bass Drop`), best-effort Now Playing track display, automatic Windows default-device hot-switching, and reliable Linux PulseAudio/PipeWire monitor resolution (`pactl` + `parec` / `pw-record`).
- **Expanded Behavior Catalog**: Added 5 Music Dance Styles (*Headbob*, *Sway & Groove*, *Hyper Rave*, *Chill Lo-Fi*, *Soundwave Aura*), 5 Companion Personalities (*Cozy*, *Playful*, *Sleepy*, *Hunter*, *Zen*), new interactive triggers (*Wink*, *Bounce*, *Alert*, *Nap*), and treble-reactive *Sparkles* effect.
- **Upgraded Backdrop Studio**: Added 6 built-in ambient studio scenes (*Pure Solid*, *Spotlight*, *Aurora*, *Synth Grid*, *Starfield*, *Ember*), photo *Fill / Fit / Center* modes, and native 2-pass *Bokeh Blur*.
- **Direct Visual Positioning**: Interactive stage Move & Resize overlay (drag anywhere, corner handles, scroll-to-zoom, magnetic center crosshairs) + 9-point mini-desktop placement pad.
- **GPLv3 License & Developer Documentation**: Switched license to GNU GPL-3.0 and added [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/API.md](docs/API.md), and [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).

### Fixed
- **Studio Lag Eliminated**: Switched Linux Studio GUI launcher to prefer GPU-accelerated Chromium/Chrome/Edge (`--enable-gpu-rasterization`) over software WebKitGTK, added adaptive idle-yielding Worker scheduling, paused background preview while Character Forge is open, and replaced full-canvas paint allocations with dirty-rect partial updates.
- **Image Import Square Bug**: Fixed letterbox alpha detection so opaque JPEGs/PNGs properly run border-seeded background removal instead of rendering as a solid rectangle.

## [0.3.2]
- UI polish: sticky section headers, staggered entrance animations, rail tooltips, pulsing live indicator, "Applied" confirmation, photo import hints, and refined hover states.

## [0.3.1]
- Consistent pre-1.0 version reporting across binaries, Windows file properties, and docs.

## [0.3.0]
- Complete Studio redesign with a new design system, live stage, and keyboard shortcuts.
- Real-time audio spectrum with energy, bass, and beat telemetry.
- Cat roster split into *Cozy & Alive* and *Classic / Fierce* with compact color rail.
- Fixed photo-backdrop transparency in Studio preview.

## Earlier
- Music-reactive animation via system audio loopback (WASAPI / PulseAudio).
- 12 cat breeds, photo backdrop with palette adaptation, one-click self-updater with changelog dialog.
- Fixed desktop icons disappearing on Windows 11 24H2/25H2 using Direct3D 11 + DirectComposition.
