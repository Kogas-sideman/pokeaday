"""
make_assets.py - draws the fonts and icons into pokedex_03_forms/Assets.h.

You only need this if you want to change them. Needs:  python -m pip install pillow
Give it the folder with JetBrains Mono, the same font Poke-A-Day uses (free, from jetbrains.com/mono):

    python make_assets.py C:/Fonts/JetBrainsMono

Every picture here is only "how solid is this pixel", from 0 to 15, so the ESP32 can draw it
in any color with smooth edges. Two pixels fit in one byte.
"""

import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

BIG = 8              # icons are drawn 8 times too big, then shrunk, which smooths them
# Plain ASCII from space to ~, then these. DexData.h turns them into codes 128 and up.
LETTERS = [chr(code) for code in range(32, 127)] + list("éÉ♀♂°")
FONTS = [            # name, letter width in pixels, file
    ("FONT_SMALL", 8, "JetBrainsMono-Bold.ttf"),
    ("FONT_BODY", 9, "JetBrainsMono-SemiBold.ttf"),
    ("FONT_READING", 10, "JetBrainsMono-SemiBold.ttf"),
    ("FONT_MEDIUM", 11, "JetBrainsMono-ExtraBold.ttf"),
    ("FONT_LARGE", 15, "JetBrainsMono-ExtraBold.ttf"),
]


def pack(picture):
    """A grayscale picture -> bytes, two pixels in each. Every row starts on a new byte."""
    out = []
    for y in range(picture.height):
        row = [round(picture.getpixel((x, y)) * 15 / 255) for x in range(picture.width)]
        row += [0] * (len(row) % 2)
        out += [row[i] | row[i + 1] << 4 for i in range(0, len(row), 2)]
    return out


def as_array(name, values):
    lines = [",".join(map(str, values[i:i + 40])) for i in range(0, len(values), 40)]
    return f"const uint8_t {name}[] = {{\n" + ",\n".join(lines) + "\n};\n"


def gender_sign(letter, width, height, baseline):
    """JetBrains Mono doesn't have the male and female signs, so draw them."""
    b = BIG
    picture = Image.new("L", (width * b, height * b), 0)
    d = ImageDraw.Draw(picture)
    line = round(width * b * 0.17)
    size = width * b * 0.74
    left, bottom = width * b * 0.13, baseline * b
    if letter == "♀":
        top = bottom - size * 1.55
        d.ellipse((left, top, left + size, top + size), outline=255, width=line)
        middle = left + size / 2
        d.rectangle((middle - line / 2, top + size - line / 2, middle + line / 2, bottom), fill=255)
        bar = top + size * 1.27
        d.rectangle((middle - size * 0.33, bar - line / 2, middle + size * 0.33, bar + line / 2), fill=255)
    else:
        size *= 0.92
        left = width * b * 0.04
        d.ellipse((left, bottom - size, left + size, bottom), outline=255, width=line)
        tip = (width * b * 0.95, bottom - size * 1.5)
        d.line((left + size * 0.8, bottom - size * 0.8, tip[0] - line / 2, tip[1] + line / 2), fill=255, width=line)
        arm = size * 0.45
        d.rectangle((tip[0] - arm, tip[1], tip[0], tip[1] + line), fill=255)
        d.rectangle((tip[0] - line, tip[1], tip[0], tip[1] + arm), fill=255)
    return picture.resize((width, height), Image.Resampling.LANCZOS)


def make_font(name, width, file):
    font = ImageFont.truetype(str(file), width / 0.6)      # its letters are 0.6 as wide as tall
    ascent, descent = font.getmetrics()
    top = round(ascent * 0.14)                             # skip the empty space above accents
    height = ascent + descent - top
    values = []
    for letter in LETTERS:
        if letter in "♀♂":
            cell = gender_sign(letter, width, height, ascent - top)
        else:
            cell = Image.new("L", (width, height), 0)
            ImageDraw.Draw(cell).text((0, -top), letter, font=font, fill=255)
            if letter == "É" and font.getbbox(letter)[1] < top:      # its accent got cut off: squeeze it
                tall = Image.new("L", (width, ascent), 0)
                ImageDraw.Draw(tall).text((0, 0), letter, font=font, fill=255)
                tall = tall.crop((0, font.getbbox(letter)[1], width, ascent))
                cell = Image.new("L", (width, height), 0)
                cell.paste(tall.resize((width, ascent - top), Image.Resampling.LANCZOS), (0, 0))
        values += pack(cell)
    return (as_array(f"{name}_DATA", values)
            + f"const Font {name} = {{ {width}, {height}, {name}_DATA }};\n\n")


# ===================== ICONS =====================
# Each function draws on a big canvas. "s" turns a size in icon pixels into big pixels.

def icon_art(d, s):
    d.rounded_rectangle((s(1), s(3), s(21), s(19)), s(2.5), outline=255, width=s(2))
    d.ellipse((s(13.5), s(6.5), s(17), s(10)), fill=255)
    d.polygon([(s(3.5), s(17)), (s(8.5), s(9)), (s(12), s(14)), (s(14), s(12)), (s(18.5), s(17))], fill=255)


def icon_dex(d, s):
    for sign in (-1, 1):
        x = lambda v: s(11 + sign * v)
        d.line([(x(0.8), s(6)), (x(4), s(4.2)), (x(9), s(4.2)), (x(9), s(16.2)), (x(4), s(16.2)), (x(0.8), s(18))],
               fill=255, width=s(2), joint="curve")
        for y in (8, 12):
            d.line((x(3.2), s(y), x(6.6), s(y)), fill=255, width=s(1.5))
    d.rectangle((s(10), s(6), s(12), s(18.5)), fill=255)


