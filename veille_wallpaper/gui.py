"""Cross-platform Veille Wallpaper Studio GUI app (Linux GTK3/WebKit2 & Windows Edge/Chrome)."""

from __future__ import annotations

import http.server
import json
import os
import platform
import shutil
import socketserver
import subprocess
import sys
import threading
import webbrowser
from pathlib import Path
from typing import Any

from .config import EYE_NAMES, PRESETS, load_config, save_config
from .daemon import (
    REPO_ROOT,
    get_autostart,
    get_daemon_state,
    reload_wallpaper,
    send_trigger,
    set_autostart,
    start_wallpaper,
    stop_wallpaper,
)

WEB_DIR = Path(__file__).resolve().parent / "web"


class _ThreadingHTTPServer(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


class StudioServer:
    """Ephemeral loopback HTTP server backing the Veille Wallpaper Studio GUI."""

    def __init__(self) -> None:
        self._studio_html = (WEB_DIR / "studio.html").read_bytes()
        self._eye_html = (WEB_DIR / "eye.html").read_bytes()
        self._httpd = self._bind()
        self.port: int = self._httpd.server_address[1]
        self._thread = threading.Thread(target=self._httpd.serve_forever, daemon=True)

    def _status_payload(self) -> dict[str, Any]:
        st = get_daemon_state()
        return {
            "running": st is not None,
            "pid": st.get("pid") if st else None,
            "engine": st.get("engine") if st else None,
            "platform": st.get("platform") if st else platform.system().lower(),
            "autostart": get_autostart(),
        }

    def _bind(self) -> _ThreadingHTTPServer:
        srv = self

        class Handler(http.server.BaseHTTPRequestHandler):
            protocol_version = "HTTP/1.1"

            def log_message(self, format: str, *args: Any) -> None:  # noqa: A002
                pass

            def _send(self, body: bytes, ctype: str, status: int = 200) -> None:
                self.send_response(status)
                self.send_header("Content-Type", ctype)
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)

            def _json(self, obj: Any, status: int = 200) -> None:
                self._send(json.dumps(obj).encode("utf-8"), "application/json; charset=utf-8", status)

            def do_GET(self) -> None:
                path = self.path.split("?", 1)[0]
                if path in ("/", "/studio"):
                    self._send(srv._studio_html, "text/html; charset=utf-8")
                elif path in ("/preview", "/eye.html"):
                    self._send(srv._eye_html, "text/html; charset=utf-8")
                elif path == "/api/config":
                    self._json(load_config())
                elif path == "/api/meta":
                    self._json({"eyes": list(EYE_NAMES), "presets": PRESETS})
                elif path == "/api/status":
                    self._json(srv._status_payload())
                elif path == "/api/events":
                    # Preview iframe connects to /api/events; send initial config and stay idle
                    self.send_response(200)
                    self.send_header("Content-Type", "text/event-stream")
                    self.send_header("Cache-Control", "no-cache")
                    self.end_headers()
                    cfg = load_config()
                    cfg["fps"] = min(30, cfg.get("fps", 30))
                    try:
                        self.wfile.write(f"event: config\ndata: {json.dumps(cfg)}\n\n".encode("utf-8"))
                        self.wfile.flush()
                    except OSError:
                        pass
                else:
                    self._json({"error": "not found"}, 404)

            def do_POST(self) -> None:
                path = self.path.split("?", 1)[0]
                length = int(self.headers.get("Content-Length", "0") or 0)
                raw = self.rfile.read(min(length, 256 * 1024)) if length > 0 else b"{}"
                try:
                    payload = json.loads(raw.decode("utf-8")) if raw else {}
                except Exception:
                    self._json({"error": "invalid json"}, 400)
                    return

                if path == "/api/apply":
                    try:
                        saved = save_config(payload)
                        cur = get_daemon_state()
                        from .daemon import ensure_native_engine

                        if cur is not None and (cur.get("engine") == "native" or ensure_native_engine() is None):
                            reload_wallpaper()
                        else:
                            start_wallpaper(saved)
                        self._json({"config": saved, "status": srv._status_payload()})
                    except Exception as exc:
                        self._json({"error": str(exc)}, 500)
                elif path == "/api/stop":
                    stop_wallpaper()
                    self._json(srv._status_payload())
                elif path == "/api/trigger":
                    action = str(payload.get("action", "")).strip().lower()
                    send_trigger(action)
                    self._json({"ok": True})
                elif path == "/api/autostart":
                    enabled = bool(payload.get("enabled", False))
                    actual = set_autostart(enabled)
                    self._json({"autostart": actual})
                else:
                    self._json({"error": "not found"}, 404)

        return _ThreadingHTTPServer(("127.0.0.1", 0), Handler)

    @property
    def url(self) -> str:
        return f"http://127.0.0.1:{self.port}/"

    def start(self) -> None:
        self._thread.start()

    def stop(self) -> None:
        try:
            self._httpd.shutdown()
            self._httpd.server_close()
        except Exception:
            pass


