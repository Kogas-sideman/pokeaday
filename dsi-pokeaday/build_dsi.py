"""
build_dsi.py - builds the SD card files for Poke-A-Day on the DSi.

It downloads the same data and art as the ESP32 version (it even uses its code, from
../esp32-pokedex/build_dex.py), then shrinks everything to fit the DSi's 256 x 192 screens.

    python build_dsi.py                    all 1025 Pokemon, with their forms
    python build_dsi.py --last 151         only the first 151
    python build_dsi.py --text             only redo the text (quick, after editing extras/)

Then copy the "pokeaday" folder from sd_card to the top level of the DSi's SD card.
You can stop it at any time (Ctrl+C) and run it again: finished groups are skipped.
Needs Python 3.9+ and three libraries:  python -m pip install requests pillow numpy

A DSi is slow at finding one file among thousands, so 100 Pokemon share one "pack" file.
A pack starts with a table that says where each item is:
    "PAD1", how many items, then for each item: its number, where it starts, how long it is
All numbers are 4 bytes, low byte first.
"""

import argparse
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "esp32-pokedex"))
import build_dex  # noqa: E402  (has to come after the line above)

ART_SIZE = 144           # big pictures are 144 x 144 pixels
MINI_SIZE = 40           # small ones, for lists, are 40 x 40
GROUP = 100              # how many Pokemon share a pack
STYLES = list(build_dex.IMAGE_SETS)      # art, art_s, pixel, pixel_s, home, home_s

# Letters that aren't plain ASCII. Our font has them at codes 128 and up.
LETTERS = {"é": 128, "É": 129, "♀": 130, "♂": 131, "°": 132}


# ===================== PICTURES =====================

def to_dsi_format(picture):
    """
    RGBA picture -> up to 256 colors, then which color each pixel has, then how solid it is.

    The file is: size, left, top, right, bottom (the part that isn't empty), 0, 0, 0   8 numbers
                 256 colors, 5 bits each of red, green and blue                        2 bytes each
                 the color number of every pixel                                       1 byte each
                 how solid every pixel is, 0 to 15                                     half a byte each
    """
    pixels = np.asarray(picture)
    size = picture.width
    alpha = np.rint(pixels[..., 3].astype(np.float32) * 15 / 255).astype(np.uint8)
    visible = alpha > 0

    # Pick the colors using only pixels you can see
    colors = pixels[..., :3][visible]
    if len(colors) == 0:
        colors = np.zeros((1, 3), np.uint8)
    strip = Image.fromarray(colors.reshape(1, -1, 3), "RGB")
    palette_picture = strip.quantize(256, method=Image.Quantize.MEDIANCUT, kmeans=1)
    palette = np.array(palette_picture.getpalette()[:768], np.uint8)
    palette = np.concatenate([palette, np.zeros(768 - len(palette), np.uint8)]).reshape(256, 3)
    five_bit = np.rint(palette.astype(np.float32) * 31 / 255).astype(np.uint16)

    numbers = np.zeros((size, size), np.uint8)
    numbers[visible] = np.asarray(palette_picture).reshape(-1)[:visible.sum()] if visible.any() else 0

    solid = np.argwhere(alpha >= 4)
    if len(solid):
        (top, left), (bottom, right) = solid.min(0), solid.max(0) + 1
    else:
        left, top, right, bottom = 0, 0, size, size

    flat = alpha.reshape(-1)
    return (struct.pack("<8H", size, left, top, right, bottom, 0, 0, 0)
            + (five_bit[:, 0] | five_bit[:, 1] << 5 | five_bit[:, 2] << 10).astype("<u2").tobytes()
            + numbers.tobytes()
            + (flat[0::2] | flat[1::2] << 4).tobytes())


def make_pictures(sprites):
    """Downloads one form's pictures. Returns {"art": bytes, ..., "mini": bytes}"""
    downloaded, result = {}, {}
    for style in STYLES:
        url = build_dex.find_image_url(sprites, style)
        if url is None:
            raise ValueError("no picture available")
        if url not in downloaded:
            downloaded[url] = build_dex.download(url)
        is_pixel_art = "/home/" not in url and "/official-artwork/" not in url
        result[style] = to_dsi_format(build_dex.fit_picture(downloaded[url], ART_SIZE, is_pixel_art))
        if style == "art":
            result["mini"] = to_dsi_format(build_dex.fit_picture(downloaded[url], MINI_SIZE, False))
    return result


# ===================== TEXT =====================

def encode(text):
    """Text -> bytes, with every letter exactly one byte"""
    return bytes(LETTERS.get(c, ord(c) if ord(c) < 127 else ord("?")) for c in text)


def make_text(data):
    """
    One Pokemon's details as lines. The first letter says what the line is, and tabs separate
    the parts, so the DSi can read it with hardly any code.
    """
    def line(*parts):
        return "\t".join(str(part).replace("\t", " ").replace("\n", " ") for part in parts)

    lines = [line("N", data["name"], data["genus"], data["rank"])]
    same_text = {}                                # games that share an entry are shown together
    for entry in data["entries"]:
        games = same_text.setdefault(entry["text"], [])
        if entry["game"] not in games:
            games.append(entry["game"])
    for text, games in same_text.items():
        lines.append(line("E", ",".join(games), text))
    for e in data["evolutions"]:
        lines.append(line("V", e["id"], e["from"], e["name"], e["how"]))
    for f in data["forms"]:
        lines.append(line("F", f["key"], f["label"], ",".join(f["types"]),
                          round(f["height_m"] * 10), round(f["weight_kg"] * 10),
                          *(f["stats"].get(stat, 0) for stat in ("hp", "atk", "def", "spa", "spd", "spe")),
                          ",".join(f["abilities"])))
    for d in data["debuts"]:
        lines.append(line("D", d.get("form", ""), d["where"], d["title"]))
    for t in data["trainers"]:
        lines.append(line("R", t["name"], t["role"]))
    return encode("\n".join(lines) + "\n")


