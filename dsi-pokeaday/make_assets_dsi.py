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

FONTS = [            # name, letter width in pixels, file
    ("FONT_TINY", 6, "JetBrainsMono-Bold.ttf"),
    ("FONT_BODY", 7, "JetBrainsMono-SemiBold.ttf"),
    ("FONT_MEDIUM", 8, "JetBrainsMono-ExtraBold.ttf"),
    ("FONT_LARGE", 11, "JetBrainsMono-ExtraBold.ttf"),
]
USED_ICONS = ["DEX", "STATS", "EVO", "FORMS", "MORE", "LEFT", "RIGHT", "STAR", "PERSON"]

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


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    fonts = Path(sys.argv[1])
    text = HEADER
    text += "".join(make_assets.make_font(name, width, fonts / file) for name, width, file in FONTS)
    icons = [icon for icon in make_assets.ICONS if icon[0] in USED_ICONS] + [("LIST", 22, 22, icon_list)]
    text += "".join(make_assets.make_icon(*icon) for icon in icons)
    out = HERE / "source" / "Assets.h"
    out.write_text(text, encoding="utf-8")
    print("Wrote", out, f"({len(text) // 1024} KB)")


if __name__ == "__main__":
    main()
