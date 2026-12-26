"""Linux Wayland live wallpaper backend using GTK3 + GtkLayerShell + WebKit2GTK."""

from __future__ import annotations

import os
import signal
import sys
from typing import Any

from ..server import WallpaperServer


def run_wayland_wallpaper(server: WallpaperServer, config: dict[str, Any], debug: bool = False) -> int:
    if config.get("software_rendering", True):
        os.environ.setdefault("WEBKIT_DISABLE_DMABUF_RENDERER", "1")

    import gi

    gi.require_version("Gdk", "3.0")
    gi.require_version("Gtk", "3.0")
    gi.require_version("WebKit2", "4.1")
    try:
        gi.require_version("GtkLayerShell", "0.1")
        from gi.repository import GtkLayerShell
    except (ImportError, ValueError) as exc:
        raise RuntimeError(
            "Wayland wallpaper mode requires gtk-layer-shell (gir1.2-gtklayershell / gtk-layer-shell). "
            "On XWayland sessions, set DISPLAY and use --backend webkit."
        ) from exc

    from gi.repository import Gdk, GLib, Gtk, WebKit2

    win = Gtk.Window()
    GtkLayerShell.init_for_window(win)
    GtkLayerShell.set_layer(win, GtkLayerShell.Layer.BACKGROUND)
    GtkLayerShell.set_exclusive_zone(win, -1)
    GtkLayerShell.set_keyboard_mode(win, GtkLayerShell.KeyboardMode.NONE)
    for edge in (
        GtkLayerShell.Edge.TOP,
        GtkLayerShell.Edge.BOTTOM,
        GtkLayerShell.Edge.LEFT,
        GtkLayerShell.Edge.RIGHT,
    ):
        GtkLayerShell.set_anchor(win, edge, True)

    settings = WebKit2.Settings()
    settings.set_enable_javascript(True)
    settings.set_enable_html5_local_storage(True)
    if debug:
        settings.set_enable_write_console_messages_to_stdout(True)

    view = WebKit2.WebView()
    view.set_settings(settings)

    bg = Gdk.RGBA()
    bg.parse(str(config.get("background", "#060405")))
    view.set_background_color(bg)

    win.add(view)
    win.connect("destroy", Gtk.main_quit)
    view.load_uri(f"{server.base_url}/")
    win.show_all()

    def handle_sig(*_a: Any) -> bool:
        Gtk.main_quit()
        return False

    try:
        GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGINT, handle_sig)
        GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGTERM, handle_sig)
    except Exception:
        pass

    Gtk.main()
    return 0
