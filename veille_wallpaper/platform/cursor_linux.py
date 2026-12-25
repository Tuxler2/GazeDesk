"""Pure-ctypes X11 global mouse pointer tracker and monitor geometry helper."""

from __future__ import annotations

import ctypes
import ctypes.util
import threading
import time
from typing import Callable

Button1Mask = 1 << 8
Button3Mask = 1 << 10


def _load_x11() -> ctypes.CDLL:
    name = ctypes.util.find_library("X11") or "libX11.so.6"
    lib = ctypes.CDLL(name)
    lib.XOpenDisplay.argtypes = [ctypes.c_char_p]
    lib.XOpenDisplay.restype = ctypes.c_void_p
    lib.XCloseDisplay.argtypes = [ctypes.c_void_p]
    lib.XCloseDisplay.restype = ctypes.c_int
    lib.XDefaultScreen.argtypes = [ctypes.c_void_p]
    lib.XDefaultScreen.restype = ctypes.c_int
    lib.XRootWindow.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.XRootWindow.restype = ctypes.c_ulong
    lib.XDisplayWidth.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.XDisplayWidth.restype = ctypes.c_int
    lib.XDisplayHeight.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.XDisplayHeight.restype = ctypes.c_int
    lib.XQueryPointer.argtypes = [
        ctypes.c_void_p,
        ctypes.c_ulong,
        ctypes.POINTER(ctypes.c_ulong),
        ctypes.POINTER(ctypes.c_ulong),
        ctypes.POINTER(ctypes.c_int),
        ctypes.POINTER(ctypes.c_int),
        ctypes.POINTER(ctypes.c_int),
        ctypes.POINTER(ctypes.c_int),
        ctypes.POINTER(ctypes.c_uint),
    ]
    lib.XQueryPointer.restype = ctypes.c_int
    return lib


def get_x11_monitor_geometry(monitor: str | int = "primary") -> tuple[int, int, int, int]:
    """Return (x, y, width, height) for the chosen monitor or full X11 screen."""
    try:
        import gi

        gi.require_version("Gdk", "3.0")
        from gi.repository import Gdk

        display = Gdk.Display.get_default()
        if display is not None:
            n = display.get_n_monitors()
            if n > 0:
                if str(monitor).lower() == "all":
                    xs, ys, x2s, y2s = [], [], [], []
                    for i in range(n):
                        mon = display.get_monitor(i)
                        sf = max(1, int(mon.get_scale_factor()))
                        g = mon.get_geometry()
                        xs.append(g.x * sf)
                        ys.append(g.y * sf)
                        x2s.append((g.x + g.width) * sf)
                        y2s.append((g.y + g.height) * sf)
                    return min(xs), min(ys), max(x2s) - min(xs), max(y2s) - min(ys)
                if str(monitor).isdigit() and int(monitor) < n:
                    mon = display.get_monitor(int(monitor))
                    sf = max(1, int(mon.get_scale_factor()))
                    g = mon.get_geometry()
                    return g.x * sf, g.y * sf, g.width * sf, g.height * sf
                mon = display.get_primary_monitor() or display.get_monitor(0)
                sf = max(1, int(mon.get_scale_factor()))
                g = mon.get_geometry()
                return g.x * sf, g.y * sf, g.width * sf, g.height * sf
    except Exception:
        pass

    x11 = _load_x11()
    dpy = x11.XOpenDisplay(None)
    if not dpy:
        return 0, 0, 1920, 1080
    try:
        scr = x11.XDefaultScreen(dpy)
        return 0, 0, x11.XDisplayWidth(dpy, scr), x11.XDisplayHeight(dpy, scr)
    finally:
        x11.XCloseDisplay(dpy)


class X11CursorTracker:
    """Polls global X11 pointer coordinates and click edges at ~60 Hz."""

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
        x11 = _load_x11()
        dpy = x11.XOpenDisplay(None)
        if not dpy:
            return
        try:
            root = x11.XRootWindow(dpy, x11.XDefaultScreen(dpy))
            r_ret = ctypes.c_ulong()
            c_ret = ctypes.c_ulong()
            rx = ctypes.c_int()
            ry = ctypes.c_int()
            wx = ctypes.c_int()
            wy = ctypes.c_int()
            mask = ctypes.c_uint()

            last_rx = None
            last_ry = None
            prev_lmb = False
            prev_rmb = False

            while not self._stop.is_set():
                if x11.XQueryPointer(
                    dpy,
                    root,
                    ctypes.byref(r_ret),
                    ctypes.byref(c_ret),
                    ctypes.byref(rx),
                    ctypes.byref(ry),
                    ctypes.byref(wx),
                    ctypes.byref(wy),
                    ctypes.byref(mask),
                ):
                    m = mask.value
                    lmb = bool(m & Button1Mask)
                    rmb = bool(m & Button3Mask)
                    click_btn = 0
                    if lmb and not prev_lmb:
                        click_btn = 1
                    elif rmb and not prev_rmb:
                        click_btn = 3
                    prev_lmb = lmb
                    prev_rmb = rmb

                    if rx.value != last_rx or ry.value != last_ry or click_btn:
                        last_rx = rx.value
                        last_ry = ry.value
                        nx = (rx.value - self._x) / max(1, self._w)
                        ny = (ry.value - self._y) / max(1, self._h)
                        try:
                            self._on_event(nx, ny, click_btn)
                        except Exception:
                            pass
                time.sleep(self._interval)
        finally:
            x11.XCloseDisplay(dpy)
