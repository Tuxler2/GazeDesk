#!/usr/bin/env python3
"""Generate native C headers (glyphs/skin + embedded Studio/Eye web assets) and Windows .ico/.rc."""

import base64
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from gazedesk.config import CAT_STYLES, DEFAULT_CONFIG, EYE_NAMES, PRESETS  # noqa: E402

WEB_DIR = ROOT / "gazedesk" / "web"
EYE_HTML = WEB_DIR / "eye.html"
STUDIO_HTML = WEB_DIR / "studio.html"
PNG_ICON = ROOT / "assets" / "gazedesk.png"
ICO_ICON = ROOT / "assets" / "gazedesk.ico"
OUT_ASSETS_H = Path(__file__).resolve().parent / "gazedesk_assets.h"
OUT_WEB_H = Path(__file__).resolve().parent / "gazedesk_web_assets.h"
OUT_WIN_RC = Path(__file__).resolve().parent / "gazedesk_win.rc"

CHARS = " .,:;-+=ilxvZaA#@MW"
GW, GH = 6, 7


def extract_skin() -> bytes:
    src = EYE_HTML.read_text(encoding="utf-8")
    m = re.search(r'const skin=Uint8Array\.from\(atob\([\'"]([A-Za-z0-9+/=]+)[\'"]\)', src)
    if not m:
        raise RuntimeError("Could not find skin base64 in eye.html")
    return base64.b64decode(m.group(1))


def render_glyph_masks() -> list[list[int]]:
    import cairo

    masks: list[list[int]] = []
    for ch in CHARS:
        surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, GW, GH)
        ctx = cairo.Context(surf)
        ctx.set_operator(cairo.OPERATOR_CLEAR)
        ctx.paint()
        ctx.set_operator(cairo.OPERATOR_OVER)
        ctx.select_font_face("monospace", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
        ctx.set_font_size(8.0)
        ext = ctx.text_extents(ch)
        x = (GW - ext.width) / 2.0 - ext.x_bearing
        y = 6.0
        ctx.set_source_rgba(1.0, 1.0, 1.0, 1.0)
        ctx.move_to(x, y)
        ctx.show_text(ch)
        surf.flush()
        buf = bytes(surf.get_data())
        alpha = [buf[i * 4 + 3] for i in range(GW * GH)]
        masks.append(alpha)
    return masks


def _format_c_array(name: str, data: bytes) -> list[str]:
    lines = [f"static const unsigned char {name}[] = {{"]
    for i in range(0, len(data), 24):
        chunk = ",".join(str(b) for b in data[i : i + 24])
        lines.append(f"    {chunk},")
    lines.append("    0")
    lines.append("};")
    lines.append(f"static const size_t {name}_LEN = {len(data)}u;")
    lines.append("")
    return lines


def generate_engine_assets() -> None:
    skin = extract_skin()
    masks = render_glyph_masks()
    lines = [
        "#ifndef GAZEDESK_ASSETS_H",
        "#define GAZEDESK_ASSETS_H",
        "#include <stdint.h>",
        "",
        f"#define VE_NUM_CHARS {len(CHARS)}",
        f"#define VE_GW {GW}",
        f"#define VE_GH {GH}",
        f"#define VE_SKIN_LEN {len(skin)}",
        "",
        "static const uint8_t VE_CHAR_MASKS[VE_NUM_CHARS][VE_GW * VE_GH] = {",
    ]
    for idx, m in enumerate(masks):
        vals = ",".join(str(v) for v in m)
        lines.append(f"    /* {repr(CHARS[idx])} */ {{ {vals} }},")
    lines.append("};")
    lines.append("")
    lines.append("static const uint8_t VE_SKIN[VE_SKIN_LEN] = {")
    for i in range(0, len(skin), 24):
        chunk = ",".join(str(b) for b in skin[i : i + 24])
        lines.append(f"    {chunk},")
    lines.append("};")
    lines.append("")
    lines.append("#endif /* GAZEDESK_ASSETS_H */")
    OUT_ASSETS_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_ASSETS_H} ({OUT_ASSETS_H.stat().st_size} bytes)")


def generate_web_assets() -> None:
    studio_bytes = STUDIO_HTML.read_bytes()
    eye_bytes = EYE_HTML.read_bytes()
    meta_bytes = json.dumps({"eyes": list(EYE_NAMES), "cat_styles": list(CAT_STYLES), "presets": PRESETS}, separators=(",", ":")).encode("utf-8")
    default_cfg_bytes = (json.dumps(DEFAULT_CONFIG, indent=2) + "\n").encode("utf-8")
    png_bytes = PNG_ICON.read_bytes() if PNG_ICON.is_file() else b""

    lines = [
        "#ifndef GAZEDESK_WEB_ASSETS_H",
        "#define GAZEDESK_WEB_ASSETS_H",
        "#include <stddef.h>",
        "",
    ]
    lines += _format_c_array("VE_STUDIO_HTML", studio_bytes)
    lines += _format_c_array("VE_EYE_HTML", eye_bytes)
    lines += _format_c_array("VE_META_JSON", meta_bytes)
    lines += _format_c_array("VE_DEFAULT_CONFIG_JSON", default_cfg_bytes)
    lines += _format_c_array("VE_ICON_PNG", png_bytes)
    lines.append("#endif /* GAZEDESK_WEB_ASSETS_H */")
    OUT_WEB_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_WEB_H} ({OUT_WEB_H.stat().st_size} bytes)")


def generate_windows_icon_and_rc() -> None:
    if PNG_ICON.is_file():
        from PIL import Image

        im = Image.open(PNG_ICON).convert("RGBA")
        im.save(ICO_ICON, format="ICO", sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
        print(f"Generated {ICO_ICON} ({ICO_ICON.stat().st_size} bytes)")

    rc = """1 ICON "../assets/gazedesk.ico"

1 VERSIONINFO
FILEVERSION @VC@
PRODUCTVERSION @VC@
FILEOS 0x40004
FILETYPE 0x1
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
      VALUE "CompanyName", "GazeDesk"
      VALUE "FileDescription", "GazeDesk Interactive Desktop Wallpaper"
      VALUE "FileVersion", "@V@.0"
      VALUE "InternalName", "GazeDesk"
      VALUE "OriginalFilename", "GazeDesk.exe"
      VALUE "ProductName", "GazeDesk"
      VALUE "ProductVersion", "@V@"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x0409, 1200
  END
END
"""
    _v = re.search(r'#define GAZEDESK_VERSION "([0-9.]+)"', (Path(__file__).resolve().parent / "gazedesk_engine.c").read_text()).group(1)
    _vp = (_v.split(".") + ["0", "0", "0"])[:3]
    rc = rc.replace("@VC@", ",".join(_vp) + ",0").replace("@V@", ".".join(_vp))
    OUT_WIN_RC.write_text(rc, encoding="utf-8")
    print(f"Generated {OUT_WIN_RC}")


def main() -> None:
    generate_engine_assets()
    generate_web_assets()
    generate_windows_icon_and_rc()


if __name__ == "__main__":
    main()
