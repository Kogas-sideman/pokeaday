"""
make_assets_dsi.py - draws the letters and icons into source/Assets.h, in sizes for the DSi.

You only need this if you want to change them. It uses make_assets.py from the ESP32 version
for the actual drawing. Needs:  python -m pip install pillow

    python make_assets_dsi.py C:/Fonts/JetBrainsMono
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "esp32-pokedex"))
import make_assets  # noqa: E402  (has to come after the line above)

make_assets.LETTERS = make_assets.LETTERS + ["·"]       # the DSi also has a middle dot, at 133

FONTS = [            # name, letter width in pixels, file
    ("FONT_TINY", 6, "JetBrainsMono-Bold.ttf"),
    ("FONT_BODY", 7, "JetBrainsMono-SemiBold.ttf"),
    ("FONT_MEDIUM", 8, "JetBrainsMono-ExtraBold.ttf"),
    ("FONT_LARGE", 11, "JetBrainsMono-ExtraBold.ttf"),
]
USED_ICONS = ["DEX", "STATS", "EVO", "FORMS", "MORE", "LEFT", "RIGHT", "DOWN", "STAR", "PERSON"]

HEADER = """/*
  Assets.h - the letters and icons. Made by make_assets_dsi.py, so don't edit it by hand.

  The letters are JetBrains Mono, (c) The JetBrains Mono Project Authors, used under the
  SIL Open Font License 1.1. A copy is in esp32-pokedex/extras/JetBrainsMono-LICENSE.txt.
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


def icon_list(d, s):
    """Three lines with a dot in front, for the LIST tab"""
    for y in (3, 9.5, 16):
        d.ellipse((s(1.5), s(y), s(4.5), s(y + 3)), fill=255)
        d.rounded_rectangle((s(7.5), s(y), s(20.5), s(y + 3)), s(1), fill=255)


def icon_gear(d, s):
    """A cog: eight teeth round a ring, for the settings"""
    import math
    points = []
    for i in range(32):
        angle = i * math.pi * 2 / 32
        radius = 10.5 if (i // 2) % 2 == 0 else 7.8
        points.append((s(11 + radius * math.cos(angle)), s(11 + radius * math.sin(angle))))
    d.polygon(points, fill=255)
    d.ellipse((s(7.5), s(7.5), s(14.5), s(14.5)), fill=0)


def icon_speaker(d, s):
    """A speaker with two sound waves, for the cry"""
    d.polygon([(s(1.5), s(8)), (s(5.5), s(8)), (s(11), s(3)), (s(11), s(19)), (s(5.5), s(14)), (s(1.5), s(14))], fill=255)
    for r in (4, 8):
        d.arc((s(11 - r), s(11 - r), s(11 + r + 2), s(11 + r)), -50, 50, fill=255, width=s(1.8))


def icon_body(d, s):
    """Someone standing with arms out, for ANATOMY"""
    d.ellipse((s(8), s(0.5), s(14), s(6.5)), fill=255)
    d.rounded_rectangle((s(7.5), s(7.5), s(14.5), s(15)), s(2), fill=255)
    d.line([(s(2), s(9)), (s(7.5), s(9.5))], fill=255, width=s(2.2))
    d.line([(s(14.5), s(9.5)), (s(20), s(9))], fill=255, width=s(2.2))
    d.line([(s(9), s(14)), (s(8.5), s(21))], fill=255, width=s(2.6))
    d.line([(s(13), s(14)), (s(13.5), s(21))], fill=255, width=s(2.6))


def icon_leaf(d, s):
    """A leaf with its middle vein, for habitats"""
    d.polygon([(s(3), s(19)), (s(4), s(9)), (s(10), s(3.5)), (s(20), s(2)), (s(18.5), s(12)), (s(13), s(18)), (s(5), s(19))], fill=255)
    d.line([(s(3), s(19.5)), (s(15), s(7))], fill=0, width=s(1.6))


def icon_check(d, s):
    """A tick, for the Pokemon you've seen"""
    d.line([(s(2.5), s(12)), (s(8.5), s(18)), (s(19.5), s(4.5))], fill=255, width=s(3.4), joint="curve")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    fonts = Path(sys.argv[1])
    text = HEADER
    text += "".join(make_assets.make_font(name, width, fonts / file) for name, width, file in FONTS)
    icons = [icon for icon in make_assets.ICONS if icon[0] in USED_ICONS] + [
        ("LIST", 22, 22, icon_list), ("GEAR", 22, 22, icon_gear), ("SPEAKER", 22, 22, icon_speaker),
        ("BODY", 22, 22, icon_body), ("LEAF", 22, 22, icon_leaf), ("CHECK", 22, 22, icon_check)]
    text += "".join(make_assets.make_icon(*icon) for icon in icons)
    out = HERE / "source" / "Assets.h"
    out.write_text(text, encoding="utf-8")
    print("Wrote", out, f"({len(text) // 1024} KB)")


if __name__ == "__main__":
    main()
