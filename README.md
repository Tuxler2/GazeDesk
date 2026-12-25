# Veille Live Wallpaper Studio (Linux & Windows)

An ultra-fast, zero-lag, full-screen live wallpaper app built on a **native C11 port** of the Veille ASCII/engraved eye engine — tracking your cursor smoothly across your entire desktop on both **Linux** and **Windows**, with **no terminal or Python required**.

## Ready-to-Run Standalone Releases (`dist/`)

- **Windows (64-bit):** [`dist/VeilleWallpaper.exe`](dist/VeilleWallpaper.exe) (~451 KB single file)
  - Double-click to open **Veille Wallpaper Studio** (no Python, no PowerShell, no external DLLs).
  - Click **Apply & Enable Wallpaper** to run the native full-screen `WorkerW` wallpaper engine behind your desktop icons (supports Windows 10 & Windows 11 including 24H2+, Per-Monitor DPI Awareness V2).
  - Toggle **Start on Login** to launch automatically on Windows startup.
- **Linux (x86_64 AppImage):** [`dist/VeilleWallpaper-x86_64.AppImage`](dist/VeilleWallpaper-x86_64.AppImage) (~1.1 MB single file)
  - Run `./dist/VeilleWallpaper-x86_64.AppImage` (or double-click in your file manager) to open **Veille Wallpaper Studio** (native GTK3/WebKit2 window with automatic Chromium/browser fallback).
  - Click **Apply & Enable Wallpaper** to launch the full-screen MIT-SHM X11 wallpaper engine (`vxwm`, `dwm`, `i3`, `bspwm`, XFCE, KDE, Openbox).
  - CLI options also work directly on both binaries: `--wallpaper`, `--stop`, `--status`, `--benchmark`.

## Why It's Fast & Edge-to-Edge Full Screen

- **True Edge-to-Edge Full-Screen Cover Fill:** Automatically scales to cover 100% of any monitor aspect ratio (16:9, 16:10, 21:9, 4:3) with parallax overscan and background-anchored color filtering — **zero gray sidebars or seams**.
- **Native C11 Wallpaper Engine (`native/veille_engine.c`):**
  - Renders `1920×1080` in **~2.9 ms/frame (~335+ max FPS)** — **~2–4% CPU** and **~12 MB RAM**.
  - Pre-bakes brightness, contrast, saturation, hue rotation, opacity, and custom RGB inks into the tile palette (**0% extra per-frame filter overhead**).
  - Automatic pause when a fullscreen app or game is active.
- **All-in-One Studio GUI (`Veille Wallpaper Studio`):**
  - Pick from all **10 Veille eyes** or **9 presets**, customize **background & RGB lid/iris/sclera colors**, tweak zoom/position/effects/FPS, preview live, and click **Apply & Enable Wallpaper** or **Stop Wallpaper**.
  - Closing the Studio exits the GUI completely (`0% CPU`), leaving only the lightweight native wallpaper running.

## Rebuilding Releases from Source

```bash
cd /home/mrx/Projects/veille-wallpaper
./scripts/build-releases.sh
```

To also install the desktop menu entry locally on Linux:

```bash
./scripts/install-linux.sh
```
