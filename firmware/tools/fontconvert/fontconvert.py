"""Builds Adafruit GFX font headers with the Latin-1 range (0x20-0xFF), so the display can show
German umlauts, sharp s, degree sign, micro sign etc.

How: the ASCII glyphs (0x20-0x7E) are copied unchanged from the Adafruit GFX font of the same name
(..7b.h), so look and metrics stay exactly as before. The extra glyphs (0xA0-0xFF) are rendered from
the TrueType font like Adafruit's fontconvert does (FreeType, monochrome hinting, 141 dpi) and then
aligned to their base letter in the Adafruit font (a umlaut sits where the Adafruit "a" sits).

Usage:
  python fontconvert.py            # regenerate every font the firmware uses (FONTS below)
Needs freetype-py (pip install freetype-py); falls back to Pillow if it is missing.
Fonts: GNU FreeFont FreeSans/FreeSansBold (the source of the Adafruit fonts; a copy comes with VLC).
The firmware strings are UTF-8; ui/Painter decodes them to Latin-1 before drawing.
"""
import argparse
import os
import re
import sys
import unicodedata

DPI = 141  # as in Adafruit fontconvert
FIRST, LAST = 0x20, 0xFF
HERE = os.path.dirname(os.path.abspath(__file__))
FW_FONTS = os.path.normpath(os.path.join(HERE, "..", "..", "diy_perfusor", "src", "fonts"))
TTF_DIR = r"C:/Program Files/VideoLAN/VLC/skins/fonts"
GFX = os.path.join(os.path.expanduser("~"), "Documents", "Arduino", "libraries", "Adafruit_GFX_Library", "Fonts")

# (ttf file, size in pt, header name); the ASCII part comes from <name with 7b>.h in Adafruit GFX.
FONTS = [
    ("FreeSans.ttf", 9, "FreeSans9pt8b"),
    ("FreeSans.ttf", 12, "FreeSans12pt8b"),
    ("FreeSansBold.ttf", 9, "FreeSansBold9pt8b"),
    ("FreeSansBold.ttf", 12, "FreeSansBold12pt8b"),
    ("FreeSansBold.ttf", 18, "FreeSansBold18pt8b"),
    ("FreeSansBold.ttf", 24, "FreeSansBold24pt8b"),
]

# Base letter for glyphs without a Unicode decomposition (used for the alignment only).
BASE_OVERRIDE = {"ß": "h", "Ø": "O", "ø": "o", "Æ": "E", "æ": "e", "Ð": "D", "ð": "o", "Þ": "P", "þ": "p",
                 "µ": "u", "°": "o", "¿": "?", "¡": "!"}


class Glyph:
    def __init__(self, rows, w, h, adv, xo, yo):
        self.rows, self.w, self.h, self.adv, self.xo, self.yo = rows, w, h, adv, xo, yo  # rows: list of bit lists


def render_freetype(ttf, size_pt):
    import freetype
    face = freetype.Face(ttf)
    face.set_char_size(size_pt << 6, 0, DPI, 0)

    def glyph(ch):
        face.load_char(ch, freetype.FT_LOAD_TARGET_MONO)
        face.glyph.render(freetype.FT_RENDER_MODE_MONO)
        g, b = face.glyph, face.glyph.bitmap
        rows = []
        for y in range(b.rows):
            row = b.buffer[y * b.pitch:(y + 1) * b.pitch]
            rows.append([(row[x >> 3] >> (7 - (x & 7))) & 1 for x in range(b.width)])
        return Glyph(rows, b.width, b.rows, g.advance.x >> 6, g.bitmap_left, 1 - g.bitmap_top)
    return glyph


def render_pillow(ttf, size_pt):
    from PIL import ImageFont
    font = ImageFont.truetype(ttf, size_pt * DPI / 72.0)
    ascent, _ = font.getmetrics()

    def glyph(ch):
        mask, (ox, oy) = font.getmask2(ch, mode="1")
        x0, y0, x1, y1 = mask.getbbox() or (0, 0, 0, 0)
        rows = [[1 if mask.getpixel((x, y)) else 0 for x in range(x0, x1)] for y in range(y0, y1)]
        return Glyph(rows, x1 - x0, y1 - y0, int(round(font.getlength(ch))), ox + x0, oy + y0 - ascent + 1)
    return glyph


