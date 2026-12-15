#!/usr/bin/env python3
# Render the UI fonts into small glyph atlases (.tgf) the goggles read with no
# font engine. Run after changing sizes or glyphs; the outputs are committed:
#   python3 device/lib/ui/font/gen_font.py
# Needs Pillow. Fonts: Atkinson Hyperlegible and Atkinson Hyperlegible Mono (SIL OFL 1.1, see OFL.txt);
# Thai: Noto Sans Thai (SIL OFL 1.1, see OFL-NotoSansThai.txt).
#
# .tgf, little-endian:
#   "TGF1", u16 size_px, u16 line_h, u16 ascent, u16 count, u32 reserved
#   count x { u32 codepoint, u16 w, u16 h, i16 xoff, i16 yoff, u16 advance, u16 0, u32 offset }
#   8-bit coverage rows of every glyph (offset is relative to the end of the table)
# xoff/yoff place the glyph box relative to the pen position at the top of the line.
#
# Tangzlol-FPV Mod analog: Thai (U+0E01-U+0E3A, U+0E3F-U+0E5B) is added from Noto Sans Thai, scaled so
# that its consonant stands as tall as the Latin x and set on the Latin baseline. The goggles have no
# shaping engine, so the positional forms Thai needs are extra entries at private code points (THAI_PUA,
# the same numbers as in draw.c). They share the bitmap of the plain glyph and differ only in place
# (NOTAIL also in height: the rows below the baseline are left out). draw.c chooses them (thai_next).
# The Latin entries of the existing atlases are kept as they are (another Pillow renders a few a pixel
# off); `gen_font.py --latin` renders them again. After taking upstream's atlases, run this to add Thai.
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
# face -> (file, variable-font instance or None)
FACES = {"regular": ("AtkinsonHyperlegible-Regular.ttf", None), "bold": ("AtkinsonHyperlegible-Bold.ttf", None),
         "mono": ("AtkinsonHyperlegibleMono.ttf", b"Regular")}
# Latin face -> Thai face (Noto Sans Thai has no monospaced cut; Thai in the mono font is proportional)
THAI_FACES = {"regular": "NotoSansThai-Regular.ttf", "bold": "NotoSansThai-Bold.ttf", "mono": "NotoSansThai-Regular.ttf"}
# name -> (face, size in px)
FONTS = {"body": ("regular", 34), "strong": ("bold", 34), "small": ("regular", 26), "title": ("bold", 52),
         "mono": ("mono", 26)}
EXTRA = "·…–—‹›°×"
CHARS = [chr(c) for c in range(32, 127)] + list(EXTRA)

THAI = list(range(0x0E01, 0x0E3B)) + list(range(0x0E3F, 0x0E5C))
UPPER_VOWELS = [0x0E31, 0x0E34, 0x0E35, 0x0E36, 0x0E37, 0x0E47, 0x0E4D]   # ั ิ ี ึ ื ็ ํ
TONES = [0x0E48, 0x0E49, 0x0E4A, 0x0E4B, 0x0E4C]                         # ่ ้ ๊ ๋ ์
LOWER_VOWELS = [0x0E38, 0x0E39, 0x0E3A]                                  # ุ ู ฺ
TALL = [0x0E1B, 0x0E1D, 0x0E1F, 0x0E2C]                                  # ป ฝ ฟ ฬ
DESCENDER = [0x0E0E, 0x0E0F]                                             # ฎ ฏ
TAILED = [0x0E0D, 0x0E10]                                                # ญ ฐ
# private code point = base + (cp - 0x0E00); keep in step with THAI_PUA_* in draw.c
THAI_PUA = {"high": 0xF500, "left": 0xF580, "highleft": 0xF600, "drop": 0xF680, "notail": 0xF700}


