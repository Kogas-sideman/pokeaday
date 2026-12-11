"""
build_habitats.py - makes resources/habitats.json: the biomes each Pokemon lives in.

Each Pokemon lives in one or two of 17 biomes, worked out like this:
  1. Every place in the games where you can catch Pokemon has a biome (biome_places.txt).
  2. A Pokemon takes the biomes of the places you catch it in the wild: its most common one, plus a
     second if that has at least a quarter as many catches. Surfing and fishing count as Water's edge
     (or Sea, out at sea), and Pokemon you meet flying count as Sky.
  3. Ultra Beasts, and legendaries you only ever meet once (box legendaries, roamers, events), are ???.
  4. A Pokemon you can't catch in the wild takes its evolution family's biomes.
  5. A Flying type (but not a Water type) with only one biome lives in the Sky too.
  6. Anything left (most of Gen 9, which has no catch data), any fixes, and regional forms (Alolan
     Vulpix...) are in biome_by_hand.txt, which wins over everything else.
The build stops, saying which ones, if a place has no biome or a Pokemon is left with none.

    python build_habitats.py               writes resources/habitats.json
    python build_habitats.py --why 25      shows how Pikachu got its biomes
    python build_habitats.py --new-places  lists places missing from biome_places.txt, with a guess
"""

import argparse
import json
import pickle
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parent                                       # the windows folder
LAST_POKEMON = 1025

# The 17 biomes, in the order the app shows them: (id, name)
BIOMES = [
    ("grassland", "Grassland"), ("forest", "Forest"), ("jungle", "Jungle"), ("swamp", "Swamp"),
    ("waters-edge", "Water's edge"), ("sea", "Sea"), ("deep-sea", "Deep sea"), ("cave", "Cave"),
    ("mountain", "Mountain"), ("snow", "Snow & ice"), ("desert", "Desert"), ("volcano", "Volcano"),
    ("rough-terrain", "Rough terrain"), ("sky", "Sky"), ("urban", "Urban"), ("area-zero", "Area Zero"),
    ("unknown", "???"),
]
BIOME_IDS = [b for b, _ in BIOMES]

ULTRA_BEASTS = {793, 794, 795, 796, 797, 798, 799, 803, 804, 805, 806}

# How you meet a Pokemon. These aren't the wild (raid dens hold Pokemon from anywhere): they don't count
# for a biome, and a legendary met
# only these ways is ???
NOT_WILD = {"gift", "gift-egg", "npc-trade", "dynamax-adventure", "max-raid", "pokemon-channel-pal", "pokemon-ranger",
            "pokemon-battle-revolution", "new-york-pokecenter-wish-eggs", "colosseum-bonus-disc-us",
            "colosseum-bonus-disc-jpn", "snag", "snag-rematch"}
# These are wild, but a legendary met only these ways (and the ways above) is still ???
MET_ONCE = {"static", "roaming-grass", "roaming-water"}
# Water and sky catches say more about the Pokemon than the place does
WATER = {"old-rod", "good-rod", "super-rod", "surf", "super-rod-spots", "surf-spots", "feebas-tile-fishing",
         "bubbling-spots", "sos-from-bubbling-spot", "overworld-water", "overworld-water-special",
         "wanderer-water", "chase-water", "roaming-water"}
SKY = {"overworld-flying", "overworld-flying-special", "sky-ambush"}

SECOND_BIOME = 0.25          # a second biome needs at least a quarter as many catches as the first


class BuildError(Exception):
    pass


@dataclass
class Species:
    number: int
    legendary: bool = False                                  # legendary or mythical
    family: list = field(default_factory=list)               # nearest evolution relatives first
    catches: list = field(default_factory=list)              # (place, method), one per game it's in
    forms: dict = field(default_factory=dict)                # form key -> its own catches
    types: list = field(default_factory=list)                # like ["normal", "flying"]


# ===================== THE TWO LISTS =====================