def icon_stats(d, s):
    for x, y in ((2, 12), (9, 3), (16, 8)):
        d.rounded_rectangle((s(x), s(y), s(x + 4), s(19)), s(1), fill=255)


def icon_evo(d, s):
    for y in (2.5, 10):
        d.line([(s(3.5), s(y + 7)), (s(11), s(y)), (s(18.5), s(y + 7))], fill=255, width=s(3), joint="curve")


def icon_forms(d, s):
    d.rounded_rectangle((s(7), s(2), s(20), s(14)), s(2.5), outline=255, width=s(2))
    d.rounded_rectangle((s(1), s(7), s(16), s(20)), s(3), fill=0)
    d.rounded_rectangle((s(2), s(8), s(15), s(20)), s(2.5), fill=255)


def icon_more(d, s):
    d.ellipse((s(1.5), s(1.5), s(20.5), s(20.5)), outline=255, width=s(2))
    d.ellipse((s(9.4), s(5.2), s(12.6), s(8.4)), fill=255)
    d.rounded_rectangle((s(9.7), s(10), s(12.3), s(16.8)), s(1), fill=255)


def icon_left(d, s):
    d.polygon([(s(10), s(1)), (s(10), s(15)), (s(1.5), s(8))], fill=255)


def icon_right(d, s):
    d.polygon([(s(2), s(1)), (s(2), s(15)), (s(10.5), s(8))], fill=255)


def icon_down(d, s):
    d.polygon([(s(1), s(1.5)), (s(13), s(1.5)), (s(7), s(8))], fill=255)


def icon_star(d, s):
    """A four-pointed sparkle, like the one Poke-A-Day draws for shinies"""
    c = 10
    d.polygon([(s(c), s(0)), (s(c + 2.6), s(c - 2.6)), (s(20), s(c)), (s(c + 2.6), s(c + 2.6)),
               (s(c), s(20)), (s(c - 2.6), s(c + 2.6)), (s(0), s(c)), (s(c - 2.6), s(c - 2.6))], fill=255)


def icon_bolt(d, s):
    d.polygon([(s(5.5), s(0)), (s(0.5), s(7)), (s(3.6), s(7)), (s(2.5), s(12)), (s(7.6), s(5)), (s(4.5), s(5))], fill=255)


def icon_person(d, s):
    """Someone of average height for the size chart, just an outline standing still"""
    d.ellipse((s(35), s(0), s(59), s(28)), fill=255)                                  # head
    d.rectangle((s(42), s(24), s(52), s(38)), fill=255)                               # neck
    d.rounded_rectangle((s(24), s(34), s(70), s(104)), s(13), fill=255)               # body
    d.polygon([(s(28), s(90)), (s(66), s(90)), (s(69), s(122)), (s(25), s(122))], fill=255)
    for sign in (-1, 1):
        x = lambda v: s(47 + sign * v)
        d.line([(x(19), s(43)), (x(30), s(76)), (x(32), s(108))], fill=255, width=s(11), joint="curve")   # arm
        d.ellipse((min(x(25), x(39)), s(102), max(x(25), x(39)), s(117)), fill=255)                        # hand
        d.ellipse((min(x(13), x(25)), s(37), max(x(13), x(25)), s(50)), fill=255)
        d.polygon([(x(1.5), s(116)), (x(22), s(116)), (x(17), s(212)), (x(5), s(212))], fill=255)          # leg
        d.rounded_rectangle((min(x(4), x(23)), s(207), max(x(4), x(23)), s(219)), s(4), fill=255)          # shoe


ICONS = [("ART", 22, 22, icon_art), ("DEX", 22, 22, icon_dex), ("STATS", 22, 22, icon_stats),
         ("EVO", 22, 22, icon_evo), ("FORMS", 22, 22, icon_forms), ("MORE", 22, 22, icon_more),
         ("LEFT", 12, 16, icon_left), ("RIGHT", 12, 16, icon_right), ("DOWN", 14, 10, icon_down),
         ("STAR", 20, 20, icon_star), ("BOLT", 8, 12, icon_bolt), ("PERSON", 94, 220, icon_person)]


def make_icon(name, width, height, draw):
    b = BIG if width < 60 else 3
    picture = Image.new("L", (width * b, height * b), 0)
    draw(ImageDraw.Draw(picture), lambda v: round(v * b))
    small = picture.resize((width, height), Image.Resampling.LANCZOS)
    return (as_array(f"ICON_{name}_DATA", pack(small))
            + f"const Icon ICON_{name} = {{ {width}, {height}, ICON_{name}_DATA }};\n\n")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    fonts = Path(sys.argv[1])
    text = """/*
  Assets.h - the letters and icons. Made by make_assets.py, so don't edit it by hand.

  The letters are JetBrains Mono, (c) The JetBrains Mono Project Authors, used under the
  SIL Open Font License 1.1. A copy is in extras/JetBrainsMono-LICENSE.txt.
*/
#pragma once
#include <stdint.h>

struct Font {
  int w, h;               // size of every letter in pixels
  const uint8_t* data;    // 4 bits per pixel: 0 is see-through, 15 is solid
};

struct Icon {
  int w, h;
  const uint8_t* data;
};

"""
    text += "".join(make_font(name, width, fonts / file) for name, width, file in FONTS)
    text += "".join(make_icon(*icon) for icon in ICONS)
    out = Path(__file__).resolve().parent / "pokedex_03_forms" / "Assets.h"
    out.write_text(text, encoding="utf-8")
    print("Wrote", out, f"({len(text) // 1024} KB)")


if __name__ == "__main__":
    main()