def ink(font: ImageFont.FreeTypeFont, ch: str):
    """the drawn pixels' box relative to the pen at the top of the line, or None (Pillow's getbbox is
    not the ink of a zero-width mark)"""
    pad = int(font.size) * 2
    img = Image.new("L", (pad * 4, pad * 4), 0)
    ImageDraw.Draw(img).text((pad, pad), ch, font=font, fill=255)
    b = img.getbbox()
    return None if not b else (b[0] - pad, b[1] - pad, b[2] - pad, b[3] - pad)


def render(font: ImageFont.FreeTypeFont, ch: str):
    """(w, h, xoff, yoff, coverage rows) of a glyph's ink"""
    b = ink(font, ch)
    if not b:
        return 0, 0, 0, 0, b""
    x0, y0, x1, y1 = b
    img = Image.new("L", (x1 - x0, y1 - y0), 0)
    ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255)
    return x1 - x0, y1 - y0, x0, y0, img.tobytes()


def is_ours(cp: int) -> bool:
    """an entry this script adds for Thai (a Thai code point or one of its positional forms)"""
    return 0x0E00 <= cp <= 0x0E7F or THAI_PUA["high"] <= cp < THAI_PUA["notail"] + 0x80


def kept_latin(path: Path):
    """the non-Thai entries of an existing atlas, as (table, data, line_h, ascent), or None: rendering them again with
    another Pillow/FreeType moves some by a pixel, so they are taken over as committed (upstream's)"""
    if not path.exists():
        return None
    b = path.read_bytes()
    if b[:4] != b"TGF1":
        return None
    if len(b) < 16:
        raise SystemExit(f"{path.name}: not a whole atlas ({len(b)} bytes); restore it or run with --latin")
    line_h, ascent, count = struct.unpack_from("<HHH", b, 6)
    base = 16 + count * 20
    if base > len(b):
        raise SystemExit(f"{path.name}: its table of {count} glyphs passes the file's end; restore it or run with --latin")
    table, data = [], bytearray()
    for i in range(count):
        cp, w, h, xo, yo, adv, _, off = struct.unpack_from("<IHHhhHHI", b, 16 + i * 20)
        if is_ours(cp):
            continue
        if base + off + w * h > len(b):
            raise SystemExit(f"{path.name}: glyph U+{cp:04X} passes the file's end; restore it or run with --latin")
        table.append((cp, w, h, xo, yo, adv, len(data)))
        data += b[base + off:base + off + w * h]
    if not table:
        return None   # nothing to keep: render the Latin too
    return table, data, line_h, ascent


