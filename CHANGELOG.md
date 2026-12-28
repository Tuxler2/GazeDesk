# Changelog

All notable changes to GlimDesk are documented in this file.
Versions follow [Semantic Versioning](https://semver.org/) (pre-1.0 while features evolve rapidly).

## [0.5.0] - 2026-12-27

### Added
- **100% Pure Native C11 Studio Rewrite**: Completely replaced the embedded HTTP server, HTML/CSS/JS frontend, and browser launcher with a zero-dependency native C11 desktop UI (`glimdesk_studio.h`, `glimdesk_ui.h`, `glimdesk_forge.h`, `glimdesk_filepicker.h`) running smoothly on both Windows (Win32 DIB + dark titlebar + drag-and-drop + `GetOpenFileNameW`) and Linux (double-buffered X11 `MIT-SHM` + `_NET_WM_ICON` + native thumbnail file browser).
- **45 Built-in Companions Across 3 Collections (`Creatures`, `Mecha`, `Cosmic`) + Custom**:
  - **Creatures (15)**: Merged the 5 best Cats with 10 distinct wild & mythic beasts (*Spirit Kitsune*, *Night Owl*, *Ember Dragon*, *Frost Wolf*, *Moon Bunny*, *Shadow Bat*, *Cosmic Panda*, *Lunar Moth*, *Tree Frog*, and *Coral Axolotl*).
  - **Mecha (15)**: Every robot genuinely unique — *Retro CRT Bot*, *Pulse DJ Synth*, *Nova AI Core*, *Aegis Gundam V-Fin*, *Kitsune-X Cyber*, *Sentinel Cylon Stealth Drone*, *Pocket Byte Cube*, *Valkyrie Winged Helm*, *Daft Full-Visor Dome*, *Arcade Cabinet Bot*, *Tri-Optic Splinter Stealth*, *Boombox Stereo Head*, *Spider Turret Core*, *Brass Deep-Sea Mech*, and *Holo-Crystal Matrix*.
  - **Cosmic (15)**: Pure celestial, elemental & supernatural icons — *Astral Ghost*, *Oni Guardian Mask*, *Ringed Saturn*, *Crescent Moon*, *Solar Eclipse Crown*, *Ophanim Seraph*, *Ember Flame Wisp*, *Storm Cloud Spirit*, *Crystal Geode Spire*, *Void Singularity*, *Phantom Masquerade*, *Harvest Lantern*, *Arcane Wizard Hat*, *Crowned Jelly Slime*, and *Spectral Ember Skull*.
- **Living Full-Screen Ambient Particles**: Added a fast (`< 0.25 ms` at 1080p) pure-C11 ambient particle layer around companions across both the desktop wallpaper and the 1:1 Studio stage with 7 modes (`Auto`, `Fireflies`, `Stardust` with shooting stars, `Matrix` ASCII glyphs, `Embers`, `Petals`, `Off`), adjustable `Particle Density` and `Particle Speed` sliders, theme-matched colors, **live mouse-direction flow** (particles actively drift left/right/up/down toward the cursor), beat-reactive shimmer, and soft face attenuation (`Backdrop` tab, alongside 8 clearly colored `Base Tint` swatches).
- **Character-Aware `Behavior → Animations` & Stage Dock**: `Behavior → Animations`, the Look & Effects drawer, and the bottom Stage Dock now dynamically filter strictly to capabilities supported by the active companion (hiding unsupported items like *Purr*, *Wink*, *Orbiting Firefly Orb*, or *Night Glow Eyes* on single-optic Mecha, single-eye Cosmic entities, or eyeless Custom characters) with tailored labels (*Standby*, *Dormant*, *Happy ^ ^*, *Radiant Joy*) and a live context indicator.
- **Rebranded to Unique Name `GlimDesk`**: Renamed the entire application, native sources, headers, assets, release binaries, desktop launcher, and GitHub repository (`Tuxler2/GlimDesk`) to a 100% unique name with zero repository collisions.
- **Bigger Default UI & Live Interface / Font Settings**:
  - Enlarged default Gallery bars, prominent collection divider banners, thicker sliders, larger buttons, wider sidebar, and bigger default typography across both Studio and Character Forge.
  - Added **Interface & Fonts** in *Settings*: 3 embedded built-in UI fonts (*Sans*, *Mono*, *Serif*), *Normal* / *Large* text sizes, *Compact* / *Normal* / *Large* control scaling, 6 UI accent colors, and *High Contrast Borders*.
- **Streamlined 4-Tab Workspace (`Gallery` · `Behavior` · `Backdrop` · `Settings`)**:
  - **Gallery**: Pure visual ASCII art cards grouped into **Creatures**, **Mecha**, **Cosmic**, and **Custom** sections (`All` / `Creatures` / `Mecha` / `Cosmic` / `Custom`), viewport-aware lazy thumbnail rendering, compact palette rail, and crisp **+ New** / **Edit Selected** controls.
  - **Behavior (`Music` | `Animations`)**: Dedicated **Music** section (live 28-bar 3-band equalizer, Now Playing readout, BPM lock, 5 dance styles, beat rim glow & sparkles) paired with an **Animations** section featuring **6 Default Standing Animations** (*Breathing*, *Floating*, *Vibe Bounce*, *Cozy Sleep*, *Alert Scan*, *Happy Purr*), 5 personalities, living habits/auras, gaze speed, and periodic auto-animations.
  - **Backdrop**: 6 ambient scenes + custom photo import with *Fill / Fit / Center* framing, 2-pass *Bokeh Blur*, *Darken*, *Overlay / Hologram* blending, and automatic palette matching.
  - **Settings**: Clean app-wide settings only (Wallpaper toggle & status, Start on Login, Fullscreen Auto-Pause, FPS cap, in-app GitHub Releases updater, config directory, reset defaults).
- **Redesigned 3-Mode Character Forge with Crisp Live ASCII Stage**:
  - **Build**: Replaced the blurry upscaled solid center canvas with a **full-resolution Live ASCII stage** (with optional `Live ASCII | Guide` toggle), larger accessible buttons & sliders, organized into 4 clean sub-tabs (*Shape*, *Head*, *Face*, *Colors*) with **15 Creature/Mecha/Cosmic presets**, 12 head silhouettes, 12 headgear styles (including Wizard Hat, Saturn Rings, Solar Corona, Axolotl Gills, V-Fin Crest, Antennas, Dragon Horns, Moth Plumes), 10 accessories, and crisp `Edit Selected` support for all 45 built-in companions and existing `.vgch` characters.
  - **From Image (Living Image Creator)**: No longer assumes a cat face — turns any photo into an animated ASCII companion with 4 extraction pipelines (*Auto Cutout*, *Ink Sketch*, *Luma Pop*, *Soft Frame*), 4 living styles (*Full Color*, *Theme Tint*, *Neon Edges*, *Duotone*), and **Living Motion FX** (*3D Mouse Parallax*, *Beat Neon Rim Glow*, *Energy Scan Wave*, *Orbiting Aura Sparks*, plus optional 0/1/2 living eyes).
  - **Pro Artist Paint Studio**: Completely rebuilt Paint mode for both artists and everyday users — 8 tools (*Brush*, *Eraser*, *Flood Fill*, *Eyedropper Picker* + right-click anytime, *Line*, *Oval*, *Box* with Filled/Outline & Shift-constrain, and *Shade* Lighten/Darken/Soften), smooth sub-pixel interpolated strokes, Size/Opacity/Hardness controls, *Alpha Lock* (paint inside silhouette), *Off / H / V / 4-Way* symmetry guides, 4× mouse-wheel zoom & middle-drag pan, optional pixel grid, 24-step `Ctrl+Z` / `Ctrl+Y` Undo & Redo, artist hotkeys (`B/E/G/I/L/O/R/S/[/]/X/M/0`), *Color Studio* (Primary/Secondary swap, 5-step Auto Shade Ramp, 16 swatches, live Rainbow Hue/Sat/Brightness bars), canvas helpers (*Auto Outline*, *Flip H*, *Center*), and 1-click loading of any of the 45 built-in companions to paint directly on top of.
- **1:1 Live Desktop Stage**: Preview matches exact screen aspect ratio (`1920 × 1080`, etc.) with interactive **Move & Size (`M`)** dragging, corner resize handles, scroll-to-zoom, and magnetic center snap.
- **Simple Flat Minimal Icon & Pure-C Repository Layout**: Designed a clean flat 3-color geometric app icon (`assets/glimdesk.png` / `.ico`), added `.gitattributes` for accurate C language stats, renamed `glimdesk_web_assets.h` to `glimdesk_embedded.h`, added root `Makefile`, multi-distro Linux build instructions (Debian/Ubuntu, Arch, Fedora, openSUSE, Void, Alpine, NixOS, Gentoo), dedicated [docs/FORMATS.md](docs/FORMATS.md), standalone `tools/win_diag.c`, and pure-C11 GitHub Actions CI.

### Fixed
- **Smart Passive Music Detection (No Random Self-Vibing, Zero Window Spying)**: Removed Windows `EnumWindows`/`GetWindowTextW` window-title scanning completely for maximum user privacy/safety; added a 28 Hz DC-blocking high-pass filter, `-45 dBFS` noise gate, safe AGC floor, and a ~2-second passive acoustic Music Classifier (continuity, multi-band fullness, envelope modulation, beat coherence, speech damper, and smooth hysteresis lock) so GlimDesk ignores silence, DC hum, UI alerts, and Discord/YouTube talking while locking smoothly onto real music.
- **Strict Separation of Character Color vs. Backdrop Tint**: Anchored character ASCII tiles and RGB custom character rendering to a fixed neutral ink base, composited solid backdrops via `cell_alpha`, derived ambient scene glows & ambient particles solely from `Backdrop Tint` (not `cfg->variant`), and defaulted `Match Colors to Photo` to OFF — so picking a character color in **Gallery** ONLY changes the character, and picking a **Backdrop Tint** in **Backdrop** ONLY changes the background.
- **Fixed Animation Clipping Barrier**: Expanded the internal ASCII coordinate canvas headroom (`1.26×`), switched desktop scaling to aspect-fit (`min(sx, sy) * 1.05`), and tied lower-bust feathering to the companion's own animated offset so tall ears, horns, hats, and flames never clip against an invisible edge during *Floating*, *Vibe Bounce*, or cursor gaze.
- **Fixed `Text Size = Large` Overflow**: Added strict auto-ellipsis clipping to `ui_text_center()`, replaced all static `ui_text_w()` calls with context-aware `ui_text_w_ctx(u, ...)`, dynamically widened the sidebar/pills/dock, and converted Settings, Behavior, Backdrop, and Gallery cards to font-metric flow layout so large text never escapes its frame.
- **Fixed Wallpaper Turning Off When Changing Options**: Replaced POSIX one-shot `signal(SIGUSR1, ...)` (`__sysv_signal` under `_POSIX_C_SOURCE`) with persistent `sigaction(SA_RESTART)` installed before daemon state registration, added nanosecond/100ns timestamp polling, shared-read `_wfsopen(..., _SH_DENYNO)` + unique per-PID atomic temp files + `MoveFileExW` retry backoff on Windows, D3D11 device-lost recovery, and live PID recovery in Studio so rapid option changes always hot-reload silently in-place without closing or disabling the wallpaper.
- **Instant Live Auto-Sync**: Changes sync automatically to the desktop wallpaper without needing to re-enable it; replaced global Windows stop event with race-free per-PID named events (`Local\GlimDeskStop_<pid>`, `Local\GlimDeskReload_<pid>`) and `SIGUSR1` on Linux.
- **Zero-Flash Linux Rendering**: Eliminated X11 black flashing and blank modal frames via private heap double-buffering (`back_fb`), `XSync` synchronization before SHM copy, `background_pixmap = None`, and skipping background stage rendering while modals are open.
- **Crisp Editing of Built-in Characters**: Fixed blurry/glitchy customization of default cats by generating clean procedural SDF templates in `forge_open_builtin_style()` instead of sampling rasterized ASCII cells.

### Removed
- Removed all obsolete Python package code (`glimdesk/`), HTML/JS web assets (`studio.html`, `eye.html`), `pyproject.toml`, and `docs/API.md` now that GlimDesk is 100% native C11.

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
