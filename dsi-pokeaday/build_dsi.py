"""
build_dsi.py - builds the SD card files for Poke-A-Day on the DSi.

The facts come from the Windows version's files (../windows/resources/dex.json and habitats.json),
so both show exactly the same. Only the pictures are downloaded, from PokeAPI's sprites on GitHub
(using ../esp32-pokedex/build_dex.py), then shrunk to fit the DSi's 256 x 192 screens.

    python build_dsi.py                    all 1025 Pokemon, with their forms
    python build_dsi.py --last 151         only the first 151
    python build_dsi.py --ids 1,25,150     only these
    python build_dsi.py --text             only redo the text (quick, needs no internet)

Then copy the "pokeaday" folder from sd_card to the top level of the DSi's SD card.
You can stop it at any time (Ctrl+C) and run it again: finished groups are skipped.
Needs Python 3.9+ and four libraries:  python -m pip install requests pillow numpy soundfile

A DSi is slow at finding one file among thousands, so 100 Pokemon share one "pack" file.
A pack starts with a table that says where each item is:
    "PAD1", how many items, then for each item: its number, where it starts, how long it is
All numbers are 4 bytes, low byte first.
"""

import argparse
import functools
import json
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
WINDOWS_DATA = HERE.parent / "windows" / "resources"
SCENES = HERE / "scenes"                 # the habitat pictures, painted by make_scenes_dsi.py
sys.path.insert(0, str(HERE.parent / "esp32-pokedex"))
import build_dex  # noqa: E402  (has to come after the line above)

ART_SIZE = 144           # big pictures are 144 x 144 pixels
MINI_SIZE = 40           # small ones, for lists, are 40 x 40
GROUP = 100              # how many Pokemon share a pack
STYLES = list(build_dex.IMAGE_SETS)      # art, art_s, pixel, pixel_s, home, home_s

# Letters that aren't plain ASCII. Our font has them at codes 128 and up.
LETTERS = {"é": 128, "É": 129, "♀": 130, "♂": 131, "°": 132, "·": 133}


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


def make_pictures(form):
    """Downloads one form's pictures. Returns {"art": bytes, ..., "mini": bytes}"""
    downloaded, result = {}, {}
    sprites = read_dex_file()["sprites"]          # where the pictures are on the internet
    for style in STYLES:
        if style not in form["pictures"]:
            raise ValueError(f"no {style} picture for {form['key']}")
        url = sprites + form["pictures"][style]
        if url not in downloaded:
            downloaded[url] = build_dex.download(url)
        is_pixel_art = "/home/" not in url and "/official-artwork/" not in url
        result[style] = to_dsi_format(build_dex.fit_picture(downloaded[url], ART_SIZE, is_pixel_art))
        if style == "art":
            result["mini"] = to_dsi_format(build_dex.fit_picture(downloaded[url], MINI_SIZE, False))
    return result


