"""Windows 10/11 live wallpaper backend using WorkerW behind desktop icons + global cursor tracking."""

from __future__ import annotations

import ctypes
import ctypes.wintypes as wt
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
from .cursor_windows import WindowsCursorTracker, get_windows_monitor_geometry

GWL_STYLE = -16
GWL_EXSTYLE = -20
WS_CHILD = 0x40000000
WS_VISIBLE = 0x10000000
WS_CAPTION = 0x00C00000
WS_THICKFRAME = 0x00040000
WS_MINIMIZEBOX = 0x00020000
WS_MAXIMIZEBOX = 0x00010000
WS_SYSMENU = 0x00080000
WS_EX_TOOLWINDOW = 0x00000080
WS_EX_NOACTIVATE = 0x08000000
SWP_NOZORDER = 0x0004
SWP_FRAMECHANGED = 0x0020
SWP_SHOWWINDOW = 0x0040
SMTO_NORMAL = 0x0000
SPI_SETDESKWALLPAPER = 0x0014
SPIF_SENDCHANGE = 0x0002


def _find_windows_browser() -> str:
    roots = [
        os.environ.get("PROGRAMFILES(X86)", ""),
        os.environ.get("PROGRAMFILES", ""),
        os.environ.get("LOCALAPPDATA", ""),
    ]
    rels = [
        r"Microsoft\Edge\Application\msedge.exe",
        r"Google\Chrome\Application\chrome.exe",
        r"BraveSoftware\Brave-Browser\Application\brave.exe",
    ]
    for rel in rels:
        for root in roots:
            if not root:
                continue
            cand = Path(root) / rel
            if cand.is_file():
                return str(cand)
    for name in ("msedge", "chrome", "brave"):
        found = shutil.which(name)
        if found:
            return found
    raise RuntimeError("Install Microsoft Edge, Google Chrome, or Brave on Windows to run Veille Wallpaper.")


def _get_workerw() -> int:
    user32 = ctypes.windll.user32
    progman = user32.FindWindowW("Progman", None)
    if not progman:
        raise RuntimeError("Could not locate Windows Progman shell window.")

    # Tell Progman to spawn the WorkerW behind desktop icons
    res = wt.DWORD()
    user32.SendMessageTimeoutW(progman, 0x052C, 0xD, 0x1, SMTO_NORMAL, 1000, ctypes.byref(res))
    user32.SendMessageTimeoutW(progman, 0x052C, 0, 0, SMTO_NORMAL, 1000, ctypes.byref(res))

    workerw_holder = [0]
    EnumWindowsProc = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)

    def enum_cb(top_hwnd: int, _lparam: int) -> bool:
        shell_view = user32.FindWindowExW(top_hwnd, 0, "SHELLDLL_DefView", None)
        if shell_view:
            worker = user32.FindWindowExW(0, top_hwnd, "WorkerW", None)
            if worker:
                workerw_holder[0] = int(worker)
                return False
        return True

    user32.EnumWindows(EnumWindowsProc(enum_cb), 0)
    return workerw_holder[0] or int(progman)


def _find_window_by_title_or_pid(target_title: str, pid: int, timeout: float = 12.0) -> int | None:
    user32 = ctypes.windll.user32
    EnumWindowsProc = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    deadline = time.time() + timeout

    while time.time() < deadline:
        found = [0]

        def cb(hwnd: int, _lp: int) -> bool:
            if not user32.IsWindowVisible(hwnd):
                return True
            win_pid = wt.DWORD()
            user32.GetWindowThreadProcessId(hwnd, ctypes.byref(win_pid))
            buf = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, buf, 256)
            title = buf.value
            if win_pid.value == pid or (target_title and target_title in title):
                found[0] = int(hwnd)
                return False
            return True

        user32.EnumWindows(EnumWindowsProc(cb), 0)
        if found[0]:
            return found[0]
        time.sleep(0.15)
    return None


def _attach_to_workerw(hwnd: int, workerw: int, x: int, y: int, w: int, h: int) -> None:
    user32 = ctypes.windll.user32
    style = user32.GetWindowLongW(hwnd, GWL_STYLE)
    style &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU)
    style |= WS_CHILD | WS_VISIBLE
    user32.SetWindowLongW(hwnd, GWL_STYLE, style)

    exstyle = user32.GetWindowLongW(hwnd, GWL_EXSTYLE)
    exstyle |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE
    user32.SetWindowLongW(hwnd, GWL_EXSTYLE, exstyle)

    user32.SetParent(hwnd, workerw)
    user32.SetWindowPos(hwnd, 0, x, y, w, h, SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW)


def _refresh_windows_wallpaper() -> None:
    try:
        ctypes.windll.user32.SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, None, SPIF_SENDCHANGE)
    except Exception:
        pass


def run_windows_wallpaper(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    browser = _find_windows_browser()
    geom = get_windows_monitor_geometry(config.get("monitor", "primary"))
    gx, gy, gw, gh = geom
    workerw = _get_workerw()

    profile = runtime_dir() / "windows-wallpaper-profile"
    profile.mkdir(parents=True, exist_ok=True)

    cmd = [
        browser,
        f"--app={server.base_url}/",
        f"--window-position={gx},{gy}",
        f"--window-size={gw},{gh}",
        "--new-window",
        "--no-first-run",
        "--no-default-browser-check",
        f"--user-data-dir={profile}",
    ]
    if config.get("software_rendering", False):
        cmd.extend(["--disable-gpu", "--disable-gpu-compositing"])

    if debug:
        print(f"[windows] WorkerW={hex(workerw)}, geom={geom}, browser={browser}", file=sys.stderr)

    proc = subprocess.Popen(
        cmd,
        stdin=subprocess.DEVNULL,
        stdout=None if debug else subprocess.DEVNULL,
        stderr=None if debug else subprocess.DEVNULL,
    )

    stop_flag = threading.Event()

    def on_sig(*_a: Any) -> None:
        stop_flag.set()

    signal.signal(signal.SIGINT, on_sig)
    signal.signal(signal.SIGTERM, on_sig)

    tracker = WindowsCursorTracker(geom, lambda nx, ny, b: server.push_cursor(nx, ny, b), hz=60)
    tracker.start()

    try:
        hwnd = _find_window_by_title_or_pid("Veille", proc.pid, timeout=12.0)
        if not hwnd:
            raise RuntimeError("Could not locate browser window to attach to Windows WorkerW.")
        _attach_to_workerw(hwnd, workerw, 0, 0, gw, gh)

        while not stop_flag.is_set() and proc.poll() is None:
            stop_flag.wait(0.5)
    finally:
        tracker.stop()
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
        _refresh_windows_wallpaper()
    return 0
