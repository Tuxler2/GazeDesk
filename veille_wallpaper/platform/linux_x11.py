"""Linux X11 live wallpaper backends (WebKit2GTK primary + Chromium X11 fallback)."""

from __future__ import annotations

import ctypes
import ctypes.util
import os
import shutil
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import Any

from ..config import runtime_dir
from ..server import WallpaperServer
from .cursor_linux import X11CursorTracker, get_x11_monitor_geometry

XA_ATOM = 4
XA_CARDINAL = 6
PropModeReplace = 0
ShapeSet = 0
ShapeInput = 2
CWOverrideRedirect = 1 << 9


class _XSetWindowAttributes(ctypes.Structure):
    _fields_ = [
        ("background_pixmap", ctypes.c_ulong),
        ("background_pixel", ctypes.c_ulong),
        ("border_pixmap", ctypes.c_ulong),
        ("border_pixel", ctypes.c_ulong),
        ("bit_gravity", ctypes.c_int),
        ("win_gravity", ctypes.c_int),
        ("backing_store", ctypes.c_int),
        ("backing_planes", ctypes.c_ulong),
        ("backing_pixel", ctypes.c_ulong),
        ("save_under", ctypes.c_int),
        ("event_mask", ctypes.c_long),
        ("do_not_propagate_mask", ctypes.c_long),
        ("override_redirect", ctypes.c_int),
        ("colormap", ctypes.c_ulong),
        ("cursor", ctypes.c_ulong),
    ]


class _X11Helper:
    """Thin ctypes wrapper for lowering, click-through shaping, and EWMH desktop hints."""

    def __init__(self) -> None:
        x11_name = ctypes.util.find_library("X11") or "libX11.so.6"
        xext_name = ctypes.util.find_library("Xext") or "libXext.so.6"
        self.x11 = ctypes.CDLL(x11_name)
        try:
            self.xext: ctypes.CDLL | None = ctypes.CDLL(xext_name)
        except OSError:
            self.xext = None

        self.x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
        self.x11.XOpenDisplay.restype = ctypes.c_void_p
        self.x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
        self.x11.XDefaultScreen.argtypes = [ctypes.c_void_p]
        self.x11.XDefaultScreen.restype = ctypes.c_int
        self.x11.XRootWindow.argtypes = [ctypes.c_void_p, ctypes.c_int]
        self.x11.XRootWindow.restype = ctypes.c_ulong
        self.x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
        self.x11.XInternAtom.restype = ctypes.c_ulong
        self.x11.XChangeProperty.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong,
            ctypes.c_int, ctypes.c_int, ctypes.c_void_p, ctypes.c_int,
        ]
        self.x11.XLowerWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        self.x11.XMoveResizeWindow.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_int, ctypes.c_uint, ctypes.c_uint
        ]
        self.x11.XChangeWindowAttributes.argtypes = [
            ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.POINTER(_XSetWindowAttributes)
        ]
        self.x11.XUnmapWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        self.x11.XMapWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        self.x11.XFlush.argtypes = [ctypes.c_void_p]
        self.x11.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]

        if self.xext is not None:
            self.xext.XShapeCombineRectangles.argtypes = [
                ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int,
                ctypes.c_int, ctypes.c_int, ctypes.c_void_p,
                ctypes.c_int, ctypes.c_int, ctypes.c_int,
            ]

        self.dpy = self.x11.XOpenDisplay(None)
        if not self.dpy:
            raise RuntimeError("Cannot open X11 display (is DISPLAY set?)")

    def close(self) -> None:
        if self.dpy:
            self.x11.XCloseDisplay(self.dpy)
            self.dpy = None

    def _atom(self, name: str) -> int:
        return int(self.x11.XInternAtom(self.dpy, name.encode("ascii"), 0))

    def configure_wallpaper_window(self, xid: int, x: int, y: int, w: int, h: int, override_redirect: bool = True) -> None:
        if override_redirect:
            attrs = _XSetWindowAttributes()
            attrs.override_redirect = 1
            self.x11.XChangeWindowAttributes(self.dpy, xid, CWOverrideRedirect, ctypes.byref(attrs))

        # EWMH desktop hints (for EWMH WMs like XFCE/KDE/Openbox/i3)
        wtype = (ctypes.c_ulong * 1)(self._atom("_NET_WM_WINDOW_TYPE_DESKTOP"))
        self.x11.XChangeProperty(
            self.dpy, xid, self._atom("_NET_WM_WINDOW_TYPE"), XA_ATOM, 32, PropModeReplace, wtype, 1
        )

        states = (ctypes.c_ulong * 4)(
            self._atom("_NET_WM_STATE_BELOW"),
            self._atom("_NET_WM_STATE_STICKY"),
            self._atom("_NET_WM_STATE_SKIP_TASKBAR"),
            self._atom("_NET_WM_STATE_SKIP_PAGER"),
        )
        self.x11.XChangeProperty(
            self.dpy, xid, self._atom("_NET_WM_STATE"), XA_ATOM, 32, PropModeReplace, states, 4
        )

        desktop = (ctypes.c_ulong * 1)(0xFFFFFFFF)
        self.x11.XChangeProperty(
            self.dpy, xid, self._atom("_NET_WM_DESKTOP"), XA_CARDINAL, 32, PropModeReplace, desktop, 1
        )

        # Make window 100% click-through via XShape empty input region
        if self.xext is not None:
            self.xext.XShapeCombineRectangles(self.dpy, xid, ShapeInput, 0, 0, None, 0, ShapeSet, 0)

        self.x11.XMoveResizeWindow(self.dpy, xid, x, y, w, h)
        self.x11.XLowerWindow(self.dpy, xid)
        self.x11.XSync(self.dpy, 0)

    def lower(self, xid: int) -> None:
        if self.dpy and xid:
            self.x11.XLowerWindow(self.dpy, xid)
            self.x11.XFlush(self.dpy)


