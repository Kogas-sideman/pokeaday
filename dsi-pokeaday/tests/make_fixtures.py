"""Adds a small made-up moving sprite for #1 to the test card, so the DSi code can be tested reading one."""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))
import build_dsi  # noqa: E402
from test_build_dsi import MovingSprites  # noqa: E402

root = Path(sys.argv[1])
red, green, blue = (255, 0, 0, 255), (0, 255, 0, 255), (0, 0, 255, 255)
gif = MovingSprites.gif([red, green, blue], [100, 100, 200])
build_dsi.write_pack(build_dsi.pack_path(root, "anim", 0), {1: build_dsi.make_animation(gif)})
