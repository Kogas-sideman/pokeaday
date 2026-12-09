"""
build_dex.py - builds the SD card files for the ESP32-S3 Pokedex.

It downloads Pokemon data and art once, on your PC, and shrinks it into small
files that the ESP32 can read straight off a microSD card with no Wi-Fi.

    python build_dex.py                    all 1025 Pokemon, with their forms
    python build_dex.py --last 151         only the first 151
    python build_dex.py --text             only rewrite the text (quick, after editing extras/)
    python build_dex.py --preview 25       turn #25's files back into a PNG to look at

You can stop it at any time (Ctrl+C) and run it again: finished Pokemon are skipped.
Needs Python 3.9+ and three libraries:  python -m pip install requests pillow numpy

The anime debuts and notable trainers come from the two text files in extras/.
"""

import argparse
import io
import json
import os
import re
import struct
import sys
import time
import unicodedata
from concurrent.futures import ProcessPoolExecutor, as_completed
from pathlib import Path

import numpy as np
import requests
from PIL import Image

# ===================== SETTINGS =====================

# PokeAPI's own copy of its data on GitHub. Same JSON as pokeapi.co.
API = "https://raw.githubusercontent.com/PokeAPI/api-data/master/data"

VERSION = 3                  # goes up when the files change, so old ones get rebuilt
IMAGE_SIZE = 240             # big pictures are 240 x 240 pixels
MINI_SIZE = 72               # small ones, for lists, are 72 x 72
LAST_POKEMON = 1025
EXTRAS = Path(__file__).resolve().parent / "extras"

# folder name on the card -> where that picture's URL sits in the JSON
IMAGE_SETS = {
    "pixel":   ("front_default",),
    "pixel_s": ("front_shiny",),
    "art":     ("other", "official-artwork", "front_default"),
    "art_s":   ("other", "official-artwork", "front_shiny"),
    "home":    ("other", "home", "front_default"),
    "home_s":  ("other", "home", "front_shiny"),
}

# Animated battle sprites in the style of Black and White, for the Nintendo DS. Newer Pokemon
# weren't in those games, so fans drew theirs to match.
ANIMATED = ("https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon"
            "/versions/generation-v/black-white/animated")
ANIMATION_SETS = {"anim": "", "anim_s": "/shiny"}          # folder on the card -> folder online
STILL_SETS = ("pixel", "pixel_s")                          # only needed if there's no animation

# How long the ESP32 takes to send one pixel to the screen, in milliseconds
PIXEL_MS = 0.00303

# PokeAPI's stat names -> the short names Poke-A-Day uses
STAT_NAMES = {
    "hp": "hp", "attack": "atk", "defense": "def",
    "special-attack": "spa", "special-defense": "spd", "speed": "spe",
}

# ===================== DOWNLOADING =====================

session = requests.Session()
json_cache = {}   # so shared pages (like evolution chains) download only once


def download(url):
    """Download a URL and return its bytes. Tries 4 times before giving up."""
    for attempt in range(4):
        try:
            reply = session.get(url, timeout=30)
            if reply.status_code == 404:
                raise FileNotFoundError(url)      # retrying won't help
            reply.raise_for_status()
            return reply.content
        except requests.RequestException:
            if attempt == 3:
                raise
            time.sleep(2 ** attempt)              # wait 1 s, then 2 s, then 4 s


def get_json(path):
    """Fetch one API page, for example get_json("/api/v2/pokemon/25/")."""
    if path not in json_cache:
        json_cache[path] = json.loads(download(f"{API}{path}index.json"))
    return json_cache[path]


def id_from_url(url):
    """'/api/v2/pokemon-species/25/' -> 25"""
    return int(url.rstrip("/").split("/")[-1])


# ===================== TEXT =====================

REPLACEMENTS = {
    "‘": "'", "’": "'", "“": '"', "”": '"',
    "–": "-", "—": "-", "−": "-", "…": "...", "×": "x", " ": " ",
}
# The ESP32's font has these besides plain ASCII
EXTRA_LETTERS = "éÉ♀♂°"


