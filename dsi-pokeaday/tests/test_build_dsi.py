"""Tests for build_dsi.py. From the repo's top folder:  python -m unittest discover dsi-pokeaday/tests"""

import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import build_dsi  # noqa: E402


def lines_of(text_bytes):
    return text_bytes.decode("latin-1").split("\n")


class CardText(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dex, cls.habitats = build_dsi.load_windows_data()

    def text_for(self, pokemon_id):
        return lines_of(build_dsi.make_text_for(pokemon_id, self.dex, self.habitats))

    def test_text_has_anatomy(self):
        self.assertIn("A\tQuadruped\tYellow\tField,Fairy\t10\t4\tMedium Fast\t190\t0", self.text_for(25))

    def test_baby(self):
        line = [l for l in self.text_for(172) if l.startswith("A\t")][0]
        self.assertTrue(line.endswith("\t1"))

    def test_trainer_tags(self):
        text = self.text_for(25)
        self.assertIn("R\tRed\tKanto Champion\tKanto\tGame", text)
        self.assertIn("R\tAsh\tAnime hero\t\tAnime", text)

    def test_lives_in(self):
        self.assertIn("L\tarea-zero", self.text_for(984))

    def test_form_biomes(self):
        lines = [l for l in self.text_for(37) if l.startswith("H\t10103\t")]
        self.assertEqual(len(lines), 1)
        self.assertEqual(lines[0].split("\t")[2], ",".join(self.habitats["forms"]["10103"]))

    def test_habitats_file(self):
        lines = [l for l in lines_of(build_dsi.make_habitats(self.habitats, self.dex)) if l]
        self.assertEqual(len(lines), 17)
        parts = [l.split("\t") for l in lines]
        self.assertTrue(all(p[0] == "B" for p in parts))
        self.assertEqual(parts[0][1], "grassland")
        self.assertEqual(parts[-2][1:3], ["area-zero", "Area Zero"])
        self.assertEqual(len(parts[-2][3].split(",")), 20)
        self.assertEqual(parts[-1][1], "unknown")
        members = [m for p in parts for m in p[3].split(",")]
        self.assertIn("37:10103", members)
        self.assertIn("1", parts[0][3].split(","))

    def test_old_letters(self):
        self.assertEqual(build_dsi.encode("é"), bytes([128]))


class Scenes(unittest.TestCase):
    def test_scene_pack(self):
        dex, habitats = build_dsi.load_windows_data()
        items = build_dsi.make_scenes(habitats)
        self.assertEqual(sorted(items), list(range(17)))
        for content in items.values():
            width, height = struct.unpack("<2H", content[:4])
            self.assertEqual((width, height), (256, 144))
            self.assertEqual(len(content), 4 + 256 * 144 * 2)
            pixels = struct.unpack("<8H", content[4:20])
            self.assertTrue(all(p & 0x8000 for p in pixels))      # every pixel is shown

    def test_every_biome_has_a_scene(self):
        dex, habitats = build_dsi.load_windows_data()
        for biome in habitats["biomes"]:
            self.assertTrue((build_dsi.SCENES / f"{biome['id']}.png").exists(), biome["id"])


class Cries(unittest.TestCase):
    def test_sound_format(self):
        import io
        import numpy as np
        import soundfile
        t = np.arange(44100) / 44100
        tone = np.sin(2 * np.pi * 440 * t) * 0.3
        ogg = io.BytesIO()
        soundfile.write(ogg, np.stack([tone, tone], axis=1), 44100, format="OGG")
        sound = build_dsi.to_dsi_sound(ogg.getvalue())
        self.assertLessEqual(abs(len(sound) - 16364), 4)
        self.assertEqual(len(sound) % 4, 0)                      # the DSi plays whole words
        samples = np.frombuffer(sound, np.int8)
        self.assertGreater(samples.max(), 100)                   # made louder, to about 90%
        self.assertLessEqual(samples.max(), 127)

    def test_missing_cry_skipped(self):
        def not_there(url):
            raise FileNotFoundError(url)
        with mock.patch.object(build_dsi.build_dex, "download", not_there):
            self.assertEqual(build_dsi.make_cries(10103), {})

    def test_both_cries(self):
        import io
        import numpy as np
        import soundfile
        ogg = io.BytesIO()
        soundfile.write(ogg, np.zeros(4410) + 0.1, 44100, format="OGG")
        asked = []
        def fake(url):
            asked.append(url)
            return ogg.getvalue()
        with mock.patch.object(build_dsi.build_dex, "download", fake):
            made = build_dsi.make_cries(25)
        self.assertEqual(sorted(made), ["cries", "cries_old"])
        self.assertTrue(asked[0].endswith("/cries/pokemon/latest/25.ogg"))
        self.assertTrue(asked[1].endswith("/cries/pokemon/legacy/25.ogg"))


class MovingSprites(unittest.TestCase):
    @staticmethod
    def gif(frames, delays):
        import io
        from PIL import Image
        pictures = []
        for color in frames:
            picture = Image.new("RGBA", (20, 20), (0, 0, 0, 0))
            for x in range(4, 12):
                for y in range(6, 16):
                    picture.putpixel((x, y), color)
            pictures.append(picture)
        out = io.BytesIO()
        pictures[0].save(out, "GIF", save_all=True, append_images=pictures[1:], duration=delays, loop=0,
                         disposal=2, transparency=0)
        return out.getvalue()

    def test_anim_pack(self):
        red, green, blue = (255, 0, 0, 255), (0, 255, 0, 255), (0, 0, 255, 255)
        made = build_dsi.make_animation(self.gif([red, green, blue, green], [100, 100, 200, 100]))
        self.assertEqual(made[:4], b"ANI2")
        unique, steps, side = struct.unpack("<3H", made[4:10])
        self.assertEqual(unique, 3)                       # the second green is the same frame again
        self.assertEqual(steps, 4)
        self.assertEqual(side, 10)                        # cropped to the 8 x 10 that's drawn
        sequence = struct.unpack("<8H", made[12 + 512:12 + 512 + 16])
        self.assertEqual(sequence, (0, 100, 1, 100, 2, 200, 1, 100))

    def test_big_animation_shrinks(self):
        import io
        from PIL import Image
        big = Image.new("RGBA", (150, 150), (255, 0, 0, 255))
        out = io.BytesIO()
        big.save(out, "GIF", save_all=True, append_images=[big], duration=[100, 100])
        made = build_dsi.make_animation(out.getvalue())
        self.assertEqual(struct.unpack("<H", made[8:10])[0], 96)


class NoNetwork(unittest.TestCase):
    def test_text_needs_no_network(self):
        def refuse(*args, **kwargs):
            raise AssertionError("the text build went on the network")
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch("requests.get", refuse), mock.patch("requests.Session.get", refuse), \
                mock.patch.object(sys, "argv", ["build_dsi.py", "--text", "--ids", "1,2,3", "--out", folder, "--jobs", "1"]):
            build_dsi.main()
            root = Path(folder) / "pokeaday"
            self.assertEqual((root / "index.csv").read_bytes().count(b"\n"), 3)
            self.assertTrue((root / "text" / "00.pak").exists())
            self.assertTrue((root / "habitats.txt").exists())


if __name__ == "__main__":
    unittest.main()