def _lines(text):
    for number, line in enumerate(text.splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if line:
            yield number, line


def read_places(text):
    """biome_places.txt: place|biome on each line"""
    places = {}
    for number, line in _lines(text):
        place, _, biome = line.partition("|")
        biome = biome.strip()
        if not place or biome not in BIOME_IDS or biome == "unknown":
            raise BuildError(f"biome_places.txt line {number}: '{line}' needs place|biome, and '{biome}' "
                             f"isn't one of: {', '.join(BIOME_IDS[:-1])}")
        places[place.strip()] = biome
    return places


def read_hand(text):
    """biome_by_hand.txt: number|biome or number|biome,biome on each line (a form's key works too)"""
    hand = {}
    for number, line in _lines(text):
        key, _, biomes = line.partition("|")
        biomes = [b.strip() for b in biomes.split(",") if b.strip()]
        ok = (key.strip().isdigit() and 1 <= len(biomes) <= 2 and all(b in BIOME_IDS for b in biomes)
              and ("unknown" not in biomes or len(biomes) == 1) and len(set(biomes)) == len(biomes))
        if not ok:
            raise BuildError(f"biome_by_hand.txt line {number}: '{line}' needs number|biome or "
                             f"number|biome,biome (??? on its own), using: {', '.join(BIOME_IDS)}")
        hand[int(key)] = biomes
    return hand


# ===================== WORKING THEM OUT =====================

def biome_of_catch(place, method, places):
    if method in SKY:
        return "sky"
    biome = places[place]
    if method in WATER and biome not in ("sea", "deep-sea"):
        return "waters-edge"
    return biome


def biomes_from_catches(catches, places):
    """The one or two biomes a list of wild catches points to (most common first)"""
    counts = {}
    for place, method in catches:
        if method in NOT_WILD:
            continue
        biome = biome_of_catch(place, method, places)
        counts[biome] = counts.get(biome, 0) + 1
    ranked = sorted(counts, key=lambda b: (-counts[b], BIOME_IDS.index(b)))
    if len(ranked) > 1 and counts[ranked[1]] >= SECOND_BIOME * counts[ranked[0]]:
        return ranked[:2]
    return ranked[:1]


def met_only_once(s):
    """A legendary you never meet in the wild proper: only once, roaming, as a gift or at an event"""
    return s.legendary and all(m in NOT_WILD or m in MET_ONCE for _, m in s.catches)


def check_places(everyone, places):
    missing = sorted({place for s in everyone.values()
                      for place, method in s.catches + [c for f in s.forms.values() for c in f]
                      if method not in NOT_WILD and place not in places})
    if missing:
        raise BuildError("These places need a biome in biome_places.txt:\n  " + "\n  ".join(missing)
                         + "\n(python build_habitats.py --new-places lists them with a guess)")


def assign(everyone, places, hand, why=None):
    """{"pokemon": {number: [biomes]}, "forms": {key: [biomes]}}. why: a dict to fill with the reasons."""
    check_places(everyone, places)
    why = why if why is not None else {}
    own = {n: biomes_from_catches(s.catches, places) for n, s in everyone.items()}
    result, left = {}, []
    for n, s in sorted(everyone.items()):
        if n in hand:
            result[n], why[n] = hand[n], "biome_by_hand.txt"
        elif n in ULTRA_BEASTS:
            result[n], why[n] = ["unknown"], "an Ultra Beast"
        elif met_only_once(s):
            result[n], why[n] = ["unknown"], "a legendary you only meet once, or at an event"
        elif own[n]:
            result[n], why[n] = own[n], f"caught in the wild: {s.catches}"
        else:
            relative = next((r for r in s.family if own.get(r) and not met_only_once(everyone[r])), None)
            if relative is None:
                left.append(n)
                continue
            result[n], why[n] = own[relative], f"no wild catches; its family member #{relative}'s"
        if (n not in hand and len(result[n]) == 1 and result[n] not in (["unknown"], ["sky"])
                and "flying" in s.types and "water" not in s.types):
            result[n], why[n] = result[n] + ["sky"], why[n] + ", and a Flying type"
    if left:
        raise BuildError(f"{len(left)} Pokemon have no biome yet. Add them to biome_by_hand.txt:\n  "
                         + ", ".join(str(n) for n in left))
    # Forms: only regional forms really live somewhere else, and they're sorted by hand
    forms = {}
    for n, s in everyone.items():
        for key in s.forms:
            if key in hand and hand[key] != result[n]:
                forms[key], why[key] = hand[key], "biome_by_hand.txt"
    return {"pokemon": result, "forms": forms}


def to_json(result):
    return {"biomes": [{"id": b, "name": name} for b, name in BIOMES],
            "pokemon": {str(n): b for n, b in sorted(result["pokemon"].items())},
            "forms": {str(k): b for k, b in sorted(result["forms"].items())}}


# ===================== DOWNLOADING =====================

def family_order(number, chain):
    """The species in an evolution chain, nearest first, pre-evolutions before evolutions"""
    links, todo = {}, [(chain, None)]
    while todo:
        node, parent = todo.pop()
        n = int(node["species"]["url"].rstrip("/").split("/")[-1])
        links.setdefault(n, [])
        if parent is not None:
            links[n].insert(0, parent)                       # the pre-evolution goes first
            links[parent].append(n)
        todo += [(child, n) for child in node["evolves_to"]]
    order, seen, queue = [], {number}, [number]
    while queue:
        n = queue.pop(0)
        for m in links.get(n, []):
            if m not in seen:
                seen.add(m)
                order.append(m)
                queue.append(m)
    return order


def download(cache=None):
    """Every Pokemon's species, catches and family, from PokeAPI's copy on GitHub"""
    sys.path.insert(0, str(PROJECT.parent / "esp32-pokedex"))
    import build_dex as dex                                  # its downloading and its page cache
    if cache and Path(cache).exists():
        dex.json_cache.update(pickle.loads(Path(cache).read_bytes()))
    with ThreadPoolExecutor(24) as pool:
        def get_all(paths):
            return dict(zip(paths, pool.map(dex.get_json, paths)))
        species = get_all([f"/api/v2/pokemon-species/{n}/" for n in range(1, LAST_POKEMON + 1)])
        varieties = [v["pokemon"]["url"] for s in species.values() for v in s["varieties"]]
        get_all([url.rstrip("/") + "/encounters/" for url in varieties])
        areas = {e["location_area"]["url"] for url in varieties
                 for e in dex.get_json(url.rstrip("/") + "/encounters/")}
        get_all(sorted(areas))
        get_all(sorted({s["evolution_chain"]["url"] for s in species.values() if s.get("evolution_chain")}))
    if cache:
        Path(cache).write_bytes(pickle.dumps(dex.json_cache))

    def catches_of(url):
        found = []
        for e in dex.get_json(url.rstrip("/") + "/encounters/"):
            place = dex.get_json(e["location_area"]["url"])["location"]["name"]
            for version in e["version_details"]:
                for method in {d["method"]["name"] for d in version["encounter_details"]}:
                    found.append((place, method))
        return found

    data = json.loads((PROJECT / "resources" / "dex.json").read_text(encoding="utf-8"))
    types = {p["id"]: p["forms"][0]["types"] for p in data["pokemon"]}
    form_keys = {f["key"] for p in data["pokemon"] for f in p["forms"]}       # only forms the app has
    everyone = {}
    for n in range(1, LAST_POKEMON + 1):
        s = species[f"/api/v2/pokemon-species/{n}/"]
        default = next(v for v in s["varieties"] if v["is_default"])
        family = family_order(n, dex.get_json(s["evolution_chain"]["url"])["chain"]) if s.get("evolution_chain") else []
        everyone[n] = Species(
            number=n, legendary=s["is_legendary"] or s["is_mythical"], family=family,
            catches=catches_of(default["pokemon"]["url"]),
            forms={int(v["pokemon"]["url"].rstrip("/").split("/")[-1]): catches_of(v["pokemon"]["url"])
                   for v in s["varieties"] if not v["is_default"]
                   and int(v["pokemon"]["url"].rstrip("/").split("/")[-1]) in form_keys},
            types=types[n])
    return everyone


# Guesses for new places, from words in their names. Checked by hand before they go in the list.
GUESSES = [("volcan", "volcano"), ("lava", "volcano"), ("magma", "volcano"), ("forest", "forest"),
           ("woods", "forest"), ("grove", "forest"), ("jungle", "jungle"), ("swamp", "swamp"),
           ("marsh", "swamp"), ("bog", "swamp"), ("cave", "cave"), ("cavern", "cave"), ("tunnel", "cave"),
           ("mine", "cave"), ("ruins", "cave"), ("chamber", "cave"), ("grotto", "cave"), ("hollow", "cave"),
           ("mt-", "mountain"), ("mount", "mountain"), ("peak", "mountain"), ("summit", "mountain"),
           ("snow", "snow"), ("ice", "snow"), ("frost", "snow"), ("glacier", "snow"), ("desert", "desert"),
           ("sand", "desert"), ("dune", "desert"), ("sea", "sea"), ("ocean", "sea"), ("island", "waters-edge"),
           ("beach", "waters-edge"), ("lake", "waters-edge"), ("river", "waters-edge"), ("pond", "waters-edge"),
           ("bay", "waters-edge"), ("city", "urban"), ("town", "urban"), ("tower", "urban"), ("plant", "urban"),
           ("building", "urban"), ("mansion", "urban"), ("garden", "grassland"), ("meadow", "grassland"),
           ("field", "grassland"), ("route", "grassland"), ("road", "grassland")]


def guess(place):
    return next((biome for word, biome in GUESSES if word in place), "grassland")


def main():
    parser = argparse.ArgumentParser(description="Makes resources/habitats.json")
    parser.add_argument("--why", type=int, help="show how one Pokemon (or form key) got its biomes")
    parser.add_argument("--new-places", action="store_true", help="list places missing from biome_places.txt")
    parser.add_argument("--cache", help="keep the downloaded pages in this file, to rerun quickly")
    args = parser.parse_args()
    try:
        places = read_places((HERE / "biome_places.txt").read_text(encoding="utf-8"))
        hand = read_hand((HERE / "biome_by_hand.txt").read_text(encoding="utf-8"))
        everyone = download(args.cache)
        if args.new_places:
            used = {p for s in everyone.values() for p, m in s.catches + [c for f in s.forms.values() for c in f]
                    if m not in NOT_WILD}
            for place in sorted(used - places.keys()):
                print(f"{place}|{guess(place)}")
            return
        why = {}
        result = assign(everyone, places, hand, why)
        if args.why:
            biomes = result["pokemon"].get(args.why) or result["forms"].get(args.why)
            print(f"#{args.why}: {biomes}, because it's {why.get(args.why)}")
            return
    except BuildError as problem:
        sys.exit(f"Stopped: {problem}")
    out = PROJECT / "resources" / "habitats.json"
    out.write_text(json.dumps(to_json(result), separators=(",", ":")), encoding="utf-8")
    sizes = {b: 0 for b in BIOME_IDS}
    for biomes in result["pokemon"].values():
        for b in biomes:
            sizes[b] += 1
    print(f"{len(result['pokemon'])} Pokemon and {len(result['forms'])} forms in {out}")
    print("  ".join(f"{name} {sizes[b]}" for b, name in BIOMES))


if __name__ == "__main__":
    main()