def clean_text(text):
    """Tidy up text and keep only the characters the ESP32's font can draw."""
    text = re.sub("­\\s*", "", text)         # hidden hyphen: word split over 2 lines
    text = re.sub(r"(?<=\w)-[\n\f]", "-", text)   # real hyphen at the end of a line
    for old, new in REPLACEMENTS.items():
        text = text.replace(old, new)
    result = ""
    for letter in unicodedata.normalize("NFC", text):
        if letter in EXTRA_LETTERS:
            result += letter
        else:                                     # other accents: keep just the plain letter
            plain = unicodedata.normalize("NFKD", letter)
            result += plain.encode("ascii", "ignore").decode("ascii")
    return re.sub(r"\s+", " ", result).strip()


def english(items, field):
    """Find the English version in a PokeAPI list of translations."""
    for item in items:
        if item["language"]["name"] == "en":
            return clean_text(item[field])
    return ""


def species_name(pokemon_id):
    species = get_json(f"/api/v2/pokemon-species/{pokemon_id}/")
    return english(species["names"], "name") or species["name"].title()


def title_case(slug):
    """'thunder-stone' -> 'Thunder Stone'"""
    special = {"kings-rock": "King's Rock", "up-grade": "Up-Grade", "farfetchd": "Farfetch'd"}
    title = special.get(slug) or slug.replace("-", " ").title()
    return re.sub(r" (Of|The|And|In) ", lambda word: word[0].lower(), title)


# ===================== EVOLUTIONS =====================

def describe_evolution(d):
    """Turn one evolution rule into a short label, or "" if there's nothing to say."""
    trigger = (d.get("trigger") or {}).get("name", "")

    def name(key):
        return title_case(d[key]["name"]) if d.get(key) else ""

    parts = []
    if d.get("item"):
        parts.append(name("item"))
    elif trigger == "trade":
        parts.append("Trade")
    elif d.get("min_level"):
        parts.append(f"Lv. {d['min_level']}")
    elif d.get("min_happiness") or d.get("min_affection"):
        parts.append("Friendship")
    elif d.get("min_beauty"):
        parts.append("High Beauty")
    elif d.get("min_steps"):
        parts.append(f"Walk {d['min_steps']} steps")
    elif d.get("used_move"):
        parts.append(f"Use {name('used_move')} {d.get('min_move_count') or ''}x".replace(" x", ""))
    elif d.get("min_damage_taken"):
        parts.append(f"Take {d['min_damage_taken']} damage")
    elif trigger == "shed":
        parts.append("Extra after Lv. 20")
    elif d.get("near_special_rock"):
        parts.append("Near a special rock")
    elif d.get("location"):
        parts.append("At " + name("location"))

    if d.get("held_item"):
        parts.append("holding " + name("held_item"))
    if d.get("trade_species"):
        parts.append("for " + name("trade_species"))
    if d.get("known_move"):
        parts.append("knowing " + name("known_move"))
    if d.get("known_move_type"):
        parts.append(f"+ {name('known_move_type')} move")
    if d.get("party_species"):
        parts.append(f"with {name('party_species')}")
    if d.get("party_type"):
        parts.append(f"with a {name('party_type')} type")
    if d.get("time_of_day"):
        parts.append({"day": "by day", "night": "at night", "dusk": "at dusk",
                      "full-moon": "at full moon"}.get(d["time_of_day"], d["time_of_day"]))
    if d.get("needs_overworld_rain"):
        parts.append("in the rain")
    if d.get("turn_upside_down"):
        parts.append("upside down")
    if d.get("gender"):
        parts.append({1: "(female)", 2: "(male)"}.get(d["gender"], ""))
    if d.get("relative_physical_stats") is not None:
        parts.append({1: "Atk > Def", 0: "Atk = Def", -1: "Atk < Def"}[d["relative_physical_stats"]])
    if d.get("needs_multiplayer"):
        parts.append("with a friend")
    text = " ".join(part for part in parts if part)
    return text[:1].upper() + text[1:]


