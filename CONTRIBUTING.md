# Contributing to GazeDesk

Thanks for your interest in improving GazeDesk.

## Getting started
1. Fork and clone the repository.
2. Install `gcc`, `python3` (+ Pillow) and, for Windows builds, `zig`.
3. Build with `bash scripts/build-releases.sh`.

## Project layout
- `native/` — C11 engine, audio capture, embedded server/updater.
- `gazedesk/web/` — Studio (`studio.html`) and live preview renderer (`eye.html`).
- `scripts/` — build and release tooling.

## Guidelines
- Keep `eye.html` rendering in sync with `native/gazedesk_engine.c`.
- Do not add runtime dependencies; the app ships as a single binary.
- Test on the platform you change (Windows and Linux behave differently for desktop attachment).
- Keep commits focused and describe *why* in the message.

## Pull requests
Open a PR against `main` with a clear description and screenshots for UI changes. CI must pass.

## Reporting bugs
Use the issue templates. Include your OS version, GazeDesk version (`GazeDesk --status`) and steps to reproduce.