def _open_gtk_studio(url: str) -> int:
    os.environ.setdefault("WEBKIT_DISABLE_DMABUF_RENDERER", "1")
    import gi

    gi.require_version("Gdk", "3.0")
    gi.require_version("Gtk", "3.0")
    gi.require_version("WebKit2", "4.1")
    from gi.repository import Gdk, Gtk, WebKit2

    win = Gtk.Window(title="GazeDesk")
    win.set_default_size(1180, 760)
    win.set_wmclass("GazeDesk", "GazeDesk")
    icon = REPO_ROOT / "assets" / "veille.png"
    if icon.is_file():
        win.set_icon_from_file(str(icon))

    settings = WebKit2.Settings()
    settings.set_enable_javascript(True)
    settings.set_enable_html5_local_storage(True)

    view = WebKit2.WebView()
    view.set_settings(settings)
    bg = Gdk.RGBA()
    bg.parse("#0b0a0e")
    view.set_background_color(bg)
    view.load_uri(url)

    win.add(view)
    win.connect("destroy", Gtk.main_quit)
    win.show_all()
    Gtk.main()
    return 0


def _find_app_browser() -> str | None:
    if platform.system().lower() == "windows":
        roots = [
            os.environ.get("PROGRAMFILES(X86)", ""),
            os.environ.get("PROGRAMFILES", ""),
            os.environ.get("LOCALAPPDATA", ""),
        ]
        for rel in (
            r"Microsoft\Edge\Application\msedge.exe",
            r"Google\Chrome\Application\chrome.exe",
            r"BraveSoftware\Brave-Browser\Application\brave.exe",
        ):
            for root in roots:
                if root and (Path(root) / rel).is_file():
                    return str(Path(root) / rel)
    for name in ("chromium", "chromium-browser", "google-chrome", "microsoft-edge", "brave-browser"):
        found = shutil.which(name)
        if found:
            return found
    return None


def run_studio_gui() -> int:
    srv = StudioServer()
    srv.start()
    try:
        if platform.system().lower() == "linux":
            try:
                return _open_gtk_studio(srv.url)
            except Exception:
                pass

        browser = _find_app_browser()
        if browser:
            from .config import runtime_dir

            prof = runtime_dir() / "studio-gui-profile"
            prof.mkdir(parents=True, exist_ok=True)
            cmd = [
                browser,
                f"--app={srv.url}",
                "--window-size=1120,740",
                "--new-window",
                "--no-first-run",
                "--no-default-browser-check",
                f"--user-data-dir={prof}",
            ]
            if platform.system().lower() == "linux":
                cmd.extend(["--disable-gpu", "--disable-gpu-compositing"])
            subprocess.call(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            return 0

        print("Opening Veille Wallpaper Studio in browser:", srv.url)
        webbrowser.open(srv.url)
        print("Close this window or press Ctrl+C when finished customizing.")
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            pass
        return 0
    finally:
        srv.stop()
