"""
make_scenes_dsi.py - paints the 17 habitat scenes into scenes/<biome>.png for the DSi.

The scenes are the Windows version's (windows/qml/BiomeScene.qml): a sky, flat shapes for the land
and dots for suns, bubbles and stars, on a 1000 x 200 canvas. This reads them from that file, so the
two always match, and paints them at 256 x 144 for the DSi's top screen. You only need it when the
Windows scenes change. Needs Node (to read the scenes) and:  python -m pip install pillow

    python make_scenes_dsi.py
"""

import json
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
SCENE_QML = HERE.parent / "windows" / "qml" / "BiomeScene.qml"
FONT = HERE.parent / "windows" / "resources" / "fonts" / "JetBrainsMono-ExtraBold.ttf"
OUT = HERE / "scenes"
WIDTH, HEIGHT = 256, 144          # on the DSi
BIG = 4                           # painted 4 times bigger, then shrunk, for smooth edges


def read_scenes():
    """Runs the scenes' JavaScript with Node and returns them as plain data"""
    text = SCENE_QML.read_text(encoding="utf-8")
    helpers = text[text.index("    function "):text.index("    // Each scene")]
    start = text.index("readonly property var scenes: (") + len("readonly property var scenes: ")
    end = text.index("\n    })\n", start) + len("\n    })")
    script = helpers + "\nconst scenes = " + text[start:end] + ";\nconsole.log(JSON.stringify(scenes));\n"
    result = subprocess.run(["node", "-e", script], capture_output=True, text=True, check=True)
    return json.loads(result.stdout)


def color(hex_color, opacity=1.0):
    value = int(hex_color.lstrip("#"), 16)
    return (value >> 16, (value >> 8) & 255, value & 255, round(255 * opacity))


def paint(scene):
    w, h = WIDTH * BIG, HEIGHT * BIG
    sx, sy = w / 1000, h / 200                       # the canvas is stretched to fit, like on Windows
    dot_scale = (sx * sy) ** 0.5                     # but dots stay round

    picture = Image.new("RGBA", (w, h))
    top, bottom = color(scene["sky"][0]), color(scene["sky"][1])
    sky = ImageDraw.Draw(picture)
    for y in range(h):
        t = y / (h - 1)
        sky.line([(0, y), (w, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(top, bottom)))

    def dots(back):
        for d in scene["dots"]:
            if bool(d.get("back")) != back:
                continue
            layer = Image.new("RGBA", (w, h))
            x, y, r = d["x"] * sx, d["y"] * sy, d["r"] * dot_scale
            ImageDraw.Draw(layer).ellipse((x - r, y - r, x + r, y + r), fill=color(d["color"], d.get("opacity", 1)))
            picture.alpha_composite(layer)

    dots(back=True)                                  # glows behind the land
    land = ImageDraw.Draw(picture)
    for layer in scene["layers"]:
        for shape in layer["shapes"]:
            land.polygon([(x * sx, y * sy) for x, y in shape], fill=color(layer["color"]))
    dots(back=False)                                 # suns, bubbles, snow and stars in front
    if scene.get("mark"):
        font = ImageFont.truetype(str(FONT), round(h * 0.55))
        ImageDraw.Draw(picture).text((w / 2, h / 2), scene["mark"], font=font, fill=color("#C9B8FF"), anchor="mm")
    return picture.convert("RGB").resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)


def main():
    scenes = read_scenes()
    OUT.mkdir(exist_ok=True)
    for biome, scene in scenes.items():
        paint(scene).save(OUT / f"{biome}.png", optimize=True)
    print(f"Painted {len(scenes)} scenes into {OUT}")


if __name__ == "__main__":
    sys.exit(main())
