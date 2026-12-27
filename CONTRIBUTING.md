# Contributing to GazeDesk

Thank you for your interest in contributing to, forking, or extending GazeDesk! GazeDesk is free software released under the [GNU General Public License v3.0](LICENSE).

## Getting Started

1. **Fork & clone** the repository:
   ```bash
   git clone https://github.com/<your-username>/GazeDesk.git
   cd GazeDesk
   ```
2. **Install build prerequisites**:
   - **Linux**: `gcc`, `libx11-dev`, `libxext-dev`, `python3`, `pillow` (`pip install pillow`)
   - **Windows cross-compile (optional)**: `zig` (`0.13+`)
   - **AppImage packaging (optional)**: `appimagetool`
3. **Build & smoke-test**:
   ```bash
   python3 native/generate_assets.py
   gcc -O3 -Wall -Wextra -Wno-unused-function -std=c11 native/gazedesk_engine.c \
       -o native/gazedesk-engine -lX11 -lXext -lm -lpthread -ldl
   ./native/gazedesk-engine --status
   ```
   Or build all release targets (`native/gazedesk-engine`, `dist/GazeDesk.exe`, `dist/GazeDesk-x86_64.AppImage`):
   ```bash
   bash scripts/build-releases.sh
   ```

## Architecture & Key Rules

Before editing, skim [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/API.md](docs/API.md).

- **Keep C11 & Web preview synchronized**: Any visual or behavior change in `native/gazedesk_engine.c` should be mirrored in `gazedesk/web/eye.html` so Studio matches the desktop wallpaper 1:1.
- **Zero runtime dependencies**: Do not introduce external shared libraries, frameworks, or runtimes — GazeDesk must remain a single standalone executable.
- **Regenerate embedded headers**: Always run `python3 native/generate_assets.py` after modifying `gazedesk/web/*` or `config.default.json`.
- **Keep Studio silky-smooth**: Heavy rendering belongs in `eye.html`'s `OffscreenCanvas` Web Worker or cached canvases — never block the Studio main thread.
- **Zero warnings**: Linux builds should compile cleanly under `-Wall -Wextra -std=c11`, and JS inside `studio.html` / `eye.html` must pass `node --check`.

## Pull Requests

1. Create a focused branch (`feat/...` or `fix/...`).
2. Explain *what* changed and *why* in your PR description.
3. Attach before/after screenshots for any UI, character, or visual changes.
4. Ensure GitHub Actions CI passes cleanly.

## Reporting Issues

Use the [Issue Templates](.github/ISSUE_TEMPLATE) and include:
- OS version (e.g., Windows 11 25H2, Arch Linux X11, Void Linux PulseAudio)
- Output of `GazeDesk --status`
- Clear steps to reproduce
