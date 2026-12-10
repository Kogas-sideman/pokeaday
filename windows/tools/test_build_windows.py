"""
Tests for the parts of build_windows.py that turn PokeAPI's data into the app's. No downloading.
Run them with:  python -m unittest discover windows/tools
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_windows as bw  # noqa: E402


def fake_species(**changes):
    species = {
        "shape": {"name": "quadruped"}, "color": {"name": "green"},
        "egg_groups": [{"name": "monster"}, {"name": "plant"}],
        "hatch_counter": 20, "gender_rate": 1, "is_baby": False, "growth_rate": {"name": "medium-slow"}, "capture_rate": 45,
    }
    species.update(changes)
    return species


class AnatomyTest(unittest.TestCase):
    def test_anatomy_from_species(self):
        self.assertEqual(bw.anatomy(fake_species()), {
            "shape": "Quadruped", "color": "Green", "eggGroups": ["Monster", "Grass"], "eggCycles": 20,
            "female": 1, "growth": "Medium Slow", "catchRate": 45, "baby": False,
        })

    def test_baby(self):
        self.assertTrue(bw.anatomy(fake_species(is_baby=True))["baby"])

    def test_genderless(self):
        self.assertEqual(bw.anatomy(fake_species(gender_rate=-1))["female"], -1)

    def test_egg_group_names(self):
        groups = [{"name": n} for n in ("no-eggs", "water1", "ground", "humanshape", "indeterminate")]
        self.assertEqual(bw.anatomy(fake_species(egg_groups=groups))["eggGroups"],
                         ["Undiscovered", "Water 1", "Field", "Human-Like", "Amorphous"])

    def test_missing_shape_and_color(self):
        a = bw.anatomy(fake_species(shape=None, color=None))
        self.assertEqual((a["shape"], a["color"]), ("", ""))

    def test_friendly_shapes(self):
        self.assertEqual(bw.anatomy(fake_species(shape={"name": "armor"}))["shape"], "Armored")
        self.assertEqual(bw.anatomy(fake_species(shape={"name": "bug-wings"}))["shape"], "Winged insect")


class TrainerTagsTest(unittest.TestCase):
    def test_trainer_tags(self):
        self.assertEqual(bw.trainer_tags("Misty", "Cerulean Gym Leader"), {"region": "Kanto", "source": "Game"})
        self.assertEqual(bw.trainer_tags("Ash", "Anime hero"), {"region": "", "source": "Anime"})
        self.assertEqual(bw.trainer_tags("Liko", "Horizons hero"), {"region": "Paldea", "source": "Anime"})
        self.assertEqual(bw.trainer_tags("Iris", "Unova Champion"), {"region": "Unova", "source": "Game"})
        self.assertEqual(bw.trainer_tags("Kieran", "Blueberry Champion"), {"region": "Unova", "source": "Game"})
        self.assertEqual(bw.trainer_tags("Jessie", "Team Rocket"), {"region": "", "source": "Anime"})
        self.assertEqual(bw.trainer_tags("Giovanni", "Team Rocket Boss"), {"region": "Kanto", "source": "Game"})
        self.assertEqual(bw.trainer_tags("Klara", "Isle of Armor rival"), {"region": "Galar", "source": "Game"})

    def test_every_gym_town_has_a_region(self):
        roles = {role for _, role in bw.all_trainer_roles()}
        towns = [r for r in roles if r.endswith("Gym Leader") or r.endswith("Gym Leaders")]
        self.assertTrue(towns)
        for role in towns:
            if role.startswith("Former"):
                continue
            self.assertNotEqual(bw.trainer_tags("x", role)["region"], "", role)


if __name__ == "__main__":
    unittest.main()
