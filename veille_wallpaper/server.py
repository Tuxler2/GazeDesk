"""Local loopback HTTP + Server-Sent Events (SSE) control server for Veille Wallpaper."""

from __future__ import annotations

import http.server
import json
import queue
import socketserver
import threading
from pathlib import Path
from typing import Any, Callable

from .config import EYE_NAMES, PRESETS, deep_merge, load_config, save_config

WEB_DIR = Path(__file__).resolve().parent / "web"


class EventBroker:
    """Thread-safe pub/sub broker for SSE clients + in-process callbacks."""

    def __init__(self) -> None:
        self._lock = threading.Lock()
        self._clients: list[queue.Queue[str]] = []
        self._callbacks: list[Callable[[str, dict[str, Any]], None]] = []

    def add_callback(self, cb: Callable[[str, dict[str, Any]], None]) -> None:
        with self._lock:
            self._callbacks.append(cb)

    def subscribe(self) -> queue.Queue[str]:
        q: queue.Queue[str] = queue.Queue(maxsize=64)
        with self._lock:
            self._clients.append(q)
        return q

    def unsubscribe(self, q: queue.Queue[str]) -> None:
        with self._lock:
            if q in self._clients:
                self._clients.remove(q)

    def publish(self, event: str, payload: dict[str, Any]) -> None:
        msg = f"event: {event}\ndata: {json.dumps(payload, separators=(',', ':'))}\n\n"
        with self._lock:
            clients = list(self._clients)
            callbacks = list(self._callbacks)
        for q in clients:
            try:
                q.put_nowait(msg)
            except queue.Full:
                # Drop oldest cursor packet if client lags behind
                if event == "cursor":
                    try:
                        q.get_nowait()
                        q.put_nowait(msg)
                    except queue.Empty:
                        pass
        for cb in callbacks:
            try:
                cb(event, payload)
            except Exception:
                pass


class _ThreadingHTTPServer(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


class WallpaperServer:
    """Serves eye.html, customize.html, REST config API, and live SSE stream on 127.0.0.1."""

    def __init__(self, config: dict[str, Any] | None = None, port: int | None = None) -> None:
        self.config: dict[str, Any] = config if config is not None else load_config()
        self.broker = EventBroker()
        self._lock = threading.Lock()
        self._eye_html = (WEB_DIR / "eye.html").read_bytes()
        self._customize_html = (WEB_DIR / "customize.html").read_bytes()

        requested_port = port if port is not None else int(self.config.get("server_port", 17654))
        self._httpd = self._bind(requested_port)
        self.port: int = self._httpd.server_address[1]
        self._thread = threading.Thread(target=self._httpd.serve_forever, daemon=True)

    def _bind(self, preferred_port: int) -> _ThreadingHTTPServer:
        server_ref = self

        class Handler(http.server.BaseHTTPRequestHandler):
            protocol_version = "HTTP/1.1"

            def log_message(self, format: str, *args: Any) -> None:  # noqa: A002
                pass

            def _send_bytes(self, body: bytes, content_type: str, status: int = 200) -> None:
                self.send_response(status)
                self.send_header("Content-Type", content_type)
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)

            def _send_json(self, obj: Any, status: int = 200) -> None:
                self._send_bytes(json.dumps(obj).encode("utf-8"), "application/json; charset=utf-8", status)

            def do_GET(self) -> None:
                path = self.path.split("?", 1)[0]
                if path in ("/", "/eye", "/eye.html"):
                    self._send_bytes(server_ref._eye_html, "text/html; charset=utf-8")
                elif path in ("/customize", "/customize.html"):
                    self._send_bytes(server_ref._customize_html, "text/html; charset=utf-8")
                elif path == "/api/config":
                    with server_ref._lock:
                        cfg = dict(server_ref.config)
                    self._send_json(cfg)
                elif path == "/api/meta":
                    self._send_json({
                        "eyes": list(EYE_NAMES),
                        "presets": PRESETS,
                    })
                elif path == "/api/events":
                    self.send_response(200)
                    self.send_header("Content-Type", "text/event-stream")
                    self.send_header("Cache-Control", "no-cache")
                    self.send_header("Connection", "keep-alive")
                    self.end_headers()
                    q = server_ref.broker.subscribe()
                    try:
                        with server_ref._lock:
                            init_msg = f"event: config\ndata: {json.dumps(server_ref.config, separators=(',', ':'))}\n\n"
                        self.wfile.write(init_msg.encode("utf-8"))
                        self.wfile.flush()
                        while True:
                            try:
                                msg = q.get(timeout=15.0)
                                self.wfile.write(msg.encode("utf-8"))
                                self.wfile.flush()
                            except queue.Empty:
                                self.wfile.write(b": keepalive\n\n")
                                self.wfile.flush()
                    except (BrokenPipeError, ConnectionResetError, OSError):
                        pass
                    finally:
                        server_ref.broker.unsubscribe(q)
                else:
                    self._send_json({"error": "not found"}, 404)

            def do_POST(self) -> None:
                path = self.path.split("?", 1)[0]
                length = int(self.headers.get("Content-Length", "0") or 0)
                raw = self.rfile.read(min(length, 256 * 1024)) if length > 0 else b"{}"
                try:
                    payload = json.loads(raw.decode("utf-8"))
                except Exception:
                    self._send_json({"error": "invalid json"}, 400)
                    return

                if path == "/api/config":
                    updated = server_ref.update_config(payload)
                    self._send_json(updated)
                elif path == "/api/preset":
                    name = str(payload.get("name", "")).strip()
                    if name not in PRESETS:
                        self._send_json({"error": f"unknown preset: {name}"}, 400)
                        return
                    updated = server_ref.update_config(PRESETS[name])
                    self._send_json(updated)
                elif path == "/api/trigger":
                    action = str(payload.get("action", "")).strip().lower()
                    server_ref.trigger(action)
                    self._send_json({"ok": True, "action": action})
                else:
                    self._send_json({"error": "not found"}, 404)

        try:
            return _ThreadingHTTPServer(("127.0.0.1", preferred_port), Handler)
        except OSError:
            return _ThreadingHTTPServer(("127.0.0.1", 0), Handler)

    @property
    def base_url(self) -> str:
        return f"http://127.0.0.1:{self.port}"

    def start(self) -> None:
        self._thread.start()

    def stop(self) -> None:
        try:
            self._httpd.shutdown()
            self._httpd.server_close()
        except Exception:
            pass

    def update_config(self, patch: dict[str, Any]) -> dict[str, Any]:
        with self._lock:
            merged = deep_merge(self.config, patch)
            self.config = save_config(merged)
            cfg = dict(self.config)
        self.broker.publish("config", cfg)
        return cfg

    def push_cursor(self, nx: float, ny: float, click_button: int = 0) -> None:
        payload: dict[str, Any] = {"x": round(nx, 4), "y": round(ny, 4)}
        if click_button:
            payload["b"] = click_button
        self.broker.publish("cursor", payload)

    def trigger(self, action: str) -> None:
        self.broker.publish("trigger", {"action": action})
