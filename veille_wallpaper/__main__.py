"""Entrypoint for Veille Live Wallpaper (opens Studio GUI by default; CLI commands also supported)."""

from __future__ import annotations

import argparse
import json
import os
import sys
from typing import Any

from . import __version__
from .config import EYE_NAMES, PRESETS, config_path, deep_merge, load_config, save_config, state_path
from .daemon import get_daemon_state, reload_wallpaper, send_trigger, set_autostart, start_wallpaper, stop_wallpaper
from .gui import run_studio_gui
from .platform import detect_platform, run_wallpaper
from .server import WallpaperServer


def _cmd_gui(_args: argparse.Namespace) -> int:
    return run_studio_gui()


def _cmd_start(args: argparse.Namespace) -> int:
    cfg = load_config()
    if args.preset:
        cfg = deep_merge(cfg, PRESETS[args.preset])
    if args.eye:
        cfg["eye"] = args.eye
    if args.backend:
        cfg["backend"] = args.backend
    if args.monitor:
        cfg["monitor"] = args.monitor
    if args.fps:
        cfg["fps"] = args.fps
    if args.software is not None:
        cfg["software_rendering"] = args.software

    st = start_wallpaper(cfg, debug=args.debug)
    print(f"Veille wallpaper active (PID {st['pid']}, engine={st.get('engine')}, eye={cfg['eye']}).")
    return 0


def _cmd_stop(_args: argparse.Namespace) -> int:
    if stop_wallpaper():
        print("Stopped Veille wallpaper.")
    else:
        print("Veille wallpaper is not running.")
    return 0


def _cmd_status(_args: argparse.Namespace) -> int:
    st = get_daemon_state()
    cfg = load_config()
    if st:
        print(f"Status:  RUNNING (PID {st['pid']}, engine={st.get('engine')}, platform={st.get('platform')})")
    else:
        print("Status:  STOPPED")
    print(f"Config:  {config_path()}")
    print(f"Eye:     {cfg['eye']} (zoom={cfg['zoom']}, fps={cfg['fps']}, track_mouse={cfg['track_mouse']})")
    return 0


def _parse_value(raw: str) -> Any:
    low = raw.lower()
    if low in ("true", "on", "yes"):
        return True
    if low in ("false", "off", "no"):
        return False
    try:
        return int(raw)
    except ValueError:
        pass
    try:
        return float(raw)
    except ValueError:
        pass
    return raw


def _cmd_set(args: argparse.Namespace) -> int:
    patch: dict[str, Any] = {}
    for item in args.pairs:
        if "=" not in item:
            print(f"Expected key=value, got: {item}", file=sys.stderr)
            return 1
        key, val_str = item.split("=", 1)
        val = _parse_value(val_str)
        cursor = patch
        parts = key.split(".")
        for p in parts[:-1]:
            cursor = cursor.setdefault(p, {})
        cursor[parts[-1]] = val

    save_config(deep_merge(load_config(), patch))
    if get_daemon_state():
        reload_wallpaper()
        print("Updated live wallpaper:", json.dumps(patch))
    else:
        print("Saved config:", config_path())
    return 0


def _cmd_preset(args: argparse.Namespace) -> int:
    if not args.name or args.name == "list":
        print("Available presets:")
        for name, preset in PRESETS.items():
            print(f"  {name:18s} (eye={preset.get('eye')})")
        return 0
    if args.name not in PRESETS:
        print(f"Unknown preset '{args.name}'.", file=sys.stderr)
        return 1
    save_config(deep_merge(load_config(), PRESETS[args.name]))
    if get_daemon_state():
        reload_wallpaper()
        print(f"Applied preset '{args.name}' live.")
    else:
        print(f"Saved preset '{args.name}'.")
    return 0


def _cmd_trigger(args: argparse.Namespace) -> int:
    if not send_trigger(args.action):
        print("Veille wallpaper is not running.", file=sys.stderr)
        return 1
    print(f"Triggered '{args.action}'.")
    return 0


def _cmd_run_fallback(args: argparse.Namespace) -> int:
    cfg = load_config()
    server = WallpaperServer(config=cfg)
    server.start()
    sp = state_path()
    sp.write_text(
        json.dumps(
            {
                "pid": os.getpid(),
                "port": server.port,
                "engine": "fallback",
                "platform": detect_platform(),
                "eye": cfg["eye"],
                "config_path": str(config_path()),
            },
            indent=2,
        ),
        encoding="utf-8",
    )
    try:
        return run_wallpaper(server, cfg, debug=args.debug)
    finally:
        server.stop()
        sp.unlink(missing_ok=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="veille-wallpaper",
        description="Veille Live Wallpaper Studio & Engine (Linux & Windows). Run without args to open the GUI.",
    )
    parser.add_argument("--version", action="version", version=f"%(prog)s {__version__}")
    sub = parser.add_subparsers(dest="command")

    p_gui = sub.add_parser("gui", aliases=["studio", "customize"], help="Open the graphical Veille Wallpaper Studio app.")
    p_gui.set_defaults(func=_cmd_gui)

    p_start = sub.add_parser("start", help="Start the live wallpaper in the background.")
    p_start.add_argument("--eye", choices=EYE_NAMES)
    p_start.add_argument("--preset", choices=sorted(PRESETS.keys()))
    p_start.add_argument("--backend", choices=("auto", "native", "webkit", "chromium", "windows"))
    p_start.add_argument("--monitor")
    p_start.add_argument("--fps", type=int)
    grp = p_start.add_mutually_exclusive_group()
    grp.add_argument("--software", dest="software", action="store_const", const=True, default=None)
    grp.add_argument("--gpu", dest="software", action="store_const", const=False, default=None)
    p_start.add_argument("--debug", action="store_true")
    p_start.set_defaults(func=_cmd_start)

    p_stop = sub.add_parser("stop", help="Stop the running wallpaper.")
    p_stop.set_defaults(func=_cmd_stop)

    p_status = sub.add_parser("status", help="Show wallpaper status.")
    p_status.set_defaults(func=_cmd_status)

    p_set = sub.add_parser("set", help="Set config values live.")
    p_set.add_argument("pairs", nargs="+", metavar="KEY=VALUE")
    p_set.set_defaults(func=_cmd_set)

    p_preset = sub.add_parser("preset", help="Apply or list presets.")
    p_preset.add_argument("name", nargs="?", default="list")
    p_preset.set_defaults(func=_cmd_preset)

    p_trig = sub.add_parser("trigger", help="Trigger a one-shot effect live.")
    p_trig.add_argument("action", choices=("blink", "dilate", "tear", "ripple", "comet", "beam", "twist", "cloudy"))
    p_trig.set_defaults(func=_cmd_trigger)

    p_auto = sub.add_parser("autostart", help="Enable or disable autostart on login.")
    p_auto.add_argument("state", choices=("on", "off"))
    p_auto.set_defaults(func=lambda a: (print("Autostart:", set_autostart(a.state == "on")), 0)[1])

    p_fb = sub.add_parser("_run_fallback")
    p_fb.add_argument("--debug", action="store_true")
    p_fb.set_defaults(func=_cmd_run_fallback)

    args = parser.parse_args(argv)
    if not args.command:
        # Default action: open the graphical Studio app (zero typing needed!)
        return run_studio_gui()
    return int(args.func(args))


if __name__ == "__main__":
    raise SystemExit(main())