def _run_webkit_x11(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    # Essential for uncomposited X11 WMs (vxwm/dwm) with WebKitGTK >= 2.42
    os.environ.setdefault("WEBKIT_DISABLE_DMABUF_RENDERER", "1")
    if config.get("software_rendering", True):
        os.environ.setdefault("WEBKIT_DISABLE_COMPOSITING_MODE", "1")

    import gi

    gi.require_version("Gdk", "3.0")
    gi.require_version("Gtk", "3.0")
    gi.require_version("WebKit2", "4.1")
    from gi.repository import Gdk, GLib, Gtk, WebKit2

    geom = get_x11_monitor_geometry(config.get("monitor", "primary"))
    gx, gy, gw, gh = geom
    if debug:
        print(f"[linux-x11/webkit] Monitor geometry: {gx},{gy} {gw}x{gh}", file=sys.stderr)

    x11 = _X11Helper()

    # WindowType.POPUP sets X11 override_redirect=True before mapping so vxwm/dwm never manages/tiles it
    win = Gtk.Window(type=Gtk.WindowType.POPUP)
    win.set_title("Veille Wallpaper")
    win.set_decorated(False)
    win.set_skip_taskbar_hint(True)
    win.set_skip_pager_hint(True)
    win.set_accept_focus(False)
    win.set_focus_on_map(False)
    win.set_default_size(gw, gh)
    win.set_size_request(gw, gh)
    win.move(gx, gy)

    settings = WebKit2.Settings()
    settings.set_enable_javascript(True)
    settings.set_enable_html5_local_storage(True)
    settings.set_enable_webaudio(False)
    settings.set_enable_media_stream(False)
    if debug:
        settings.set_enable_write_console_messages_to_stdout(True)

    view = WebKit2.WebView()
    view.set_settings(settings)

    bg = Gdk.RGBA()
    bg.parse(str(config.get("background", "#060405")))
    view.set_background_color(bg)

    if debug:
        view.connect("load-failed", lambda _v, e, u, err: print(f"[webkit] load-failed {e} {u}: {err}", file=sys.stderr))
        view.connect("web-process-terminated", lambda _v, r: print(f"[webkit] web-process-terminated: {r}", file=sys.stderr))

    win.add(view)

    xid_holder = [0]

    def on_realize(_widget: Any) -> None:
        gdk_win = win.get_window()
        if gdk_win is not None and hasattr(gdk_win, "get_xid"):
            xid = int(gdk_win.get_xid())
            xid_holder[0] = xid
            x11.configure_wallpaper_window(xid, gx, gy, gw, gh, override_redirect=True)

    def on_map(_widget: Any) -> None:
        if xid_holder[0]:
            x11.configure_wallpaper_window(xid_holder[0], gx, gy, gw, gh, override_redirect=True)

    win.connect("realize", on_realize)
    win.connect("map", on_map)
    win.connect("destroy", Gtk.main_quit)

    # Periodic bottom-stack watchdog so wallpaper stays below newly mapped/restacked windows
    def keep_below() -> bool:
        if xid_holder[0]:
            x11.lower(xid_holder[0])
        return True

    GLib.timeout_add(750, keep_below)

    # Coalesced 60 Hz cursor bridge directly into WebKit2 + SSE server
    cursor_lock = threading.Lock()
    cursor_state: list[Any] = [None, None, 0, False]  # [nx, ny, pending_btn, dirty]

    def on_cursor(nx: float, ny: float, click_btn: int) -> None:
        with cursor_lock:
            cursor_state[0] = nx
            cursor_state[1] = ny
            if click_btn:
                cursor_state[2] = click_btn
            cursor_state[3] = True
        server.push_cursor(nx, ny, click_btn)

    def flush_cursor() -> bool:
        with cursor_lock:
            if not cursor_state[3]:
                return True
            nx, ny, btn = cursor_state[0], cursor_state[1], cursor_state[2]
            cursor_state[2] = 0
            cursor_state[3] = False
        try:
            view.run_javascript(
                f"window.__veilleCursor&&window.__veilleCursor({nx:.4f},{ny:.4f},{btn})",
                None,
                None,
            )
        except Exception:
            pass
        return True

    GLib.timeout_add(16, flush_cursor)

    tracker = X11CursorTracker(geom, on_cursor, hz=60)
    tracker.start()

    view.load_uri(f"{server.base_url}/")
    win.show_all()

    def handle_sig(*_args: Any) -> bool:
        Gtk.main_quit()
        return False

    try:
        GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGINT, handle_sig)
        GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGTERM, handle_sig)
    except Exception:
        signal.signal(signal.SIGINT, lambda *_: GLib.idle_add(Gtk.main_quit))
        signal.signal(signal.SIGTERM, lambda *_: GLib.idle_add(Gtk.main_quit))

    try:
        Gtk.main()
    finally:
        tracker.stop()
        x11.close()
    return 0


