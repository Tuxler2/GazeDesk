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
OUT_FONT_H = Path(__file__).resolve().parent / "gazedesk_font.h"
OUT_WIN_RC = Path(__file__).resolve().parent / "gazedesk_win.rc"

CHARS = " .,:;-+=ilxvZaA#@MW"
GW, GH = 6, 7


def extract_skin() -> bytes:
    src = EYE_HTML.read_text(encoding="utf-8")
    m = re.search(r'const skin=Uint8Array\.from\(atob\([\'"]([A-Za-z0-9+/=]+)[\'"]\)', src)
    if not m:
        return bytes(192 * 100 * 2)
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
    default_cfg_bytes = (json.dumps(DEFAULT_CONFIG, indent=2) + "\n").encode("utf-8")
    png_bytes = PNG_ICON.read_bytes() if PNG_ICON.is_file() else b""
    icon_argb: list[int] = []
    if PNG_ICON.is_file():
        from PIL import Image

        im32 = Image.open(PNG_ICON).convert("RGBA").resize((32, 32), Image.Resampling.LANCZOS)
        raw32 = im32.tobytes()
        for i in range(0, len(raw32), 4):
            r, g, b, a = raw32[i], raw32[i + 1], raw32[i + 2], raw32[i + 3]
            icon_argb.append((a << 24) | (r << 16) | (g << 8) | b)

    lines = [
        "#ifndef GAZEDESK_WEB_ASSETS_H",
        "#define GAZEDESK_WEB_ASSETS_H",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]
    lines += _format_c_array("VE_DEFAULT_CONFIG_JSON", default_cfg_bytes)
    lines += _format_c_array("VE_ICON_PNG", png_bytes)
    lines.append("static const uint32_t VE_ICON_32[1024] = {")
    if len(icon_argb) == 1024:
        for i in range(0, 1024, 12):
            lines.append("    " + ",".join(f"0x{v:08x}u" for v in icon_argb[i : i + 12]) + ",")
    else:
        lines.append("    0")
    lines.append("};")
    lines.append("")
    lines.append("#endif /* GAZEDESK_WEB_ASSETS_H */")
    OUT_WEB_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_WEB_H} ({OUT_WEB_H.stat().st_size} bytes)")


def _find_font(candidates: list[str]) -> str:
    for p in candidates:
        if Path(p).is_file():
            return p
    raise FileNotFoundError(f"No font found among: {candidates}")


def generate_ui_fonts() -> None:
    from PIL import ImageFont

    reg_font = _find_font([
        str(Path.home() / ".local/share/fonts/Inter-Regular-Static.ttf"),
        "/usr/share/fonts/TTF/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    ])
    bold_font = _find_font([
        str(Path.home() / ".local/share/fonts/Inter-Bold-Static.ttf"),
        "/usr/share/fonts/TTF/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    ])
    mono_font = _find_font([
        str(Path.home() / ".local/share/fonts/fonts/ttf/JetBrainsMono-SemiBold.ttf"),
        str(Path.home() / ".local/share/fonts/JetBrainsMonoNerdFont-Bold.ttf"),
        "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
        reg_font,
    ])

    # ASCII 32..126 (95 glyphs) + 4 clean UI extras: · (0xB7), × (0xD7), — (0x2014), ° (0xB0)
    chars = [chr(c) for c in range(32, 127)] + ["\u00b7", "\u00d7", "\u2014", "\u00b0"]
    specs = [
        ("XS", reg_font, 11),
        ("SM", reg_font, 13),
        ("SB", bold_font, 13),
        ("MD", bold_font, 15),
        ("LG", bold_font, 20),
        ("MONO", mono_font, 11),
    ]

    atlas_bytes = bytearray()
    font_meta_lines: list[str] = []
    glyph_table_lines: list[str] = []

    for fidx, (name, path, sz) in enumerate(specs):
        fnt = ImageFont.truetype(path, sz)
        ascent, descent = fnt.getmetrics()
        line_h = ascent + descent
        glyph_table_lines.append(f"static const UiGlyph UI_GLYPHS_{name}[{len(chars)}] = {{")
        for ch in chars:
            adv = int(round(fnt.getlength(ch)))
            mask, (ox, oy) = fnt.getmask2(ch, mode="L")
            gw, gh = mask.size
            off = len(atlas_bytes)
            if gw > 0 and gh > 0:
                atlas_bytes.extend(bytes(mask))
            glyph_table_lines.append(
                f"    {{ {off}u, {gw}, {gh}, {ox}, {oy}, {adv} }},"
            )
        glyph_table_lines.append("};")
        font_meta_lines.append(
            f"    {{ UI_GLYPHS_{name}, {sz}, {ascent}, {line_h} }}, /* UI_FONT_{name} = {fidx} */"
        )

    lines = [
        "#ifndef GAZEDESK_FONT_H",
        "#define GAZEDESK_FONT_H",
        "#include <stdint.h>",
        "",
        "enum { UI_FONT_XS = 0, UI_FONT_SM = 1, UI_FONT_SB = 2, UI_FONT_MD = 3, UI_FONT_LG = 4, UI_FONT_MONO = 5, UI_FONT_COUNT = 6 };",
        f"#define UI_FONT_NUM_GLYPHS {len(chars)}",
        "",
        "typedef struct { uint32_t off; uint8_t w, h; int8_t ox, oy; uint8_t adv; } UiGlyph;",
        "typedef struct { const UiGlyph *glyphs; uint8_t size, ascent, line_h; } UiFont;",
        "",
        f"static const uint8_t UI_FONT_ATLAS[{len(atlas_bytes)}] = {{",
    ]
    for i in range(0, len(atlas_bytes), 28):
        chunk = ",".join(str(b) for b in atlas_bytes[i : i + 28])
        lines.append(f"    {chunk},")
    lines.append("};")
    lines.append("")
    lines += glyph_table_lines
    lines.append("")
    lines.append("static const UiFont UI_FONTS[UI_FONT_COUNT] = {")
    lines += font_meta_lines
    lines.append("};")
    lines.append("")
    lines.append("#endif /* GAZEDESK_FONT_H */")
    OUT_FONT_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_FONT_H} ({OUT_FONT_H.stat().st_size} bytes, atlas={len(atlas_bytes)} bytes)")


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
    generate_ui_fonts()
    generate_windows_icon_and_rc()


if __name__ == "__main__":
    main()
