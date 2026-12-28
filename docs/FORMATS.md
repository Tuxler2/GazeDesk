# GlimDesk File Formats & Configuration Schema

This reference documents GlimDesk's on-disk JSON and binary formats so developers and modders can build external character generators, theme tools, or automation scripts.

---

## 1. Data Directories

| OS | Config Directory | Runtime / Cache Directory |
| --- | --- | --- |
| **Linux** | `$XDG_CONFIG_HOME/glimdesk` (default `~/.config/glimdesk`) | `$XDG_CACHE_HOME/glimdesk` (default `~/.cache/glimdesk`) |
| **Windows** | `%APPDATA%\GlimDesk` | `%LOCALAPPDATA%\GlimDesk` |

Files inside the config directory:
- `config.json` — active Studio & wallpaper settings
- `characters.json` — index of user-created custom characters
- `characters/<id>.vgch` — binary custom character grids
- `bg_image.raw` — native `VEBG` wallpaper backdrop image
- `bg_image.jpg` — compressed preview copy of imported backdrop

---

## 2. `config.json` Schema

See [`config.default.json`](../config.default.json) for canonical default values.

### Companion & Appearance

| Key | Type | Values / Range | Description |
| --- | --- | --- | --- |
| `cat_mode` | `bool` | `true` | Enables companion mode |
| `cat_style` | `string` | **Creatures (15)**: `tabby`, `lynx`, `siamese`, `kawaii`, `panther`, `creature_kitsune`, `creature_owl`, `creature_dragon`, `creature_wolf`, `creature_bunny`, `creature_bat`, `creature_panda`, `creature_moth`, `creature_frog`, `creature_axolotl` · **Mecha (15)**: `mecha_crt`, `mecha_pulse`, `mecha_nova`, `mecha_aegis`, `mecha_kitsune`, `mecha_sentinel`, `mecha_byte`, `mecha_valkyrie`, `mecha_visor`, `mecha_arcade`, `mecha_trioptic`, `mecha_boombox`, `mecha_turret`, `mecha_diver`, `mecha_prism` · **Cosmic (15)**: `cosmic_ghost`, `cosmic_oni`, `cosmic_saturn`, `cosmic_moon`, `cosmic_eclipse`, `cosmic_seraph`, `cosmic_flame`, `cosmic_cloud`, `cosmic_crystal`, `cosmic_void`, `cosmic_mask`, `cosmic_lantern`, `cosmic_wizard`, `cosmic_slime`, `cosmic_skull` · or `custom:<id>` | Active companion silhouette |
| `custom_char_rev` | `int` | `>= 0` | Monotonic revision counter bumped whenever a `.vgch` file is saved |
| `eye` | `string` | `cat`, `amber`, `crimson`, `ice`, `gold`, `emerald`, `violet`, `rose`, `ember`, `frost`, `solar` | Active character-only color palette |
| `custom_palette` | `object` | `{ enabled, lid_light, lid_dark, iris_light, iris_dark, sclera_light, sclera_dark }` | Optional custom hex RGB ink overrides |
| `zoom` | `float` | `0.25 .. 2.50` | Companion scale on desktop |
| `offset_x`, `offset_y` | `float` | `-0.85 .. +0.85` | Normalized stage offset |
| `opacity` | `float` | `0.10 .. 1.00` | Master companion opacity |
| `brightness`, `contrast`, `saturate` | `float` | `0.25 .. 2.00` | Post-palette color tuning |
| `hue_rotate` | `float` | `-180.0 .. +180.0` | Palette hue rotation in degrees |

### Behavior, Standing Animations & Audio

| Key | Type | Values / Range | Description |
| --- | --- | --- | --- |
| `idle_anim` | `string` | `breathing`, `floating`, `bounce`, `sleep`, `scan`, `purr` | Default standing animation when idle |
| `personality` | `string` | `cozy`, `playful`, `sleepy`, `hunter`, `zen` | Blink cadence, gaze temperament & quirk style |
| `idle_life` | `bool` | `true` / `false` | Enables spontaneous glances, ear twitches & micro-motions |
| `music_reactive` | `bool` | `true` / `false` | Enables live 3-band system audio reactivity |
| `music_sensitivity` | `float` | `0.25 .. 3.00` | Audio gain multiplier |
| `music_glow` | `bool` | `true` / `false` | Beat-synced silhouette rim glow |
| `vibe_style` | `string` | `headbob`, `groove`, `rave`, `lofi`, `aura` | Music dance choreography |
| `track_mouse` | `bool` | `true` / `false` | Eye & head cursor tracking |
| `gaze_sensitivity` | `float` | `0.20 .. 2.00` | Cursor gaze responsiveness |
| `invert_x`, `invert_y` | `bool` | `true` / `false` | Invert gaze axes |
| `click_action`, `right_click_action` | `string` | `none`, `purr`, `wink`, `bounce`, `alert`, `nap`, `blink`, `ripple`, `beam` | Desktop click reaction |
| `effects` | `object` | Booleans: `lamp`, `night`, `heartbeat`, `orbit`, `etch`, `squint`, `halo`, `cloudy`, `sleep`, `sparkles` | Toggleable visual effects & auras |
| `auto_events` | `object` | Seconds (`0` = off): `tear_sec`, `ripple_sec`, `comet_sec`, `beam_sec`, `twist_sec` | Periodic automatic animations |

### Backdrop & Runtime

