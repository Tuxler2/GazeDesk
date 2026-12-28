#!/usr/bin/env python3
"""Generate embedded C11 asset headers (ASCII glyphs, UI font atlas, icon, default config) and Windows .ico/.rc."""

import io
import re
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CFG = ROOT / "config.default.json"
PNG_ICON = ROOT / "assets" / "glimdesk.png"
ICO_ICON = ROOT / "assets" / "glimdesk.ico"

NATIVE_DIR = Path(__file__).resolve().parent
OUT_ASSETS_H = NATIVE_DIR / "glimdesk_assets.h"
OUT_EMBED_H = NATIVE_DIR / "glimdesk_embedded.h"
OUT_FONT_H = NATIVE_DIR / "glimdesk_font.h"
OUT_WIN_RC = NATIVE_DIR / "glimdesk_win.rc"

CHARS = " .,:;-+=ilxvZaA#@MW"
GW, GH = 6, 7


def _find_font(candidates: list[str]) -> str:
    for p in candidates:
        if Path(p).is_file():
            return p
    raise FileNotFoundError(f"No font found among: {candidates}")


def _mono_font_path() -> str:
    return _find_font([
        str(Path.home() / ".local/share/fonts/fonts/ttf/JetBrainsMono-SemiBold.ttf"),
        str(Path.home() / ".local/share/fonts/JetBrainsMonoNerdFont-Bold.ttf"),
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationMono-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    ])


def render_ascii_glyph_masks() -> list[list[int]]:
    try:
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
            masks.append([buf[i * 4 + 3] for i in range(GW * GH)])
        return masks
    except ImportError:
        fnt = ImageFont.truetype(_mono_font_path(), 8)
        masks = []
        for ch in CHARS:
            im = Image.new("L", (GW, GH), 0)
            draw = ImageDraw.Draw(im)
            bb = fnt.getbbox(ch)
            w = (bb[2] - bb[0]) if bb else 0
            x = (GW - w) / 2.0 - (bb[0] if bb else 0)
            draw.text((x, -1), ch, fill=255, font=fnt)
            masks.append(list(im.tobytes()))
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
    masks = render_ascii_glyph_masks()
    lines = [
        "#ifndef GLIMDESK_ASSETS_H",
        "#define GLIMDESK_ASSETS_H",
        "#include <stdint.h>",
        "",
        f"#define VE_NUM_CHARS {len(CHARS)}",
        f"#define VE_GW {GW}",
        f"#define VE_GH {GH}",
        "#define VE_SKIN_LEN 38400",
        "",
        "static const uint8_t VE_CHAR_MASKS[VE_NUM_CHARS][VE_GW * VE_GH] = {",
    ]
    for idx, m in enumerate(masks):
        vals = ",".join(str(v) for v in m)
        lines.append(f"    /* {repr(CHARS[idx])} */ {{ {vals} }},")
    lines.append("};")
    lines.append("")
    lines.append("static const uint8_t VE_SKIN[VE_SKIN_LEN] = { 0 };")
    lines.append("")
    lines.append("#endif /* GLIMDESK_ASSETS_H */")
    OUT_ASSETS_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_ASSETS_H} ({OUT_ASSETS_H.stat().st_size} bytes)")


def generate_embedded_assets() -> None:
    default_cfg_bytes = DEFAULT_CFG.read_bytes()
    png_bytes = PNG_ICON.read_bytes() if PNG_ICON.is_file() else b""
    icon_argb: list[int] = []
    if PNG_ICON.is_file():
        im32 = Image.open(PNG_ICON).convert("RGBA").resize((32, 32), Image.Resampling.LANCZOS)
        raw32 = im32.tobytes()
        for i in range(0, len(raw32), 4):
            r, g, b, a = raw32[i], raw32[i + 1], raw32[i + 2], raw32[i + 3]
            icon_argb.append((a << 24) | (r << 16) | (g << 8) | b)

    lines = [
        "#ifndef GLIMDESK_EMBEDDED_H",
        "#define GLIMDESK_EMBEDDED_H",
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
    lines.append("#endif /* GLIMDESK_EMBEDDED_H */")
    OUT_EMBED_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_EMBED_H} ({OUT_EMBED_H.stat().st_size} bytes)")