def describe(pokemon_id):
    """All the facts about one Pokemon, plus where each form's pictures are"""
    species = build_dex.get_json(f"/api/v2/pokemon-species/{pokemon_id}/")
    forms = build_dex.list_forms(species)
    evolutions = []
    if species.get("evolution_chain"):
        chain = build_dex.get_json(species["evolution_chain"]["url"])["chain"]
        evolutions = build_dex.build_evolutions(chain)
    debuts, form_debuts, trainers = build_dex.read_extras()
    name = build_dex.english(species["names"], "name")
    data = {
        "name": name,
        "genus": build_dex.english(species["genera"], "genus"),
        "rank": "Mythical" if species["is_mythical"] else "Legendary" if species["is_legendary"] else "",
        "entries": [{"game": e["version"]["name"], "text": build_dex.clean_text(e["flavor_text"])}
                    for e in species["flavor_text_entries"] if e["language"]["name"] == "en"],
        "evolutions": evolutions,
        "debuts": debuts.get(pokemon_id, []) +
                  [{"form": label, **where} for label, where in form_debuts.get(pokemon_id, [])],
        "trainers": trainers.get(name, []),
        "forms": [form for form, sprites in forms],
    }
    return data, [(form["key"], sprites) for form, sprites in forms]


# ===================== FILES =====================

def write_pack(path, items):
    """items is {number: bytes}. The table is sorted, and every item starts on a multiple of 4."""
    header = 8 + 12 * len(items)
    table, parts = b"", []
    position = header
    for key in sorted(items):
        content = items[key] + b"\0" * (-len(items[key]) % 4)
        table += struct.pack("<3I", key, position, len(items[key]))
        parts.append(content)
        position += len(content)
    build_dex.save(path, b"PAD1" + struct.pack("<I", len(items)) + table + b"".join(parts))


def pack_path(root, kind, group):
    return root / kind / f"{group:02d}.pak"


def build_one(pokemon_id, text_only):
    data, pictures = describe(pokemon_id)
    made = {} if text_only else {key: make_pictures(sprites) for key, sprites in pictures}
    types = (data["forms"][0]["types"] + [""])[:2]
    index_line = encode(f"{pokemon_id},{data['name']},{types[0]},{types[1]}\n")
    return pokemon_id, make_text(data), index_line, made


def build_group(root, group, first, last, text_only, pool):
    """Builds the packs for up to 100 Pokemon"""
    ids = [i for i in range(group * GROUP, (group + 1) * GROUP) if first <= i <= last]
    done_file = root.parent / "progress" / f"{group:02d}.txt"
    done_mark = f"{ids[0]}-{ids[-1]}"
    if not text_only and done_file.exists() and done_file.read_text() == done_mark:
        print(f"#{ids[0]} to #{ids[-1]}: already done", flush=True)
        return

    texts, index_lines = {}, {}
    packs = {kind: {} for kind in STYLES + ["mini"]}
    for pokemon_id, text, index_line, made in pool.map(build_one, ids, [text_only] * len(ids)):
        texts[pokemon_id] = text
        index_lines[pokemon_id] = index_line
        for key, pictures in made.items():
            for kind, content in pictures.items():
                packs[kind][key] = content
    write_pack(pack_path(root, "text", group), texts)
    build_dex.save(root.parent / "progress" / f"{group:02d}.csv", b"".join(index_lines[i] for i in ids))
    if not text_only:
        for kind, items in packs.items():
            write_pack(pack_path(root, kind, group), items)
        build_dex.save(done_file, done_mark.encode())      # last, so it means "this group is finished"
    print(f"#{ids[0]} to #{ids[-1]}: done", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Build the SD card files for Poke-A-Day on the DSi.")
    parser.add_argument("--first", type=int, default=1)
    parser.add_argument("--last", type=int, default=build_dex.LAST_POKEMON)
    parser.add_argument("--out", type=Path, default=HERE / "sd_card")
    parser.add_argument("--jobs", type=int, default=8, help="how many to build at once")
    parser.add_argument("--text", action="store_true", help="only redo the text, not the pictures")
    args = parser.parse_args()
    if not 1 <= args.first <= args.last <= build_dex.LAST_POKEMON:
        parser.error(f"use numbers from 1 to {build_dex.LAST_POKEMON}, with --first no bigger than --last")

    root = args.out.resolve() / "pokeaday"
    failed = []
    with ProcessPoolExecutor(args.jobs) as pool:
        for group in range(args.first // GROUP, args.last // GROUP + 1):
            try:
                build_group(root, group, args.first, args.last, args.text, pool)
            except (build_dex.requests.RequestException, OSError, ValueError, KeyError) as error:
                failed.append(group)
                print(f"Group {group} FAILED: {error!r}", flush=True)

    index = b"".join(path.read_bytes() for path in sorted((root.parent / "progress").glob("*.csv")))
    build_dex.save(root / "index.csv", index)
    count = index.count(b"\n")
    print(f"\n{count} Pokemon ready in {root}")
    if failed:
        sys.exit("Some groups failed. Run the same command again to retry them.")


if __name__ == "__main__":
    main()
