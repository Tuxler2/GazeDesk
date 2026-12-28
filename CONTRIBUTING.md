# Contributing to GlimDesk

Thank you for contributing to, forking, or extending GlimDesk! GlimDesk is free software licensed under the [GNU General Public License v3.0](LICENSE).

## Getting Started

1. **Clone the repository** (or fork it first if opening a Pull Request):
   ```bash
   git clone https://github.com/Tuxler2/GlimDesk.git
   cd GlimDesk
   ```
2. **Install build prerequisites**:
   - **Linux**: `gcc` (or `clang`), `make`, X11 + Xext dev headers, `python3`, `pillow`, and DejaVu fonts (see [Building from Source](README.md#building-from-source) for exact `apt`, `pacman`, `dnf`, `zypper`, `xbps-install`, `apk`, `nix-shell`, and `emerge` commands)
   - **Windows cross-compile (optional)**: [`zig`](https://ziglang.org/) (`0.13+`)
   - **AppImage packaging (optional)**: `appimagetool` (downloaded automatically by `scripts/build-releases.sh`)
3. **Build & verify**:
   ```bash
   make assets       # Regenerate embedded headers (only needed when changing assets or config.default.json)
   make              # Build native Linux binary (-O3 -Wall -Wextra -std=c11)
   make benchmark    # Verify headless 1080p render performance
   make asan         # Build with AddressSanitizer + UBSan for memory-safety checks
   ```
   Or build all release targets (`native/glimdesk-engine`, `dist/GlimDesk.exe`, `dist/GlimDesk-x86_64.AppImage`):
   ```bash
   make releases
   ```

## Engineering Guidelines

Before making changes, read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/FORMATS.md](docs/FORMATS.md).

- **100% Native C11, zero runtime dependencies**: Do not introduce external shared libraries, browser runtimes, or heavy UI frameworks — GlimDesk must compile into a single standalone executable on both Windows and Linux.
- **Zero compiler warnings**: Keep both Linux (`gcc -Wall -Wextra -std=c11`) and Windows (`zig cc -target x86_64-windows-gnu -Wall -Wextra`) builds warning-free.
- **Memory safety**: Run `make asan` and test with `./native/glimdesk-engine-asan --benchmark` (or Valgrind) when touching rendering buffers, `.vgch` parsing, or image loading.
- **Regenerate embedded headers**: Run `make assets` (`python3 native/generate_assets.py`) after editing `config.default.json` or icon assets.
- **Verify UI visually**: Run `./native/glimdesk-engine --qa-shots /tmp/qa` to render headless screenshots of every Studio tab and Character Forge mode before opening a PR.

## Pull Requests

1. Create a focused branch (`feat/...` or `fix/...`).
2. Explain *what* changed and *why* in your PR description.
3. Include screenshots for any visual, Forge, or UI layout changes.
4. Confirm GitHub Actions CI passes cleanly.

## Reporting Issues

Use the [Issue Templates](.github/ISSUE_TEMPLATE) and include:
- OS version (e.g., Windows 11 25H2, Arch Linux X11, Ubuntu 24.04)
- Output of `GlimDesk --status`
- Clear steps to reproduce (and `GlimDeskDiag.exe` report for Windows wallpaper-layer issues)