def generate_ui_fonts() -> None:
    sans_reg = _find_font([
        str(Path.home() / ".local/share/fonts/Inter-Regular-Static.ttf"),
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    ])
    sans_bold = _find_font([
        str(Path.home() / ".local/share/fonts/Inter-Bold-Static.ttf"),
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    ])
    mono_reg = _find_font([
        str(Path.home() / ".local/share/fonts/JetBrainsMonoNLNerdFont-Regular.ttf"),
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationMono-Regular.ttf",
    ])
    mono_bold = _mono_font_path()
    serif_reg = _find_font([
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
        "/usr/share/fonts/TTF/DejaVuSerif.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationSerif-Regular.ttf",
        sans_reg,
    ])
    serif_bold = _find_font([
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf",
        "/usr/share/fonts/TTF/liberation/LiberationSerif-Bold.ttf",
        sans_bold,
    ])

    # ASCII 32..126 + UI symbols: · (0xB7), × (0xD7), — (0x2014), ° (0xB0)
    chars = [chr(c) for c in range(32, 127)] + ["\u00b7", "\u00d7", "\u2014", "\u00b0"]

    families = [
        ("SANS", sans_reg, sans_bold),
        ("MONO", mono_reg, mono_bold),
        ("SERIF", serif_reg, serif_bold),
    ]
    # Bigger, more legible default sizes (Normal) + extra-large accessibility tier (Large)
    scales = [
        ("N", [("XS", False, 12), ("SM", False, 14), ("SB", True, 14), ("MD", True, 17), ("LG", True, 23), ("MONO", True, 12)]),
        ("L", [("XS", False, 14), ("SM", False, 16), ("SB", True, 16), ("MD", True, 19), ("LG", True, 26), ("MONO", True, 14)]),
    ]

    atlas_bytes = bytearray()
    glyph_table_lines: list[str] = []
    meta_blocks: list[str] = []

    for fname, freg, fbold in families:
        scale_blocks: list[str] = []
        for sname, specs in scales:
            role_entries: list[str] = []
            for rname, is_bold, sz in specs:
                fpath = mono_bold if rname == "MONO" else (fbold if is_bold else freg)
                fnt = ImageFont.truetype(fpath, sz)
                ascent, descent = fnt.getmetrics()
                line_h = ascent + descent
                sym = f"UI_G_{fname}_{sname}_{rname}"
                glyph_table_lines.append(f"static const UiGlyph {sym}[{len(chars)}] = {{")
                for ch in chars:
                    adv = int(round(fnt.getlength(ch)))
                    mask, (ox, oy) = fnt.getmask2(ch, mode="L")
                    gw, gh = mask.size
                    off = len(atlas_bytes)
                    if gw > 0 and gh > 0:
                        atlas_bytes.extend(bytes(mask))
                    glyph_table_lines.append(f"    {{ {off}u, {gw}, {gh}, {ox}, {oy}, {adv} }},")
                glyph_table_lines.append("};")
                role_entries.append(f"        {{ {sym}, {sz}, {ascent}, {line_h} }},")
            scale_blocks.append("    {\n" + "\n".join(role_entries) + "\n    },")
        meta_blocks.append("  {\n" + "\n".join(scale_blocks) + "\n  },")

    lines = [
        "#ifndef GLIMDESK_FONT_H",
        "#define GLIMDESK_FONT_H",
        "#include <stdint.h>",
        "",
        "enum { UI_FONT_XS = 0, UI_FONT_SM = 1, UI_FONT_SB = 2, UI_FONT_MD = 3, UI_FONT_LG = 4, UI_FONT_MONO = 5, UI_FONT_COUNT = 6 };",
        "enum { UI_FAM_SANS = 0, UI_FAM_MONO = 1, UI_FAM_SERIF = 2, UI_FAM_COUNT = 3 };",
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
    lines.append("static const UiFont UI_FONTS_ALL[UI_FAM_COUNT][2][UI_FONT_COUNT] = {")
    lines += meta_blocks
    lines.append("};")
    lines.append("#define UI_FONTS UI_FONTS_ALL[0][0]")
    lines.append("")
    lines.append("#endif /* GLIMDESK_FONT_H */")
    OUT_FONT_H.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Generated {OUT_FONT_H} ({OUT_FONT_H.stat().st_size} bytes, atlas={len(atlas_bytes)} bytes)")


def _encode_ico_dib(im_rgba: Image.Image) -> bytes:
    """Encode an RGBA image as a standard 32-bit BGRA Windows ICO DIB (BITMAPINFOHEADER + XOR + AND mask)."""
    w, h = im_rgba.size
    px = im_rgba.tobytes()
    # Bottom-up BGRA XOR bitmap
    xor_rows = bytearray()
    for y in range(h - 1, -1, -1):
        row_off = y * w * 4
        for x in range(w):
            i = row_off + x * 4
            r, g, b, a = px[i], px[i + 1], px[i + 2], px[i + 3]
            xor_rows += bytes((b, g, r, a))
    # Bottom-up 1-bit AND mask, padded to 4-byte row stride
    and_stride = ((w + 31) // 32) * 4
    and_rows = bytearray()
    for y in range(h - 1, -1, -1):
        row = bytearray(and_stride)
        row_off = y * w * 4
        for x in range(w):
            if px[row_off + x * 4 + 3] == 0:
                row[x >> 3] |= 0x80 >> (x & 7)
        and_rows += row
    # BITMAPINFOHEADER: biHeight is 2*h for ICO (XOR + AND)
    hdr = struct.pack(
        "<IIIHHIIIIII",
        40, w, h * 2, 1, 32, 0,
        len(xor_rows) + len(and_rows),
        0, 0, 0, 0,
    )
    return hdr + bytes(xor_rows) + bytes(and_rows)


def _write_windows_ico(src_png: Path, out_ico: Path) -> None:
    """Write a spec-compliant multi-size Windows .ico (32-bit DIB for 16..128, PNG for 256)."""
    base = Image.open(src_png).convert("RGBA")
    sizes = [16, 24, 32, 48, 64, 128, 256]
    entries = []
    for sz in sizes:
        im = base.resize((sz, sz), Image.Resampling.LANCZOS)
        if sz >= 256:
            buf = io.BytesIO()
            im.save(buf, format="PNG")
            blob = buf.getvalue()
        else:
            blob = _encode_ico_dib(im)
        entries.append((sz, blob))

    header = struct.pack("<HHH", 0, 1, len(entries))
    offset = 6 + 16 * len(entries)
    directory = bytearray()
    payload = bytearray()
    for sz, blob in entries:
        dim = 0 if sz >= 256 else sz
        directory += struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(blob), offset)
        payload += blob
        offset += len(blob)
    out_ico.write_bytes(header + bytes(directory) + bytes(payload))


def generate_windows_icon_and_rc() -> None:
    if PNG_ICON.is_file():
        _write_windows_ico(PNG_ICON, ICO_ICON)
        print(f"Generated {ICO_ICON} ({ICO_ICON.stat().st_size} bytes)")

    rc = """1 ICON "../assets/glimdesk.ico"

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
      VALUE "CompanyName", "GlimDesk"
      VALUE "FileDescription", "GlimDesk Native Interactive Desktop Wallpaper"
      VALUE "FileVersion", "@V@.0"
      VALUE "InternalName", "GlimDesk"
      VALUE "OriginalFilename", "GlimDesk.exe"
      VALUE "ProductName", "GlimDesk"
      VALUE "ProductVersion", "@V@"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x0409, 1200
  END
END
"""
    _v = re.search(r'#define GLIMDESK_VERSION "([0-9.]+)"', (NATIVE_DIR / "glimdesk_engine.c").read_text()).group(1)
    _vp = (_v.split(".") + ["0", "0", "0"])[:3]
    rc = rc.replace("@VC@", ",".join(_vp) + ",0").replace("@V@", ".".join(_vp))
    OUT_WIN_RC.write_text(rc, encoding="utf-8")
    print(f"Generated {OUT_WIN_RC}")


def main() -> None:
    generate_engine_assets()
    generate_embedded_assets()
    generate_ui_fonts()
    generate_windows_icon_and_rc()


if __name__ == "__main__":
    main()