def to_screen_colors(picture):
    """
    An RGB picture -> the DSi's own colors, 2 bytes a pixel, after "width, height".
    Neighbouring pixels are nudged by different amounts, so smooth skies don't get stripes.
    """
    nudge = np.array([[0, 4, 1, 5], [6, 2, 7, 3], [1, 5, 0, 4], [7, 3, 6, 2]], np.int32)
    pixels = np.asarray(picture.convert("RGB")).astype(np.int32)
    h, w = pixels.shape[:2]
    pixels = np.minimum(255, pixels + np.tile(nudge, (h // 4 + 1, w // 4 + 1))[:h, :w, None])
    five = pixels >> 3
    colors = (0x8000 | five[..., 0] | five[..., 1] << 5 | five[..., 2] << 10).astype("<u2")
    return struct.pack("<2H", w, h) + colors.tobytes()


def make_scenes(habitats):
    """The habitat scenes, in the biomes' order: {biome number: picture}"""
    return {i: to_screen_colors(Image.open(SCENES / f"{biome['id']}.png"))
            for i, biome in enumerate(habitats["biomes"])}


# ===================== MOVING SPRITES =====================

ANIM_MAX = 96                    # animations are at most this big (they're drawn half as big again)


def make_animation(gif_bytes):
    """
    A moving pixel sprite (a GIF) -> the DSi's own format. Pixel art has few colors, pixels that are
    either there or not, lots of empty space and frames that repeat, so this keeps it small:

        "ANI2", how many different frames, how many steps, size, 0              2 bytes each
        256 colors (color 0 is "nothing")                                        2 bytes each
        the steps: which frame, for how many milliseconds                        2 + 2 bytes each
        where each frame starts, counted from "ANI2"                             4 bytes each
        each frame, row by row: how many pieces, then for each piece how many
        empty pixels before it, how many pixels it has, and their colors        1 byte each

    The frames are cut down to the box the animation moves in, made square, with the feet at the bottom.
    """
    import io
    from PIL import ImageSequence
    gif = Image.open(io.BytesIO(gif_bytes))
    frames, delays = [], []
    for frame in ImageSequence.Iterator(gif):
        frames.append(frame.convert("RGBA"))
        delays.append(max(20, frame.info.get("duration") or 100))

    boxes = [f.getchannel("A").point(lambda a: 255 if a >= 128 else 0).getbbox() for f in frames]
    boxes = [b for b in boxes if b] or [(0, 0, 1, 1)]
    left, top = min(b[0] for b in boxes), min(b[1] for b in boxes)
    right, bottom = max(b[2] for b in boxes), max(b[3] for b in boxes)
    side = max(right - left, bottom - top)
    squares = []
    for f in frames:
        square = Image.new("RGBA", (side, side))
        square.paste(f.crop((left, top, right, bottom)), ((side - (right - left)) // 2, side - (bottom - top)))
        if side > ANIM_MAX:
            square = square.resize((ANIM_MAX, ANIM_MAX), Image.Resampling.NEAREST)
        squares.append(np.asarray(square))
    side = min(side, ANIM_MAX)

    # One palette for every frame: color 0 means nothing's there
    stack = np.stack(squares)
    shown = stack[..., 3] >= 128
    colors = stack[..., :3][shown]
    if len(colors) == 0:
        colors = np.zeros((1, 3), np.uint8)
    unique_colors = np.unique(colors.reshape(-1, 3), axis=0)
    if len(unique_colors) <= 255:
        palette = unique_colors
        lookup = {tuple(c): i + 1 for i, c in enumerate(palette)}
        numbers = np.zeros(stack.shape[:3], np.uint8)
        for (z, y, x) in zip(*np.nonzero(shown)):
            numbers[z, y, x] = lookup[tuple(stack[z, y, x, :3])]
    else:
        strip = Image.fromarray(colors.reshape(1, -1, 3), "RGB").quantize(255, method=Image.Quantize.MEDIANCUT)
        palette = np.array(strip.getpalette()[:255 * 3], np.uint8).reshape(-1, 3)
        numbers = np.zeros(stack.shape[:3], np.uint8)
        numbers[shown] = np.asarray(strip).reshape(-1) + 1
    five = np.zeros((256, 3), np.uint16)
    five[1:len(palette) + 1] = palette.astype(np.uint16) >> 3
    palette_bytes = (0x8000 | five[:, 0] | five[:, 1] << 5 | five[:, 2] << 10).astype("<u2").tobytes()

    # Each different frame once
    unique, sequence = [], []
    for z in range(len(numbers)):
        key = numbers[z].tobytes()
        if key not in unique:
            unique.append(key)
        sequence.append((unique.index(key), min(65535, delays[z])))

    def encode(frame):
        rows = np.frombuffer(frame, np.uint8).reshape(side, side)
        out = bytearray()
        for row in rows:
            pieces, x = [], 0
            while x < side:
                start = x
                while x < side and row[x] == 0:
                    x += 1
                skip = x - start
                begin = x
                while x < side and row[x] != 0:
                    x += 1
                if x > begin:
                    pieces.append((skip, row[begin:x]))
            out.append(len(pieces))
            for skip, pixels in pieces:
                out += bytes([skip, len(pixels)]) + pixels.tobytes()
        return bytes(out)

    encoded = [encode(f) for f in unique]
    head = b"ANI2" + struct.pack("<4H", len(unique), len(sequence), side, 0) + palette_bytes
    head += b"".join(struct.pack("<2H", f, d) for f, d in sequence)
    start = len(head) + 4 * len(encoded)
    offsets = []
    for frame in encoded:
        offsets.append(start)
        start += len(frame)
    return head + struct.pack(f"<{len(encoded)}I", *offsets) + b"".join(encoded)


def make_animations(form):
    """A form's moving sprites: {"anim": ..., "anim_s": ...}, for the ones it has"""
    made = {}
    sprites = read_dex_file()["sprites"]
    for kind in ("anim", "anim_s"):
        if kind in form["pictures"]:
            try:
                made[kind] = make_animation(build_dex.download(sprites + form["pictures"][kind]))
            except FileNotFoundError:
                pass
    return made


# ===================== CRIES =====================

CRIES = "https://raw.githubusercontent.com/PokeAPI/cries/main/cries/pokemon/"
CRY_RATE = 16364                 # samples a second on the DSi (Cries.h says the same)


def to_dsi_sound(ogg_bytes):
    """
    An OGG cry -> what the DSi plays: one channel, CRY_RATE samples a second, each a signed byte
    (-128 to 127), made as loud as it can go without crackling. A multiple of 4 bytes long.
    """
    import io
    import soundfile
    samples, rate = soundfile.read(io.BytesIO(ogg_bytes), dtype="float32", always_2d=True)
    mono = samples.mean(axis=1)
    count = max(1, round(len(mono) * CRY_RATE / rate))
    resampled = np.interp(np.arange(count) * rate / CRY_RATE, np.arange(len(mono)), mono)
    peak = float(np.abs(resampled).max()) or 1.0
    sound = np.clip(np.rint(resampled / peak * 0.9 * 127), -128, 127).astype(np.int8)
    return sound.tobytes() + b"\0" * (-len(sound) % 4)


def make_cries(key):
    """A form's cries: {"cries": the new one, "cries_old": the Game Boy one}. Missing ones are left out."""
    made = {}
    for kind, folder in (("cries", "latest"), ("cries_old", "legacy")):
        try:
            made[kind] = to_dsi_sound(build_dex.download(f"{CRIES}{folder}/{key}.ogg"))
        except FileNotFoundError:
            pass                         # not every Pokemon has one (most have no Game Boy cry)
    return made


# ===================== TEXT =====================

def encode(text):
    """Text -> bytes, with every letter exactly one byte"""
    return bytes(LETTERS.get(c, ord(c) if ord(c) < 127 else ord("?")) for c in text)


# The Windows version's data, read once
@functools.lru_cache(maxsize=None)
def read_dex_file():
    return json.loads((WINDOWS_DATA / "dex.json").read_text(encoding="utf-8"))


@functools.lru_cache(maxsize=None)
def load_windows_data():
    """Returns ({dex number: Pokemon}, habitats)"""
    habitats = json.loads((WINDOWS_DATA / "habitats.json").read_text(encoding="utf-8"))
    return {p["id"]: p for p in read_dex_file()["pokemon"]}, habitats


def make_text(data, lives_in, form_biomes):
    """
    One Pokemon's details as lines. The first letter says what the line is, and tabs separate
    the parts, so the DSi can read it with hardly any code.

        N  name, category, Legendary/Mythical      E  the games, the entry
        V  evolution: number, from, name, how       F  a form: key, label, types, size, stats, abilities
        D  anime debut: form, where, title          R  trainer: name, role, region, Game or Anime
        A  anatomy: shape, color, egg groups, egg cycles, female (in eighths, -1 none), growth,
           catch rate, baby (1 or 0)
        L  the biomes it lives in                    H  a form that lives somewhere else: key, biomes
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
                          *(list(f["stats"]) + [0] * 6)[:6], ",".join(f["abilities"])))
    for d in data["debuts"]:
        lines.append(line("D", d.get("form", ""), d["where"], d["title"]))
    for t in data["trainers"]:
        lines.append(line("R", t["name"], t["role"], t.get("region", ""), t.get("source", "")))
    body = data.get("anatomy")
    if body:
        def value(key):
            return "" if body.get(key) is None else body[key]
        lines.append(line("A", value("shape"), value("color"), ",".join(body.get("eggGroups") or []),
                          value("eggCycles"), value("female"), value("growth"), value("catchRate"),
                          1 if body.get("baby") else 0))
    if lives_in:
        lines.append(line("L", ",".join(lives_in)))
    for key, biomes in form_biomes.items():
        lines.append(line("H", key, ",".join(biomes)))
    return encode("\n".join(lines) + "\n")


def make_text_for(pokemon_id, dex, habitats):
    """make_text for one dex number, with its biomes and its forms' own biomes"""
    data = dex[pokemon_id]
    forms = habitats["forms"]
    form_biomes = {f["key"]: forms[str(f["key"])] for f in data["forms"][1:] if str(f["key"]) in forms}
    return make_text(data, habitats["pokemon"].get(str(pokemon_id), []), form_biomes)


def make_habitats(habitats, dex):
    """
    habitats.txt: one line per biome, "B", its id, its name, then who lives there: a dex number, or
    number:form key for a form that lives there on its own (37:10103 is Alolan Vulpix). In dex order,
    like the Windows version.
    """
    lines = []
    for biome in habitats["biomes"]:
        members = []
        for pokemon_id in sorted(dex):
            forms = dex[pokemon_id]["forms"]
            if biome["id"] in habitats["pokemon"].get(str(pokemon_id), []):
                members.append(str(pokemon_id))
            for form in forms[1:]:
                if biome["id"] in habitats["forms"].get(str(form["key"]), []):
                    members.append(f"{pokemon_id}:{form['key']}")
        lines.append("\t".join(["B", biome["id"], biome["name"], ",".join(members)]))
    return encode("\n".join(lines) + "\n")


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
    dex, habitats = load_windows_data()
    data = dex[pokemon_id]
    made = {} if text_only else {form["key"]: {**make_pictures(form), **make_cries(form["key"]),
                                               **make_animations(form)} for form in data["forms"]}
    types = (data["forms"][0]["types"] + [""])[:2]
    index_line = encode(f"{pokemon_id},{data['name']},{types[0]},{types[1]}\n")
    return pokemon_id, make_text_for(pokemon_id, dex, habitats), index_line, made


def build_group(root, group, wanted, text_only, pool):
    """Builds the packs for up to 100 Pokemon (the wanted ones in this group)"""
    ids = [i for i in range(group * GROUP, (group + 1) * GROUP) if i in wanted]
    done_file = root.parent / "progress" / f"{group:02d}.txt"
    done_mark = f"{ids[0]}-{ids[-1]}"
    if not text_only and done_file.exists() and done_file.read_text() == done_mark:
        print(f"#{ids[0]} to #{ids[-1]}: already done", flush=True)
        return

    texts, index_lines = {}, {}
    packs = {kind: {} for kind in STYLES + ["mini", "cries", "cries_old", "anim", "anim_s"]}
    run = pool.map if pool else map
    for pokemon_id, text, index_line, made in run(build_one, ids, [text_only] * len(ids)):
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
    parser.add_argument("--last", type=int, default=0, help="(default: the last one)")
    parser.add_argument("--ids", help="only these dex numbers, like 1,25,150")
    parser.add_argument("--out", type=Path, default=HERE / "sd_card")
    parser.add_argument("--jobs", type=int, default=8, help="how many to build at once")
    parser.add_argument("--text", action="store_true", help="only redo the text, not the pictures")
    args = parser.parse_args()
    dex, habitats = load_windows_data()
    last_pokemon = max(dex)
    if args.ids:
        try:
            wanted = {int(n) for n in args.ids.split(",")}
        except ValueError:
            parser.error("--ids takes dex numbers separated by commas, like 1,25,150")
    else:
        last = args.last or last_pokemon
        if not 1 <= args.first <= last <= last_pokemon:
            parser.error(f"use numbers from 1 to {last_pokemon}, with --first no bigger than --last")
        wanted = set(range(args.first, last + 1))
    if not wanted <= set(dex):
        parser.error(f"these aren't in the Windows data: {sorted(wanted - set(dex))}")

    root = args.out.resolve() / "pokeaday"
    failed = []
    pool = ProcessPoolExecutor(args.jobs) if args.jobs > 1 else None
    try:
        for group in sorted({i // GROUP for i in wanted}):
            try:
                build_group(root, group, wanted, args.text, pool)
            except (build_dex.requests.RequestException, OSError, ValueError, KeyError) as error:
                failed.append(group)
                print(f"Group {group} FAILED: {error!r}", flush=True)
    finally:
        if pool:
            pool.shutdown()

    index = b"".join(path.read_bytes() for path in sorted((root.parent / "progress").glob("*.csv")))
    build_dex.save(root / "index.csv", index)
    build_dex.save(root / "habitats.txt", make_habitats(habitats, dex))
    write_pack(pack_path(root, "scenes", 0), make_scenes(habitats))
    count = index.count(b"\n")
    print(f"\n{count} Pokemon ready in {root}")
    if failed:
        sys.exit("Some groups failed. Run the same command again to retry them.")


if __name__ == "__main__":
    main()
