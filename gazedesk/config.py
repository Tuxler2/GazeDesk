"""Cross-platform configuration management and presets for GazeDesk."""

from __future__ import annotations

import copy
import json
import os
import platform
from pathlib import Path
from typing import Any

EYE_NAMES: tuple[str, ...] = (
    "carmine",
    "tawny",
    "prism",
    "hazel",
    "verdigris",
    "vesper",
    "cinder",
    "nacre",
    "glacier",
    "solstice",
    "cat",
)

EYE_INDEX: dict[str, int] = {name: i for i, name in enumerate(EYE_NAMES)}

CAT_STYLES: tuple[str, ...] = (
    "tabby",
    "lynx",
    "siamese",
    "kawaii",
    "cyber",
    "panther",
    "classic_tabby",
    "classic_lynx",
    "classic_siamese",
    "classic_kawaii",
    "classic_cyber",
    "classic_panther",
)

VALID_BG_BLENDS: tuple[str, ...] = ("overlay", "screen")

VALID_CLICK_ACTIONS: tuple[str, ...] = (
    "none",
    "purr",
    "vibe",
    "blink",
    "dilate",
    "ripple",
    "tear",
    "comet",
    "beam",
    "twist",
)

VALID_RIGHT_CLICK_ACTIONS: tuple[str, ...] = (
    "none",
    "purr",
    "cloudy",
    "blink",
    "dilate",
    "ripple",
    "tear",
)

DEFAULT_CONFIG: dict[str, Any] = {
    "mode": "cat",
    "cat_style": "tabby",
    "eye": "cat",
    "background": "#06070b",
    "bg_image_enabled": False,
    "bg_image_blend": "overlay",
    "bg_image_dim": 0.35,
    "bg_image_adapt": True,
    "bg_image_rev": 0,
    "music_reactive": True,
    "music_sensitivity": 1.25,
    "music_glow": True,
    "idle_life": True,
    "zoom": 1.0,
    "offset_x": 0.0,
    "offset_y": 0.0,
    "opacity": 1.0,
    "brightness": 1.0,
    "contrast": 1.0,
    "saturate": 1.0,
    "hue_rotate": 0,
    "track_mouse": True,
    "gaze_sensitivity": 1.0,
    "invert_x": False,
    "invert_y": False,
    "click_action": "purr",
    "right_click_action": "none",
    "fps": 60,
    "pause_when_fullscreen": True,
    "monitor": "primary",
    "backend": "auto",
    "software_rendering": True,
    "server_port": 17654,
    "effects": {
        "lamp": False,
        "night": False,
        "heartbeat": False,
        "orbit": False,
        "etch": False,
        "squint": False,
        "halo": False,
        "cloudy": False,
        "sleep": False,
    },
    "auto_events": {
        "tear_sec": 0,
        "ripple_sec": 0,
        "comet_sec": 0,
        "beam_sec": 0,
        "twist_sec": 0,
    },
    "custom_palette": {
        "enabled": False,
        "lid_light": "#f2d09c",
        "lid_dark": "#a85a23",
        "iris_light": "#ffed92",
        "iris_dark": "#c27016",
        "sclera_light": "#dec483",
        "sclera_dark": "#8b4c2d",
    },
}