def parse_adafruit(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    bm = re.search(r"Bitmaps\[\]\s*PROGMEM\s*=\s*\{(.*?)\};", text, re.S).group(1)
    bitmap = bytes(int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", bm))
    gl = re.search(r"Glyphs\[\]\s*PROGMEM\s*=\s*\{(.*?)\};", text, re.S).group(1)
    table = [tuple(int(v) for v in m) for m in
             re.findall(r"\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}", gl)]
    m = re.search(r"0x([0-9A-Fa-f]{2}),\s*0x([0-9A-Fa-f]{2}),\s*(\d+)\s*\}", text)
    first, last, y_adv = int(m.group(1), 16), int(m.group(2), 16), int(m.group(3))
    glyphs = {}
    for i, (off, w, h, adv, xo, yo) in enumerate(table):
        bits, rows = 0, []
        for _ in range(h):
            row = []
            for _ in range(w):
                row.append((bitmap[off + bits // 8] >> (7 - bits % 8)) & 1)
                bits += 1
            rows.append(row)
        glyphs[first + i] = Glyph(rows, w, h, adv, xo, yo)
    return glyphs, y_adv


def base_of(ch):
    if ch in BASE_OVERRIDE:
        return BASE_OVERRIDE[ch]
    d = unicodedata.decomposition(ch).split()
    if d and not d[0].startswith("<"):
        b = chr(int(d[0], 16))
        if 0x20 <= ord(b) < 0x7F:
            return b
    return "X" if ch.isupper() else "x"


def build(ttf, size_pt, ref_path):
    ref, y_adv = parse_adafruit(ref_path)
    try:
        ours = render_freetype(ttf, size_pt)
        engine = "FreeType"
    except ImportError:
        ours = render_pillow(ttf, size_pt)
        engine = "Pillow"
    out = {}
    for code in range(FIRST, LAST + 1):
        if code < 0x7F:
            out[code] = ref[code]
        elif code <= 0x9F:
            out[code] = Glyph([], 0, 0, 0, 0, 1)  # control characters: empty, keeps the table contiguous
        elif code == 0xA0:
            out[code] = ref[0x20]                 # no-break space = space
        else:
            ch = chr(code)
            b = base_of(ch)
            g, ob, rb = ours(ch), ours(b), ref[ord(b)]
            # Align to the Adafruit base letter: same bottom edge, same left bearing, same advance change.
            dy = (rb.yo + rb.h) - (ob.yo + ob.h) if ob.h and rb.h else 0
            dx = rb.xo - ob.xo
            out[code] = Glyph(g.rows, g.w, g.h, max(0, g.adv + rb.adv - ob.adv), g.xo + dx, g.yo + dy if g.h else 1)
    return out, y_adv, engine


def write_header(path, name, glyphs, y_adv, source):
    bitmap, table = bytearray(), []
    for code in range(FIRST, LAST + 1):
        g = glyphs[code]
        table.append((len(bitmap), g.w, g.h, g.adv, g.xo, g.yo))
        acc = nbits = 0
        for row in g.rows:
            for bit in row:
                acc = (acc << 1) | bit
                nbits += 1
                if nbits == 8:
                    bitmap.append(acc)
                    acc = nbits = 0
        if nbits:
            bitmap.append(acc << (8 - nbits))
    lines = ["#pragma once", "#include <Adafruit_GFX.h>", "",
             f"// {name}: Latin-1 (0x20-0xFF), generated by tools/fontconvert/fontconvert.py.",
             f"// ASCII glyphs from Adafruit GFX {name.replace('8b', '7b')}, extra glyphs from {source}.",
             "// Strings in the firmware are UTF-8; ui/Painter decodes them to Latin-1.", "",
             f"const uint8_t {name}Bitmaps[] PROGMEM = {{"]
    for i in range(0, len(bitmap), 12):
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in bitmap[i:i + 12]) + ",")
    lines += ["};", "", f"const GFXglyph {name}Glyphs[] PROGMEM = {{"]
    for code, t in zip(range(FIRST, LAST + 1), table):
        label = f" '{chr(code)}'" if 0x20 < code < 0x7F and chr(code) not in "\\'" else ""
        lines.append(f"    {{{t[0]}, {t[1]}, {t[2]}, {t[3]}, {t[4]}, {t[5]}}},  // 0x{code:02X}{label}")
    lines += ["};", "",
              f"const GFXfont {name} PROGMEM = {{(uint8_t *){name}Bitmaps, (GFXglyph *){name}Glyphs, "
              f"0x{FIRST:02X}, 0x{LAST:02X}, {y_adv}}};", "",
              f"// Approx. {len(bitmap) + 7 * len(table) + 7} bytes"]
    with open(path, "w", encoding="ascii", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")
    return len(bitmap)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=FW_FONTS)
    ap.add_argument("--ttf-dir", default=TTF_DIR)
    ap.add_argument("--gfx", default=GFX, help="Adafruit_GFX_Library/Fonts folder")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    for ttf, size, name in FONTS:
        glyphs, y_adv, engine = build(os.path.join(args.ttf_dir, ttf), size,
                                      os.path.join(args.gfx, name.replace("8b", "7b") + ".h"))
        n = write_header(os.path.join(args.out, name + ".h"), name, glyphs, y_adv, f"{ttf} {size} pt ({engine})")
        print(f"{name}: {n} bitmap bytes ({engine})")


if __name__ == "__main__":
    sys.exit(main())