| Key | Type | Values / Range | Description |
| --- | --- | --- | --- |
| `background` | `string` | Hex `#RRGGBB` | Backdrop-only base tint color (never tints character) |
| `bg_preset` | `string` | `solid`, `vignette`, `aurora`, `grid`, `stars`, `ember` | Built-in ambient backdrop scene |
| `ambient_particles` | `string` | `auto`, `fireflies`, `stardust`, `matrix`, `embers`, `petals`, `off` | Full-screen living ambient particles around companion (`auto` matches collection) |
| `particle_density` | `float` | `0.20 .. 1.50` | Ambient particle count multiplier (default `0.90`) |
| `particle_speed` | `float` | `0.15 .. 2.50` | Ambient particle drift & mouse-flow speed multiplier (default `0.75`) |
| `bg_image_enabled` | `bool` | `true` / `false` | Use custom `bg_image.raw` backdrop |
| `bg_image_fit` | `string` | `cover`, `contain`, `center` | Photo framing mode |
| `bg_image_blend` | `string` | `overlay`, `screen` | Cutout vs. additive hologram compositing |
| `bg_image_blur` | `int` | `0 .. 12` | 2-pass separable bokeh blur radius (px) |
| `bg_image_dim` | `float` | `0.00 .. 0.85` | Backdrop darkening overlay |
| `bg_image_rev` | `int` | `>= 0` | Revision counter bumped on new photo import |
| `fps` | `int` | `15 .. 120` | Wallpaper engine frame rate cap |
| `pause_when_fullscreen` | `bool` | `true` / `false` | Auto-pause rendering at 0% CPU during fullscreen apps |
| `ui_font` | `string` | `sans`, `mono`, `serif` | Built-in Studio UI font family |
| `ui_text_size` | `string` | `normal`, `large` | Studio UI text size tier |
| `ui_scale` | `string` | `compact`, `normal`, `large` | Studio bar, button & panel sizing |
| `ui_accent` | `string` | `lime`, `sky`, `violet`, `amber`, `rose`, `white` | Studio UI accent theme color |
| `ui_high_contrast` | `bool` | `true` / `false` | Stronger visible borders & divider bars |

---

## 3. `.vgch` — Custom Character Binary Format

Stored at `<config_dir>/characters/<id>.vgch` and indexed by `<config_dir>/characters.json`.
All multibyte integers and floats are **little-endian**.

### Header (64 bytes)

| Offset | Size | Type | Field | Description |
| --- | --- | --- | --- | --- |
| `0x00` | 4 | `char[4]` | `magic` | ASCII `"VGCH"` (`56 47 43 48`) |
| `0x04` | 2 | `uint16` | `width` | Grid width (default `128`, valid `16..256`) |
| `0x06` | 2 | `uint16` | `height` | Grid height (default `88`, valid `16..256`) |
| `0x08` | 1 | `uint8` | `color_mode` | `0` = follow active theme palette, `1` = preserve original cell RGB |
| `0x09` | 1 | `uint8` | `eye_count` | Number of live tracking eyes (`0`, `1`, or `2`) |
| `0x0A` | 1 | `uint8` | `eye_shape` | `0` = Round, `1` = Cat Slit, `2` = Fierce, `3` = Cyber Visor, `4` = Starry |
| `0x0B` | 1 | `uint8` | `flags` | Feature bitmask (see table below) |
| `0x0C` | 4 | `float32` | `eye0_x` | Left eye X in normalized stage space (`-0.823 .. +0.823`) |
| `0x10` | 4 | `float32` | `eye0_y` | Left eye Y (`-0.50 .. +0.50`) |
| `0x14` | 4 | `float32` | `eye1_x` | Right eye X |
| `0x18` | 4 | `float32` | `eye1_y` | Right eye Y |
| `0x1C` | 4 | `float32` | `eye_w` | Eye half-width (default `0.112`) |
| `0x20` | 4 | `float32` | `eye_h` | Eye half-height (default `0.082`) |
| `0x24` | 4 | `float32` | `eye_tilt` | Eye slant angle in radians (`-0.30 .. +0.30`) |
| `0x28` | 24 | `uint8[24]` | `reserved` | Zero-filled for forward compatibility |

### `flags` Bitmask (`0x0B`)

| Bit | Mask | Effect |
| --- | --- | --- |
| `0` | `0x01` | Animated procedural whiskers |
| `1` | `0x02` | Beat-reactive neon silhouette rim glow |
| `2` | `0x04` | **3D Mouse Parallax** (depth-tilted motion following the cursor) |
| `3` | `0x08` | **Energy Scan Wave** (sweeping holographic ASCII shimmer across cells) |
| `4` | `0x10` | **Orbiting Aura Sparks** (floating ASCII particles orbiting the silhouette) |

### Cell Payload (`width × height × 6` bytes, starting at `0x40`)

Row-major order, 6 unsigned bytes per cell: `[r, g, b, alpha, region, luminance]` (`0..255`):
- `r, g, b`: Original color (used when `color_mode == 1`).
- `alpha`: Silhouette opacity (`0` = transparent background).
- `region`: Palette channel when `color_mode == 0` (`0` = Body, `1` = Accent/Highlight, `2` = Detail/Outline).
- `luminance`: Surface brightness (`0..255`) mapped onto ASCII glyph density.

---

## 4. `VEBG` — Native Wallpaper Backdrop Format

Stored at `<config_dir>/bg_image.raw` for instant zero-decode daemon loading:

| Offset | Size | Type | Field | Description |
| --- | --- | --- | --- | --- |
| `0x00` | 4 | `char[4]` | `magic` | ASCII `"VEBG"` (`56 45 42 47`) |
| `0x04` | 4 | `uint32` | `width` | Image width (`16 .. 4096`, little-endian) |
| `0x08` | 4 | `uint32` | `height` | Image height (`16 .. 4096`, little-endian) |
| `0x0C` | `w × h × 3` | `uint8[]` | `pixels` | Tightly packed RGB24 pixel data (top-to-bottom) |