def build(face: str, px: int, keep=None) -> bytes:
    file, instance = FACES[face]
    font = ImageFont.truetype(str(HERE / file), px)
    if instance:
        font.set_variation_by_name(instance)
    ascent, descent = font.getmetrics()
    if keep:
        # the kept glyphs sit on the kept atlas's own baseline and line height, whatever this Pillow measures
        table, data, line_h, ascent = keep
        table += thai(font, ascent, THAI_FACES[face], px, data)
        head = b"TGF1" + struct.pack("<HHHHI", px, line_h, ascent, len(table), 0)
        tab = b"".join(struct.pack("<IHHhhHHI", *e[:6], 0, e[6]) for e in table)
        return head + tab + bytes(data)
    table, data = [], bytearray()
    for ch in CHARS:
        x0, y0, x1, y1 = font.getbbox(ch)
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        adv = round(font.getlength(ch))
        img = Image.new("L", (max(w, 1), max(h, 1)), 0)
        if w and h:
            ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255)
        table.append((ord(ch), w, h, x0, y0, adv, len(data)))
        if w and h:
            data += img.tobytes()
    table += thai(font, ascent, THAI_FACES[face], px, data)
    head = b"TGF1" + struct.pack("<HHHHI", px, ascent + descent + px // 6, ascent, len(table), 0)
    tab = b"".join(struct.pack("<IHHhhHHI", cp, w, h, xo, yo, adv, 0, off) for cp, w, h, xo, yo, adv, off in table)
    return head + tab + bytes(data)


def thai(latin: ImageFont.FreeTypeFont, latin_ascent: int, thai_file: str, px: int, data: bytearray) -> list:
    """the Thai entries (their bitmaps appended to data) and their positional forms"""
    lx = ink(latin, "x")
    probe = ink(ImageFont.truetype(str(HERE / thai_file), px), "ก")
    size = max(8, round(px * (lx[3] - lx[1]) / (probe[3] - probe[1])))
    font = ImageFont.truetype(str(HERE / thai_file), size)
    shift_y = latin_ascent - font.getmetrics()[0]            # the Thai baseline onto the Latin one
    gap = max(1, round(px / 26))
    g, out = {}, []
    for cp in THAI:
        w, h, xo, yo, bits = render(font, chr(cp))
        adv = 0 if cp in UPPER_VOWELS + TONES + LOWER_VOWELS else round(font.getlength(chr(cp)))
        g[cp] = (w, h, xo, yo + shift_y, adv, len(data))
        out.append((cp, *g[cp]))
        data += bits
    vowel_top = min(g[c][3] for c in UPPER_VOWELS)
    # a tone mark sits on the consonant (the font's own place); over an upper vowel or the circle of ำ it goes up
    raise_by = {c: max(0, g[c][3] + g[c][1] - (vowel_top - gap)) for c in TONES}
    # the upper marks of ป ฝ ฟ ฬ move left of the ascender
    asc_left = min(asc_x(font, c) for c in TALL)
    left_by = {c: max(0, g[c][2] + g[c][0] - asc_left + gap) for c in UPPER_VOWELS + TONES}
    # the lower vowels of ฎ ฏ go under the descender
    desc_bottom = max(g[c][3] + g[c][1] for c in DESCENDER)
    drop_by = {c: max(0, desc_bottom + gap - g[c][3]) for c in LOWER_VOWELS}
    for c in TONES:
        w, h, xo, yo, adv, off = g[c]
        out.append((THAI_PUA["high"] + c - 0x0E00, w, h, xo, yo - raise_by[c], adv, off))
        out.append((THAI_PUA["highleft"] + c - 0x0E00, w, h, xo - left_by[c], yo - raise_by[c], adv, off))
    for c in UPPER_VOWELS + TONES:
        w, h, xo, yo, adv, off = g[c]
        out.append((THAI_PUA["left"] + c - 0x0E00, w, h, xo - left_by[c], yo, adv, off))
    for c in LOWER_VOWELS:
        w, h, xo, yo, adv, off = g[c]
        out.append((THAI_PUA["drop"] + c - 0x0E00, w, h, xo, yo + drop_by[c], adv, off))
    for c in TAILED:   # ญ ฐ over a lower vowel: the rows down to the baseline only
        w, h, xo, yo, adv, off = g[c]
        out.append((THAI_PUA["notail"] + c - 0x0E00, w, max(1, min(h, latin_ascent - yo)), xo, yo, adv, off))
    return out


def asc_x(font: ImageFont.FreeTypeFont, cp: int) -> int:
    """the leftmost column of a tall consonant's ascender (its ink above ก), relative to its advance"""
    k = ink(font, "ก")
    w, h, xo, yo, bits = render(font, chr(cp))
    rows = max(0, k[1] - yo)
    cols = [x for y in range(min(rows, h)) for x in range(w) if bits[y * w + x] > 64]
    return xo + min(cols) - round(font.getlength(chr(cp))) if cols else 0


def main() -> int:
    # --latin renders the Latin glyphs again; by default those of the existing atlases are kept
    fresh = "--latin" in sys.argv[1:]
    for name, (face, px) in FONTS.items():
        out = HERE / f"{name}.tgf"
        blob = build(face, px, None if fresh else kept_latin(out))
        out.write_bytes(blob)
        print(f"{out.name}: {len(blob)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