def _find_window_by_class(class_hint: str, timeout: float = 10.0) -> int | None:
    """Locate an X11 window ID matching WM_CLASS via xdotool (fallback for Chromium backend)."""
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            out = subprocess.check_output(
                ["xdotool", "search", "--class", class_hint],
                stderr=subprocess.DEVNULL,
                text=True,
            ).strip()
            if out:
                return int(out.splitlines()[-1].strip())
        except Exception:
            pass
        time.sleep(0.15)
    return None


def _run_chromium_x11(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    browser = None
    for cand in ("chromium", "chromium-browser", "google-chrome", "google-chrome-stable", "brave-browser"):
        found = shutil.which(cand)
        if found:
            browser = found
            break
    if not browser:
        raise RuntimeError("No Chromium-based browser found for chromium X11 backend.")

    geom = get_x11_monitor_geometry(config.get("monitor", "primary"))
    gx, gy, gw, gh = geom
    profile = runtime_dir() / "chromium-wallpaper-profile"
    profile.mkdir(parents=True, exist_ok=True)
    cls = f"VeilleWallpaper_{os.getpid()}"

    cmd = [
        browser,
        f"--app={server.base_url}/",
        f"--window-position={gx},{gy}",
        f"--window-size={gw},{gh}",
        "--new-window",
        "--ozone-platform=x11",
        f"--class={cls}",
        "--no-first-run",
        "--no-default-browser-check",
        f"--user-data-dir={profile}",
    ]
    if config.get("software_rendering", True):
        cmd.extend(["--disable-gpu", "--disable-gpu-compositing"])

    proc = subprocess.Popen(
        cmd,
        stdin=subprocess.DEVNULL,
        stdout=None if debug else subprocess.DEVNULL,
        stderr=None if debug else subprocess.DEVNULL,
    )

    x11 = _X11Helper()
    stop_flag = threading.Event()

    def on_sig(*_a: Any) -> None:
        stop_flag.set()

    signal.signal(signal.SIGINT, on_sig)
    signal.signal(signal.SIGTERM, on_sig)

    tracker = X11CursorTracker(geom, lambda nx, ny, b: server.push_cursor(nx, ny, b), hz=60)
    tracker.start()

    try:
        xid = _find_window_by_class(cls, timeout=10.0)
        if xid:
            # Unmap -> set override_redirect -> remap -> shape click-through -> lower
            x11.x11.XUnmapWindow(x11.dpy, xid)
            x11.x11.XSync(x11.dpy, 0)
            x11.configure_wallpaper_window(xid, gx, gy, gw, gh, override_redirect=True)
            x11.x11.XMapWindow(x11.dpy, xid)
            x11.configure_wallpaper_window(xid, gx, gy, gw, gh, override_redirect=True)
        elif debug:
            print("[linux-x11/chromium] Warning: could not find X11 window ID (install xdotool or use --backend webkit).", file=sys.stderr)

        while not stop_flag.is_set() and proc.poll() is None:
            if xid:
                x11.lower(xid)
            stop_flag.wait(0.75)
    finally:
        tracker.stop()
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
        x11.close()
    return 0


def run_x11_wallpaper(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    backend = str(config.get("backend", "auto")).lower()
    if backend == "chromium":
        return _run_chromium_x11(server, config, debug=debug)
    try:
        return _run_webkit_x11(server, config, debug=debug)
    except Exception as exc:
        if backend == "webkit":
            raise
        if debug:
            print(f"[linux-x11] WebKit2GTK unavailable ({exc}), falling back to Chromium.", file=sys.stderr)
        return _run_chromium_x11(server, config, debug=debug)