def best_evolution(details):
    """PokeAPI lists every way in every game. Pick the main one."""
    def score(d):
        regional = bool(d.get("region")) or any(
            word in ((d.get("required_pokemon_form") or {}).get("name", ""))
            for word in ("-alola", "-galar", "-hisui", "-paldea"))
        return (regional, not d.get("is_default"))
    labels = [describe_evolution(d) for d in sorted(details, key=score)]
    return next((label for label in labels if label), "Special")


# A few that PokeAPI's data can't describe
EVOLUTION_FIXES = {
    865: "Land 3 critical hits", 892: "Train at a tower", 1000: "Collect 999 coins",
    925: "Lv. 25 in battle", 809: "400 Meltan Candy (GO)",
    867: "Take damage, then visit the Dusty Bowl arch", 902: "Take 294 recoil damage",
    983: "Beat 3 Bisharp holding Leader's Crest", 869: "Spin while holding a Sweet",
    490: "Hatched, not evolved",
}


def build_evolutions(node, parent_id=0):
    """Walk the evolution tree. Returns a flat list; "from" says who evolves into whom."""
    pokemon_id = id_from_url(node["species"]["url"])
    how = ""
    if parent_id:
        how = EVOLUTION_FIXES.get(pokemon_id) or best_evolution(node["evolution_details"])
    stages = [{"id": pokemon_id, "name": species_name(pokemon_id), "from": parent_id, "how": how}]
    for child in node["evolves_to"]:
        stages += build_evolutions(child, pokemon_id)
    return stages


# ===================== FORMS =====================

# These look exactly like another form, or don't exist in the games any more, so they're left out
SKIP_FORMS = re.compile(r"arceus-unknown|-totem|-starter$|battle-bond|own-tempo|power-construct|minior-\w+-meteor$")

# Where two forms would end up with the same name, or the name isn't clear
FORM_NAMES = {
    "darmanitan-galar-zen": "Galarian Zen Mode",
    "toxtricity-amped-gmax": "Gigantamax Amped",
    "toxtricity-low-key-gmax": "Gigantamax Low Key",
    "urshifu-single-strike-gmax": "Gigantamax Single Strike",
    "urshifu-rapid-strike-gmax": "Gigantamax Rapid Strike",
    "meowstic-male-mega": "Mega Male", "meowstic-female-mega": "Mega Female",
    "minior-red-meteor": "Meteor Form",
}


def form_label(form, species, is_default):
    """A short name for a form: "Mega Charizard X" -> "Mega X", "Gigantamax Form" -> "Gigantamax"."""
    if form["name"] in FORM_NAMES:
        return FORM_NAMES[form["name"]]
    label = english(form["form_names"], "name")
    label = " ".join(word for word in label.split() if word != species)   # it's on screen already
    if label == "Gigantamax Form":
        label = "Gigantamax"
    label = label.replace(" Form (", " (")        # "Paldean Form (Aqua Breed)"
    if species == "Alcremie":                     # "Ruby Cream Berry Sweet" is too long for the grid
        label = label.replace(" Sweet", "")
    if not label:
        label = "Standard" if is_default else title_case(form["form_name"] or form["name"])
    return label


def describe_pokemon(pokemon):
    """The details that can differ between forms."""
    is_gigantamax = pokemon["name"].endswith("-gmax")      # the games say "????" for their weight
    return {
        "types": [t["type"]["name"] for t in pokemon["types"]],
        "height_m": pokemon["height"] / 10,
        "weight_kg": 0 if is_gigantamax else pokemon["weight"] / 10,
        "abilities": [title_case(a["ability"]["name"]) + (" (hidden)" if a["is_hidden"] else "")
                      for a in pokemon["abilities"]],
        "stats": {STAT_NAMES[s["stat"]["name"]]: s["base_stat"]
                  for s in pokemon["stats"] if s["stat"]["name"] in STAT_NAMES},
    }


