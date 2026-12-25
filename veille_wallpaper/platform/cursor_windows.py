"""Pure-ctypes Windows global mouse pointer tracker and monitor geometry helper."""

from __future__ import annotations

import ctypes
import threading
import time
from typing import Callable


class _POINT(ctypes.Structure):
    _fields_ = [("x", ctypes.c_long), ("y", ctypes.c_long)]


def get_windows_monitor_geometry(monitor: str | int = "primary") -> tuple[int, int, int, int]:
    """Return (x, y, width, height) on Windows."""
    user32 = ctypes.windll.user32
    try:
        user32.SetProcessDPIAware()
    except Exception:
        pass

    if str(monitor).lower() == "all":
        x = user32.GetSystemMetrics(76)  # SM_XVIRTUALSCREEN
        y = user32.GetSystemMetrics(77)  # SM_YVIRTUALSCREEN
        w = user32.GetSystemMetrics(78)  # SM_CXVIRTUALSCREEN
        h = user32.GetSystemMetrics(79)  # SM_CYVIRTUALSCREEN
        return int(x), int(y), int(w), int(h)

    w = user32.GetSystemMetrics(0)  # SM_CXSCREEN
    h = user32.GetSystemMetrics(1)  # SM_CYSCREEN
    return 0, 0, int(w), int(h)


class WindowsCursorTracker:
    """Polls global Windows cursor position and click edges via user32."""

    def __init__(
        self,
        geometry: tuple[int, int, int, int],
        on_event: Callable[[float, float, int], None],
        hz: int = 60,
    ) -> None:
        self._x, self._y, self._w, self._h = geometry
        self._on_event = on_event
        self._interval = 1.0 / max(15, min(120, hz))
        self._stop = threading.Event()
        self._thread = threading.Thread(target=self._run, daemon=True)

    def start(self) -> None:
        self._thread.start()

    def stop(self) -> None:
        self._stop.set()

    def _run(self) -> None:
        user32 = ctypes.windll.user32
        pt = _POINT()
        last_x = None
        last_y = None
        prev_lmb = False
        prev_rmb = False

        while not self._stop.is_set():
            if user32.GetCursorPos(ctypes.byref(pt)):
                lmb = bool(user32.GetAsyncKeyState(0x01) & 0x8000)
                rmb = bool(user32.GetAsyncKeyState(0x02) & 0x8000)
                click_btn = 0
                if lmb and not prev_lmb:
                    click_btn = 1
                elif rmb and not prev_rmb:
                    click_btn = 3
                prev_lmb = lmb
                prev_rmb = rmb

                if pt.x != last_x or pt.y != last_y or click_btn:
                    last_x = pt.x
                    last_y = pt.y
                    nx = (pt.x - self._x) / max(1, self._w)
                    ny = (pt.y - self._y) / max(1, self._h)
                    try:
                        self._on_event(nx, ny, click_btn)
                    except Exception:
                        pass
            time.sleep(self._interval)
