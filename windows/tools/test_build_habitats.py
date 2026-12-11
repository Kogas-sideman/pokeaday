"""
Tests for build_habitats.py, on small made-up data. No downloading.
Run them with:  python -m unittest discover windows/tools
"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_habitats as bh  # noqa: E402

PLACES = bh.read_places("""
# a comment
route-1|grassland
viridian-forest|forest
mt-moon|cave
sea-route-19|sea
""")


def species(number, catches=(), legendary=False, family=(), forms=None, types=("normal",)):
    return bh.Species(number=number, legendary=legendary, family=list(family), catches=list(catches),
                      forms=forms or {}, types=list(types))


def walk(place, times=1):
    return [(place, "walk")] * times


class CatchesTest(unittest.TestCase):
    def test_top_biome(self):
        self.assertEqual(bh.biomes_from_catches(walk("route-1", 5) + walk("viridian-forest"), PLACES),
                         ["grassland"])

    def test_second_biome_threshold(self):
        self.assertEqual(bh.biomes_from_catches(walk("route-1", 4) + walk("viridian-forest"), PLACES),
                         ["grassland", "forest"])
        self.assertEqual(bh.biomes_from_catches(walk("route-1", 5) + walk("viridian-forest"), PLACES),
                         ["grassland"])

    def test_surf_counts_as_waters_edge(self):
        self.assertEqual(bh.biomes_from_catches([("route-1", "surf"), ("route-1", "super-rod")], PLACES),
                         ["waters-edge"])
        self.assertEqual(bh.biomes_from_catches([("sea-route-19", "surf")], PLACES), ["sea"])

    def test_flying_counts_as_sky(self):
        self.assertEqual(bh.biomes_from_catches([("route-1", "overworld-flying")] * 3, PLACES), ["sky"])

    def test_raid_dens_dont_count(self):
        # Max Raid dens hold Pokemon that don't live there
        self.assertEqual(bh.biomes_from_catches([("sea-route-19", "max-raid")] * 9 + walk("route-1"), PLACES),
                         ["grassland"])

    def test_gifts_and_trades_dont_count(self):
        self.assertEqual(bh.biomes_from_catches([("mt-moon", "gift"), ("mt-moon", "npc-trade")], PLACES), [])


class AssignTest(unittest.TestCase):
    def test_unknown_rule(self):
        everyone = {
            150: species(150, [("mt-moon", "static")], legendary=True),         # met once: ???
            144: species(144, walk("mt-moon"), legendary=True),                 # really wild: a biome
            793: species(793, walk("viridian-forest")),                         # Ultra Beast: always ???
            151: species(151, legendary=True),                                  # event only: ???
        }
        result = bh.assign(everyone, PLACES, {})
        self.assertEqual(result["pokemon"][150], ["unknown"])
        self.assertEqual(result["pokemon"][144], ["cave"])
        self.assertEqual(result["pokemon"][793], ["unknown"])
        self.assertEqual(result["pokemon"][151], ["unknown"])

    def test_flying_gets_sky(self):
        everyone = {16: species(16, walk("route-1"), types=("normal", "flying")),           # Pidgey: + Sky
                    130: species(130, walk("route-1"), types=("water", "flying")),          # Gyarados: no
                    41: species(41, walk("mt-moon", 4) + walk("route-1"), types=("poison", "flying")),
                    1: species(1, walk("route-1"))}
        result = bh.assign(everyone, PLACES, bh.read_hand("41|cave"))
        self.assertEqual(result["pokemon"][16], ["grassland", "sky"])
        self.assertEqual(result["pokemon"][130], ["grassland"])
        self.assertEqual(result["pokemon"][41], ["cave"])           # the hand list isn't changed
        self.assertEqual(result["pokemon"][1], ["grassland"])

    def test_sky_not_twice(self):
        # Already in the Sky from flying catches: it isn't added again
        everyone = {18: species(18, [("route-1", "overworld-flying")] * 3, types=("normal", "flying"))}
        self.assertEqual(bh.assign(everyone, PLACES, {})["pokemon"][18], ["sky"])

    def test_family_fallback(self):
        everyone = {1: species(1, walk("viridian-forest"), family=[2]),
                    2: species(2, family=[1, 3]),
                    3: species(3, walk("mt-moon"), family=[2, 1])}
        self.assertEqual(bh.assign(everyone, PLACES, {})["pokemon"][2], ["forest"])   # nearest first

    def test_hand_list_wins(self):
        everyone = {1: species(1, walk("route-1"))}
        hand = bh.read_hand("1|cave,mountain")
        self.assertEqual(bh.assign(everyone, PLACES, hand)["pokemon"][1], ["cave", "mountain"])

    def test_hand_list_can_make_unknown(self):
        everyone = {1: species(1, walk("route-1"))}
        self.assertEqual(bh.assign(everyone, PLACES, bh.read_hand("1|unknown"))["pokemon"][1], ["unknown"])

    def test_missing_place_fails_by_name(self):
        everyone = {1: species(1, walk("mystery-place"))}
        with self.assertRaisesRegex(bh.BuildError, "mystery-place"):
            bh.assign(everyone, PLACES, {})

    def test_leftover_fails_by_name(self):
        everyone = {1: species(1, walk("route-1")), 906: species(906)}
        with self.assertRaisesRegex(bh.BuildError, "906"):
            bh.assign(everyone, PLACES, {})
        self.assertEqual(bh.assign(everyone, PLACES, bh.read_hand("906|grassland"))["pokemon"][906], ["grassland"])

    def test_forms_only_from_the_hand_list(self):
        # A form's own catches (raid dens, Gigantamax...) say little; regional forms are sorted by hand
        everyone = {37: species(37, walk("route-1"), forms={10103: walk("mt-moon"), 20037: walk("route-1")})}
        self.assertEqual(bh.assign(everyone, PLACES, {})["forms"], {})

    def test_hand_list_for_a_form(self):
        everyone = {37: species(37, walk("route-1"), forms={10103: []})}
        result = bh.assign(everyone, PLACES, bh.read_hand("10103|snow"))
        self.assertEqual(result["forms"], {10103: ["snow"]})


class FilesTest(unittest.TestCase):
    def test_bad_line_fails_by_line(self):
        with self.assertRaisesRegex(bh.BuildError, r"line 2.*lava"):
            bh.read_places("route-1|grassland\nmt-ember|lava\n")
        with self.assertRaisesRegex(bh.BuildError, "line 1"):
            bh.read_hand("just some words\n")
        with self.assertRaisesRegex(bh.BuildError, "line 1"):
            bh.read_hand("25|forest,urban,sky\n")                  # 3 is too many

    def test_unknown_is_alone(self):
        with self.assertRaisesRegex(bh.BuildError, "line 1"):
            bh.read_hand("5|unknown,cave\n")

    def test_seventeen_biomes(self):
        self.assertEqual(len(bh.BIOMES), 17)
        self.assertEqual(bh.BIOMES[0], ("grassland", "Grassland"))
        self.assertEqual(bh.BIOMES[-2], ("area-zero", "Area Zero"))     # the Paradox Pokemon's home
        self.assertEqual(bh.BIOMES[-1], ("unknown", "???"))

    def test_hand_can_say_area_zero(self):
        self.assertEqual(bh.read_hand("984|area-zero\n"), {984: ["area-zero"]})

    def test_output_shape(self):
        everyone = {1: species(1, walk("route-1"))}
        out = bh.to_json(bh.assign(everyone, PLACES, {}))
        self.assertEqual(out["biomes"][0], {"id": "grassland", "name": "Grassland"})
        self.assertEqual(out["pokemon"], {"1": ["grassland"]})
        self.assertEqual(out["forms"], {})


if __name__ == "__main__":
    unittest.main()