def list_forms(species):
    """
    Every form worth showing, as (details for the card, where to find its pictures).
    The first is always the normal one. "key" is the number in the form's picture file names:
    PokeAPI's own number for forms like Megas, or 20000 + the form's number for ones that
    only look different, like Unown's letters.
    """
    name = english(species["names"], "name")
    forms = []
    for variety in sorted(species["varieties"], key=lambda v: not v["is_default"]):
        pokemon = get_json(variety["pokemon"]["url"])
        for form_link in pokemon["forms"]:
            form = get_json(form_link["url"])
            is_main = form["is_default"]
            sprites = pokemon["sprites"] if is_main else form["sprites"]
            if not variety["is_default"] or not is_main:
                if SKIP_FORMS.search(form["name"]) or not find_image_url(sprites, "art"):
                    continue
            details = {"key": pokemon["id"] if is_main else 20000 + form["id"],
                       "label": form_label(form, name, variety["is_default"] and is_main)}
            details.update(describe_pokemon(pokemon))
            if not is_main and form.get("types"):          # Arceus and Silvally change type
                details["types"] = [t["type"]["name"] for t in form["types"]]
            forms.append((details, sprites))
    return forms


# ===================== ANIME AND TRAINERS =====================

# What the letters in an episode code mean
SHOWS = {
    "EP": "Original series, episode", "AG": "Ruby and Sapphire, episode",
    "DP": "Diamond and Pearl, episode", "BW": "Black and White, episode",
    "XY": "XY, episode", "SM": "Sun and Moon, episode", "JN": "Journeys, episode",
    "HZ": "Horizons, episode", "M": "Movie", "PK": "Pikachu short", "HS": "Chronicles special",
    "XYS": "XY special", "TW": "Twilight Wings, episode",
    "PE": "Evolutions, episode", "JNS": "Arceus Chronicles, part", "PPW": "Paldean Winds, episode",
    "PT": "PokéToon", "PO": "Origins, episode", "PG": "Generations, episode",
    "HIS": "Hisuian Snow, episode",
}


def read_extras():
    """
    Reads extras/anime.txt and extras/trainers.txt. Returns three dictionaries:
    debuts[151] = [first appearance, ...], form_debuts[6] = [("Mega X", appearance), ...],
    trainers["Pikachu"] = [(name, role), ...]
    """
    titles, debuts, form_debuts, trainers = {}, {}, {}, {}
    section = ""
    rows = []
    for line in (EXTRAS / "anime.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith("["):
            section = line.strip("[]")
        elif line and not line.startswith("#"):
            episode, who = line.split("=", 1)
            code, _, title = episode.partition("|")
            if title:
                titles[code] = title.replace("|", " / ")
            rows.append((section, code, who))

    def describe(code):
        match = re.fullmatch(r"([A-Z]+)(\d+)", code)
        if not match:                                      # no code, just a title
            return {"where": "Special", "title": clean_text(code)}
        show, number = match.groups()
        return {"where": clean_text(f"{SHOWS[show]} {int(number)}"),
                "title": clean_text(titles.get(code, "(no English title)"))}

    # "earlier" first, so each Pokemon's list is in the order it appeared
    for section, code, who in sorted(rows, key=lambda row: row[0] != "earlier"):
        if section == "forms":
            for item in re.split(r";(?=\d+:)", who):
                number, label = item.split(":", 1)
                label = label.replace("Form; ", "").replace(" Sweet", "").replace("; ", " ")
                form_debuts.setdefault(int(number), []).append((clean_text(label), describe(code)))
        else:
            for number in who.split(","):
                debuts.setdefault(int(number), []).append(describe(code))

    for line in (EXTRAS / "trainers.txt").read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            name, role, pokemon = line.split("|")
            for one in pokemon.split(","):
                trainers.setdefault(one.strip(), []).append({"name": name, "role": role})
    return debuts, form_debuts, trainers


# ===================== PICTURES =====================

def find_image_url(sprites, set_name):
    """Get a picture's URL. If it doesn't exist, fall back to the closest one that does."""
    style = set_name.replace("_s", "")
    choices = [set_name, style, "home", "art", "pixel"]
    if set_name.endswith("_s"):                   # better a shiny in another style than no shiny
        choices[1:1] = ["home_s", "art_s"]
    for choice in choices:
        value = sprites
        for key in IMAGE_SETS[choice]:
            value = (value or {}).get(key)
        if value:
            return value
    return None


def image_bytes(size):
    """2 bytes of color plus half a byte of see-through-ness for every pixel"""
    return size * size * 2 + size * size // 2


# A pattern of tiny nudges. It hides the steps in smooth shading when colors are rounded off.
DITHER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) + 0.5) / 16


