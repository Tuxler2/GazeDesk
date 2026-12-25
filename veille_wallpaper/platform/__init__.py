"""Platform dispatch for Linux (X11/Wayland) and Windows."""

from __future__ import annotations

import os
import platform
from typing import Any

from ..server import WallpaperServer


def detect_platform() -> str:
    sys_name = platform.system().lower()
    if sys_name == "windows":
        return "windows"
    if sys_name == "linux":
        if os.environ.get("WAYLAND_DISPLAY") and not os.environ.get("DISPLAY"):
            return "linux-wayland"
        return "linux-x11"
    raise RuntimeError(f"Unsupported platform: {sys_name}")


def run_wallpaper(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    plat = detect_platform()
    backend = str(config.get("backend", "auto")).lower()

    if plat == "windows" or backend == "windows":
        from .windows import run_windows_wallpaper

        return run_windows_wallpaper(server, config, debug=debug)

    if plat == "linux-wayland":
        from .linux_wayland import run_wayland_wallpaper

        return run_wayland_wallpaper(server, config, debug=debug)

    from .linux_x11 import run_x11_wallpaper

    return run_x11_wallpaper(server, config, debug=debug)