PRESETS: dict[str, dict[str, Any]] = {
    "carmine-classic": {
        "mode": "eye",
        "eye": "carmine",
        "background": "#060405",
        "zoom": 1.0,
        "brightness": 1.0,
        "contrast": 1.0,
        "saturate": 1.0,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"lamp": False, "night": False, "heartbeat": False, "orbit": False, "etch": False, "squint": False, "halo": False, "cloudy": False, "sleep": False},
    },
    "tawny-engraved": {
        "mode": "eye",
        "eye": "tawny",
        "background": "#080604",
        "zoom": 1.05,
        "brightness": 1.05,
        "contrast": 1.1,
        "saturate": 1.1,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"lamp": True, "etch": True, "halo": False, "orbit": False, "heartbeat": False, "night": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "prism-glass": {
        "mode": "eye",
        "eye": "prism",
        "background": "#04070c",
        "zoom": 1.0,
        "brightness": 1.05,
        "contrast": 1.08,
        "saturate": 1.15,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"orbit": True, "halo": True, "lamp": False, "night": False, "heartbeat": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "vesper-mystic": {
        "mode": "eye",
        "eye": "vesper",
        "background": "#07040b",
        "zoom": 1.0,
        "brightness": 1.05,
        "contrast": 1.05,
        "saturate": 1.2,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "heartbeat": True, "orbit": True, "lamp": False, "night": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cinder-ember": {
        "mode": "eye",
        "eye": "cinder",
        "background": "#0a0403",
        "zoom": 1.08,
        "brightness": 1.08,
        "contrast": 1.12,
        "saturate": 1.2,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"lamp": True, "heartbeat": True, "halo": False, "orbit": False, "etch": False, "night": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "glacier-frost": {
        "mode": "eye",
        "eye": "glacier",
        "background": "#03070b",
        "zoom": 1.0,
        "brightness": 1.0,
        "contrast": 1.05,
        "saturate": 1.1,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"orbit": True, "lamp": True, "halo": True, "night": False, "heartbeat": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "minimal-dim": {
        "mode": "eye",
        "eye": "carmine",
        "background": "#040405",
        "zoom": 0.72,
        "opacity": 0.55,
        "brightness": 0.85,
        "contrast": 1.0,
        "saturate": 0.85,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"lamp": False, "night": False, "heartbeat": False, "orbit": False, "etch": False, "squint": False, "halo": False, "cloudy": False, "sleep": False},
    },
    "cyberpunk-cyan": {
        "mode": "eye",
        "eye": "prism",
        "background": "#02060a",
        "zoom": 1.0,
        "brightness": 1.1,
        "contrast": 1.18,
        "saturate": 1.35,
        "hue_rotate": 0,
        "custom_palette": {
            "enabled": True,
            "lid_light": "#a8f0ff",
            "lid_dark": "#1d5c78",
            "iris_light": "#6ef9ff",
            "iris_dark": "#0088cc",
            "sclera_light": "#d4e8ff",
            "sclera_dark": "#2d3561",
        },
        "effects": {"halo": True, "orbit": True, "heartbeat": False, "lamp": True, "night": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "blood-moon": {
        "mode": "eye",
        "eye": "solstice",
        "background": "#070203",
        "zoom": 1.1,
        "brightness": 1.05,
        "contrast": 1.15,
        "saturate": 1.25,
        "hue_rotate": 0,
        "custom_palette": {
            "enabled": True,
            "lid_light": "#e0a0a0",
            "lid_dark": "#521418",
            "iris_light": "#ff4040",
            "iris_dark": "#7a0810",
            "sclera_light": "#d8c0c0",
            "sclera_dark": "#441c20",
        },
        "effects": {"halo": True, "heartbeat": True, "lamp": False, "orbit": False, "etch": False, "night": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-prowl": {
        "mode": "cat",
        "cat_style": "tabby",
        "eye": "cat",
        "background": "#050704",
        "zoom": 1.0,
        "brightness": 1.12,
        "contrast": 1.12,
        "saturate": 1.2,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "lamp": True, "night": False, "heartbeat": False, "orbit": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-wild-lynx": {
        "mode": "cat",
        "cat_style": "lynx",
        "eye": "tawny",
        "background": "#080603",
        "zoom": 1.0,
        "brightness": 1.1,
        "contrast": 1.15,
        "saturate": 1.18,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": False, "lamp": True, "night": False, "heartbeat": False, "orbit": False, "etch": True, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-royal-siamese": {
        "mode": "cat",
        "cat_style": "siamese",
        "eye": "glacier",
        "background": "#04060a",
        "zoom": 1.0,
        "brightness": 1.12,
        "contrast": 1.14,
        "saturate": 1.25,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "lamp": True, "night": False, "heartbeat": False, "orbit": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-fluffy-kitten": {
        "mode": "cat",
        "cat_style": "kawaii",
        "eye": "nacre",
        "background": "#080509",
        "zoom": 1.0,
        "brightness": 1.15,
        "contrast": 1.08,
        "saturate": 1.2,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "lamp": True, "night": False, "heartbeat": True, "orbit": True, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-cyber-mecha": {
        "mode": "cat",
        "cat_style": "cyber",
        "eye": "prism",
        "background": "#02060c",
        "zoom": 1.0,
        "brightness": 1.15,
        "contrast": 1.18,
        "saturate": 1.35,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "lamp": True, "night": False, "heartbeat": False, "orbit": True, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
    "cat-shadow-panther": {
        "mode": "cat",
        "cat_style": "panther",
        "eye": "cinder",
        "background": "#060303",
        "zoom": 1.02,
        "brightness": 1.1,
        "contrast": 1.22,
        "saturate": 1.25,
        "hue_rotate": 0,
        "custom_palette": {"enabled": False},
        "effects": {"halo": True, "lamp": False, "night": True, "heartbeat": True, "orbit": False, "etch": False, "squint": False, "cloudy": False, "sleep": False},
    },
}


def config_dir() -> Path:
    system = platform.system().lower()
    if system == "windows":
        base = os.environ.get("APPDATA") or str(Path.home() / "AppData" / "Roaming")
        path = Path(base) / "gazedesk"
    else:
        base = os.environ.get("XDG_CONFIG_HOME") or str(Path.home() / ".config")
        path = Path(base) / "gazedesk"
    path.mkdir(parents=True, exist_ok=True)
    return path


def runtime_dir() -> Path:
    system = platform.system().lower()
    if system == "windows":
        base = os.environ.get("LOCALAPPDATA") or str(Path.home() / "AppData" / "Local")
        path = Path(base) / "gazedesk"
    else:
        base = os.environ.get("XDG_RUNTIME_DIR") or os.environ.get("XDG_STATE_HOME") or str(Path.home() / ".local" / "state")
        path = Path(base) / "gazedesk"
    path.mkdir(parents=True, exist_ok=True)
    return path


def config_path() -> Path:
    return config_dir() / "config.json"


def state_path() -> Path:
    return runtime_dir() / "daemon.json"


def deep_merge(base: dict[str, Any], patch: dict[str, Any]) -> dict[str, Any]:
    out = copy.deepcopy(base)
    for key, value in patch.items():
        if isinstance(value, dict) and isinstance(out.get(key), dict):
            out[key] = deep_merge(out[key], value)
        else:
            out[key] = copy.deepcopy(value)
    return out


def _clamp(val: Any, lo: float, hi: float, default: float) -> float:
    try:
        v = float(val)
    except (TypeError, ValueError):
        return default
    return max(lo, min(hi, v))


def _hex_color(val: Any, default: str) -> str:
    if isinstance(val, str):
        s = val.strip()
        if len(s) == 7 and s.startswith("#"):
            try:
                int(s[1:], 16)
                return s.lower()
            except ValueError:
                pass
    return default


def sanitize_config(raw: dict[str, Any]) -> dict[str, Any]:
    cfg = deep_merge(DEFAULT_CONFIG, raw if isinstance(raw, dict) else {})

    mode = str(cfg.get("mode", "eye")).strip().lower()
    if mode not in ("eye", "cat"):
        mode = "eye"
    cfg["mode"] = mode

    cs = str(cfg.get("cat_style", "tabby")).strip().lower()
    if cs not in CAT_STYLES:
        cs = "tabby"
    cfg["cat_style"] = cs

    eye = str(cfg.get("eye", "carmine")).strip().lower()
    if eye.isdigit() and 0 <= int(eye) < len(EYE_NAMES):
        eye = EYE_NAMES[int(eye)]
    if eye not in EYE_INDEX:
        eye = "carmine"
    cfg["eye"] = eye

    cfg["background"] = _hex_color(cfg.get("background"), "#060405")
    cfg["bg_image_enabled"] = bool(cfg.get("bg_image_enabled", False))
    blend = str(cfg.get("bg_image_blend", "overlay")).strip().lower()
    cfg["bg_image_blend"] = blend if blend in VALID_BG_BLENDS else "overlay"
    cfg["bg_image_dim"] = round(_clamp(cfg.get("bg_image_dim"), 0.0, 0.85, 0.35), 3)
    cfg["bg_image_adapt"] = bool(cfg.get("bg_image_adapt", True))
    cfg["bg_image_rev"] = int(round(_clamp(cfg.get("bg_image_rev"), 0, 999999999, 0)))
    cfg["zoom"] = round(_clamp(cfg.get("zoom"), 0.25, 2.5, 1.0), 3)
    cfg["offset_x"] = round(_clamp(cfg.get("offset_x"), -50.0, 50.0, 0.0), 2)
    cfg["offset_y"] = round(_clamp(cfg.get("offset_y"), -50.0, 50.0, 0.0), 2)
    cfg["opacity"] = round(_clamp(cfg.get("opacity"), 0.1, 1.0, 1.0), 3)
    cfg["brightness"] = round(_clamp(cfg.get("brightness"), 0.2, 2.0, 1.0), 3)
    cfg["contrast"] = round(_clamp(cfg.get("contrast"), 0.5, 2.5, 1.0), 3)
    cfg["saturate"] = round(_clamp(cfg.get("saturate"), 0.0, 2.5, 1.0), 3)
    cfg["hue_rotate"] = int(round(_clamp(cfg.get("hue_rotate"), -180, 180, 0)))

    cfg["track_mouse"] = bool(cfg.get("track_mouse", True))
    cfg["gaze_sensitivity"] = round(_clamp(cfg.get("gaze_sensitivity"), 0.2, 2.5, 1.0), 3)
    cfg["invert_x"] = bool(cfg.get("invert_x", False))
    cfg["invert_y"] = bool(cfg.get("invert_y", False))

    ca = str(cfg.get("click_action", "blink")).lower()
    cfg["click_action"] = ca if ca in VALID_CLICK_ACTIONS else "blink"
    rca = str(cfg.get("right_click_action", "none")).lower()
    cfg["right_click_action"] = rca if rca in VALID_RIGHT_CLICK_ACTIONS else "none"

    cfg["fps"] = int(round(_clamp(cfg.get("fps"), 10, 60, 30)))
    cfg["pause_when_fullscreen"] = bool(cfg.get("pause_when_fullscreen", True))
    cfg["software_rendering"] = bool(cfg.get("software_rendering", True))
    cfg["server_port"] = int(round(_clamp(cfg.get("server_port"), 1024, 65535, 17654)))

    backend = str(cfg.get("backend", "auto")).lower()
    cfg["backend"] = backend if backend in ("auto", "webkit", "chromium", "windows") else "auto"

    for k in DEFAULT_CONFIG["effects"]:
        cfg["effects"][k] = bool(cfg["effects"].get(k, False))

    for k in DEFAULT_CONFIG["auto_events"]:
        cfg["auto_events"][k] = int(round(_clamp(cfg["auto_events"].get(k), 0, 3600, 0)))

    cp = cfg["custom_palette"]
    cp["enabled"] = bool(cp.get("enabled", False))
    for k, default_hex in DEFAULT_CONFIG["custom_palette"].items():
        if k != "enabled":
            cp[k] = _hex_color(cp.get(k), default_hex)

    return cfg


def load_config(path: Path | None = None) -> dict[str, Any]:
    target = path or config_path()
    if not target.is_file():
        cfg = sanitize_config(DEFAULT_CONFIG)
        save_config(cfg, target)
        return cfg
    try:
        data = json.loads(target.read_text(encoding="utf-8"))
    except Exception:
        data = {}
    return sanitize_config(data)


def save_config(cfg: dict[str, Any], path: Path | None = None) -> dict[str, Any]:
    target = path or config_path()
    target.parent.mkdir(parents=True, exist_ok=True)
    clean = sanitize_config(cfg)
    tmp = target.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(clean, indent=2) + "\n", encoding="utf-8")
    os.replace(tmp, target)
    return clean