def to_card_format(picture, dither):
    """RGBA picture -> color as RGB565 (5 bits red, 6 green, 5 blue), then 4-bit transparency."""
    pixels = np.asarray(picture, dtype=np.float32)
    height, width = pixels.shape[:2]
    nudge = np.tile(DITHER, (height // 4 + 1, width // 4 + 1))[:height, :width] if dither else 0.5
    red = np.minimum(pixels[..., 0] * 31 / 255 + nudge, 31).astype(np.uint16)
    green = np.minimum(pixels[..., 1] * 63 / 255 + nudge, 63).astype(np.uint16)
    blue = np.minimum(pixels[..., 2] * 31 / 255 + nudge, 31).astype(np.uint16)
    color = (red << 11 | green << 5 | blue).astype("<u2")        # low byte first, like the ESP32
    alpha = np.rint(pixels[..., 3] * 15 / 255).astype(np.uint8).reshape(-1)
    return color.tobytes() + (alpha[0::2] | alpha[1::2] << 4).tobytes()


def from_card_format(data, size):
    """The reverse, for --preview."""
    color = np.frombuffer(data[:size * size * 2], "<u2").astype(np.uint32)
    packed = np.frombuffer(data[size * size * 2:], np.uint8)
    alpha = np.stack([packed & 15, packed >> 4], axis=1).reshape(-1)
    rgba = np.stack([(color >> 11) * 255 // 31, (color >> 5 & 63) * 255 // 63,
                     (color & 31) * 255 // 31, alpha.astype(np.uint32) * 17], axis=1)
    return Image.fromarray(rgba.astype(np.uint8).reshape(size, size, 4), "RGBA")


def fit_picture(png_bytes, size, is_pixel_art):
    """Trim a picture's empty border and resize it to fit a square."""
    picture = Image.open(io.BytesIO(png_bytes)).convert("RGBA")
    solid = picture.getchannel("A").point(lambda a: 255 if a > 8 else 0)
    box = solid.getbbox()
    if box:
        picture = picture.crop(box)

    if is_pixel_art and max(picture.size) <= size:
        # Whole-number scaling + NEAREST keeps the pixels sharp and square
        scale = min(3, size // max(picture.size))
        method = Image.Resampling.NEAREST
    else:
        scale = (size - 4) / max(picture.size)
        method = Image.Resampling.LANCZOS
    new_size = (max(1, round(picture.width * scale)), max(1, round(picture.height * scale)))
    picture = picture.resize(new_size, method)

    square = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    square.paste(picture, ((size - picture.width) // 2, (size - picture.height) // 2))
    return square


# ===================== ANIMATIONS =====================

def read_gif(gif_bytes):
    """A GIF's frames and how many milliseconds each one lasts. Frames that stay the same are joined."""
    frames, times = [], []
    with Image.open(io.BytesIO(gif_bytes)) as gif:
        for number in range(gif.n_frames):
            gif.seek(number)
            frame = np.asarray(gif.convert("RGBA"))
            duration = gif.info.get("duration") or 100
            if frames and np.array_equal(frames[-1], frame):
                times[-1] += duration
            else:
                frames.append(frame)
                times.append(duration)
    return np.stack(frames), times


def choose_scale(solid, frames, times):
    """
    How many times to enlarge an animation: 3 if it fits, but less if that's more than the
    ESP32 can send in time. It only has to send the part that changes.
    """
    height, width = solid.shape
    changed = 0
    for before, after in zip(np.roll(frames, 1, axis=0), frames):
        rows, columns = np.where((before != after).any(axis=-1))
        if len(rows):
            changed += (np.ptp(rows) + 1) * (np.ptp(columns) + 1)
    for scale in (3, 2):
        if max(width, height) * scale <= IMAGE_SIZE - 8 and \
                changed * scale * scale * PIXEL_MS < 0.8 * sum(times):
            return scale
    return 2 if max(width, height) * 2 <= IMAGE_SIZE else 1


def to_animation(gif_bytes):
    """
    Turn a GIF into a file the ESP32 can play:
        4 bytes   "ANI1"
        4 bytes   width, height, scale, and one spare
        4 bytes   number of steps, number of pictures (2 bytes each)
        512 bytes 256 colors as RGB565. Color 0 means see-through
        4 bytes for each step: which picture, and for how many milliseconds
        the pictures, one byte per pixel
    Pictures that come back later in the animation are stored once.
    """
    frames, times = read_gif(gif_bytes)
    solid = (frames[..., 3] >= 128)
    ever = solid.any(axis=0)                               # everywhere it ever reaches
    rows, columns = np.where(ever)
    box = np.s_[:, rows.min():rows.max() + 1, columns.min():columns.max() + 1]
    frames, solid = frames[box], solid[box]
    frames = np.where(solid[..., None], frames, 0)         # so that see-through is always the same
    scale = choose_scale(solid[0], frames, times)

    color = (frames[..., 0].astype(np.uint32) >> 3 << 11 | frames[..., 1].astype(np.uint32) >> 2 << 5
             | frames[..., 2].astype(np.uint32) >> 3) + 1
    color[~solid] = 0                                      # 0 = see-through, others are color + 1
    used, index = np.unique(color, return_inverse=True)
    if used[0] != 0:
        used, index = np.concatenate([[0], used]), index + 1
    if len(used) > 256:
        raise ValueError(f"{len(used)} colors in one animation")
    index = index.reshape(color.shape).astype(np.uint8)
    palette = np.zeros(256, "<u2")
    palette[1:len(used)] = used[1:] - 1

    pictures, steps = {}, []
    for picture, duration in zip(index, times):
        number = pictures.setdefault(picture.tobytes(), len(pictures))
        steps.append((number, min(duration, 65535)))
    height, width = index.shape[1:]
    if max(width, height) > IMAGE_SIZE:
        raise ValueError(f"animation is too big: {width} x {height}")
    return b"".join([b"ANI1", struct.pack("<BBBxHH", width, height, scale, len(steps), len(pictures)),
                     palette.tobytes(), *(struct.pack("<HH", *step) for step in steps), *pictures])


def build_animations(root, key, sprites):
    """Returns True if this form has an animation, and now it's on the card."""
    paths = [image_path(root, set_name, key) for set_name in ANIMATION_SETS]
    if not all(path.exists() for path in paths):
        still = sprites.get("front_default")
        name = Path(still).stem if still else str(key)     # "201-b.png" -> "201-b"
        try:
            # Both first, so there's never a normal one without its shiny
            gifs = [download(f"{ANIMATED}{folder}/{name}.gif") for folder in ANIMATION_SETS.values()]
        except FileNotFoundError:
            return False
        try:
            animations = [to_animation(gif) for gif in gifs]
        except (ValueError, Image.DecompressionBombError) as error:
            print(f"Using a still sprite for {name}: {error}", flush=True)     # too big, or damaged
            return False
        for path, animation in zip(paths, animations):
            save(path, animation)
    for set_name in STILL_SETS:                            # the animation replaces these
        try:
            image_path(root, set_name, key).unlink(missing_ok=True)
        except PermissionError:
            pass                                           # it only wastes a little space
    return True


# ===================== FILES =====================

def data_path(root, pokemon_id):
    return root / "data" / f"{pokemon_id:04d}.json"


def image_path(root, set_name, key):
    return root / set_name / f"{key:04d}.bin"


def has_size(path, size):
    return path.exists() and path.stat().st_size == size


def save(path, content):
    """Write to a temporary file, then rename, so stopping midway can't leave half a file."""
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_suffix(".tmp")
    temp.write_bytes(content)
    os.replace(temp, path)


def read_data(root, pokemon_id):
    """A finished Pokemon's data, or None if it hasn't been built (or is from an old version)"""
    try:
        data = json.loads(data_path(root, pokemon_id).read_text(encoding="utf-8"))
    except (FileNotFoundError, ValueError):
        return None
    return data if data.get("version") == VERSION else None


def pictures_done(root, form):
    if "animated" not in form:                    # made before there were animations
        return False
    key = form["key"]
    if form["animated"]:
        needed = [s for s in IMAGE_SETS if s not in STILL_SETS]
        if not all(image_path(root, s, key).exists() for s in ANIMATION_SETS):
            return False
    else:
        needed = IMAGE_SETS
    return (all(has_size(image_path(root, s, key), image_bytes(IMAGE_SIZE)) for s in needed)
            and has_size(image_path(root, "mini", key), image_bytes(MINI_SIZE)))


def build_pictures(root, key, sprites, animated):
    downloaded = {}                               # styles that fall back can share one download
    for set_name in IMAGE_SETS:
        if animated and set_name in STILL_SETS:
            continue
        path = image_path(root, set_name, key)
        mini = image_path(root, "mini", key) if set_name == "art" else None
        if has_size(path, image_bytes(IMAGE_SIZE)) and \
                (mini is None or has_size(mini, image_bytes(MINI_SIZE))):
            continue
        url = find_image_url(sprites, set_name)
        if url is None:
            raise ValueError("no picture available")
        if url not in downloaded:
            downloaded[url] = download(url)
        is_pixel_art = "/home/" not in url and "/official-artwork/" not in url
        big = fit_picture(downloaded[url], IMAGE_SIZE, is_pixel_art)
        save(path, to_card_format(big, dither=not is_pixel_art))
        if mini:
            small = fit_picture(downloaded[url], MINI_SIZE, is_pixel_art=False)
            save(mini, to_card_format(small, dither=True))


def build_pokemon(root, pokemon_id, text_only=False):
    """Build every file for one Pokemon and its forms. Returns False if it was already done."""
    old = read_data(root, pokemon_id)
    if old and not text_only and all(pictures_done(root, form) for form in old["forms"]):
        return False

    species = get_json(f"/api/v2/pokemon-species/{pokemon_id}/")
    forms = list_forms(species)
    was_animated = {form["key"]: int(form["animated"]) for form in (old or {}).get("forms", [])
                    if "animated" in form}
    for form, sprites in forms:
        if not text_only:
            form["animated"] = int(build_animations(root, form["key"], sprites))     # 1 or 0
            build_pictures(root, form["key"], sprites, form["animated"])
        elif form["key"] in was_animated:
            form["animated"] = was_animated[form["key"]]

    evolutions = []
    if species.get("evolution_chain"):
        evolutions = build_evolutions(get_json(species["evolution_chain"]["url"])["chain"])

    debuts, form_debuts, trainers = read_extras()
    name = english(species["names"], "name")
    data = {
        "version": VERSION,
        "id": pokemon_id,
        "name": name,
        "genus": english(species["genera"], "genus"),
        "rank": "Mythical" if species["is_mythical"] else
                "Legendary" if species["is_legendary"] else "",
        "entries": [{"game": e["version"]["name"], "text": clean_text(e["flavor_text"])}
                    for e in species["flavor_text_entries"] if e["language"]["name"] == "en"],
        "evolutions": evolutions,
        "debuts": debuts.get(pokemon_id, []) +
                  [{"form": label, **where} for label, where in form_debuts.get(pokemon_id, [])],
        "trainers": trainers.get(name, []),
        "forms": [form for form, sprites in forms],
    }
    # Saved last, so a data file means "this Pokemon is finished"
    text = json.dumps(data, separators=(",", ":"), ensure_ascii=False)
    save(data_path(root, pokemon_id), text.encode("utf-8"))
    return True


def build_index(root):
    """Write index.csv (id,name,type1,type2) so the ESP32 can list Pokemon quickly."""
    lines = []
    for path in sorted((root / "data").glob("*.json")):
        p = read_data(root, int(path.stem))
        if p:
            types = (p["forms"][0]["types"] + [""])[:2]
            lines.append(f"{p['id']},{p['name']},{types[0]},{types[1]}\n")
    save(root / "index.csv", "".join(lines).encode("utf-8"))
    return len(lines)


def first_frame(data):
    """The first picture of an animation, for --preview."""
    width, height, scale, steps, pictures = struct.unpack_from("<BBBxHH", data, 4)
    palette = np.frombuffer(data, "<u2", 256, 12)
    start = 524 + steps * 4 + struct.unpack_from("<H", data, 524)[0] * width * height
    index = np.frombuffer(data, np.uint8, width * height, start).reshape(height, width)
    color = palette[index].astype(np.uint32)
    rgba = np.stack([(color >> 11) * 255 // 31, (color >> 5 & 63) * 255 // 63, (color & 31) * 255 // 31,
                     (index > 0) * 255], axis=-1).astype(np.uint8)
    return Image.fromarray(rgba, "RGBA").resize((width * scale, height * scale), Image.Resampling.NEAREST)


def make_preview(root, key):
    """Turn the .bin files back into one PNG, to check them without the ESP32."""
    sheet = Image.new("RGB", (IMAGE_SIZE * 3, IMAGE_SIZE * 2), (40, 44, 52))
    for i, set_name in enumerate(IMAGE_SETS):
        if image_path(root, set_name, key).exists():
            picture = from_card_format(image_path(root, set_name, key).read_bytes(), IMAGE_SIZE)
        else:
            picture = first_frame(image_path(root, set_name.replace("pixel", "anim"), key).read_bytes())
        sheet.paste(picture, ((i // 2) * IMAGE_SIZE, (i % 2) * IMAGE_SIZE), picture)
    out = root.parent.parent / f"preview_{key:04d}.png"
    sheet.save(out)
    return out


# ===================== MAIN =====================

def main():
    here = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description="Build the SD card files for the ESP32 Pokedex.")
    parser.add_argument("--first", type=int, default=1)
    parser.add_argument("--last", type=int, default=LAST_POKEMON)
    parser.add_argument("--out", type=Path, default=here / "sd_card",
                        help="where to put the pokedex folder (default: sd_card)")
    parser.add_argument("--jobs", type=int, default=8, help="how many to build at once")
    parser.add_argument("--text", action="store_true", help="only rewrite the text, not the pictures")
    parser.add_argument("--preview", type=int, metavar="ID",
                        help="make a PNG from a finished Pokemon's files, then quit")
    args = parser.parse_args()
    root = args.out.resolve() / "pokedex"

    if args.preview is not None:
        try:
            print("Saved", make_preview(root, args.preview))
        except FileNotFoundError:
            sys.exit(f"#{args.preview} hasn't been built yet.")
        return

    if not 1 <= args.first <= args.last <= LAST_POKEMON:
        parser.error(f"use numbers from 1 to {LAST_POKEMON}, with --first no bigger than --last")

    failed = []
    with ProcessPoolExecutor(args.jobs) as pool:
        jobs = {pool.submit(build_pokemon, root, i, args.text): i
                for i in range(args.first, args.last + 1)}
        try:
            for job in as_completed(jobs):
                pokemon_id = jobs[job]
                try:
                    print(f"#{pokemon_id:04d} {'done' if job.result() else 'already done'}", flush=True)
                except (requests.RequestException, OSError, ValueError, KeyError) as error:
                    failed.append(pokemon_id)
                    print(f"#{pokemon_id:04d} FAILED: {error!r}", flush=True)
        except KeyboardInterrupt:
            pool.shutdown(cancel_futures=True)
            print("\nStopped. Run the same command again to carry on.")

    print(f"\n{build_index(root)} Pokemon ready in {root}")
    if failed:
        sys.exit(f"{len(failed)} failed: {sorted(failed)}. Run the same command again to retry them.")


if __name__ == "__main__":
    main()
