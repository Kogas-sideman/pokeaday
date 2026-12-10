"""
build_windows.py - makes resources/dex.json, the Pokemon data inside the Windows app.

It's the same data as the ESP32 Pokedex, made with the same code (esp32-pokedex/build_dex.py),
including the trainers and anime lists in esp32-pokedex/extras. Run it after editing those, then
build the app again:

    python -m pip install requests pillow numpy
    python build_windows.py

It downloads about 5,000 small pages, so it takes a few minutes. Needs git, to list the sprites.
"""

import json
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent           # the windows folder
sys.path.insert(0, str(PROJECT.parent / "esp32-pokedex"))
import build_dex as dex                                    # noqa: E402

SPRITES = "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/"
ANIMATED = "versions/generation-v/black-white/animated/"
# Two that don't play well: one is far too wide, the other's shiny file is broken
NO_ANIMATION = {10212, 10246}


def list_sprites():
    """The path of every picture PokeAPI has, without downloading them"""
    with tempfile.TemporaryDirectory() as folder:
        subprocess.run(["git", "clone", "-q", "--filter=blob:none", "--no-checkout", "--depth", "1",
                        "https://github.com/PokeAPI/sprites.git", folder], check=True)
        names = subprocess.run(["git", "-C", folder, "ls-tree", "-r", "--name-only", "HEAD"],
                               check=True, capture_output=True, text=True).stdout
    start = "sprites/pokemon/"
    return {name[len(start):] for name in names.splitlines() if name.startswith(start)}


def download_everything():
    """Fills build_dex's cache using many downloads at once, so the rest is quick"""
    with ThreadPoolExecutor(24) as pool:
        def get_all(paths):
            return list(pool.map(dex.get_json, dict.fromkeys(paths)))

        species = get_all(f"/api/v2/pokemon-species/{i}/" for i in range(1, dex.LAST_POKEMON + 1))
        pokemon = get_all(v["pokemon"]["url"] for s in species for v in s["varieties"])
        get_all(f["url"] for p in pokemon for f in p["forms"])
        get_all(s["evolution_chain"]["url"] for s in species if s.get("evolution_chain"))


def find_pictures(key, sprites, files):
    """Where each style's picture is, after SPRITES. "anim" is the moving pixel sprite."""
    pictures = {}
    for style in dex.IMAGE_SETS:
        url = dex.find_image_url(sprites, style)
        pictures[style] = url[len(SPRITES):] if url else ""
    front = (sprites.get("front_default") or "").split("/")[-1].replace(".png", ".gif")
    if front and key not in NO_ANIMATION:
        for style, folder in (("anim", ANIMATED), ("anim_s", ANIMATED + "shiny/")):
            if folder + front in files:
                pictures[style] = folder + front
    return pictures


# ===================== ANATOMY =====================

# PokeAPI's egg group names -> the games' names
EGG_GROUPS = {
    "monster": "Monster", "water1": "Water 1", "water2": "Water 2", "water3": "Water 3", "bug": "Bug",
    "flying": "Flying", "ground": "Field", "fairy": "Fairy", "plant": "Grass", "humanshape": "Human-Like",
    "mineral": "Mineral", "indeterminate": "Amorphous", "ditto": "Ditto", "dragon": "Dragon",
    "no-eggs": "Undiscovered",
}
# PokeAPI's body shapes -> plain words
SHAPES = {
    "ball": "Round", "squiggle": "Serpentine", "fish": "Fish", "arms": "Head and arms", "blob": "Blob",
    "upright": "Upright", "legs": "Head and legs", "quadruped": "Quadruped", "wings": "Winged",
    "tentacles": "Tentacles", "heads": "Several heads", "humanoid": "Humanlike", "bug-wings": "Winged insect",
    "armor": "Armored",
}
# PokeAPI's growth rates -> the games' names
GROWTH = {
    "slow": "Slow", "medium": "Medium Fast", "fast": "Fast", "medium-slow": "Medium Slow",
    "slow-then-very-fast": "Erratic", "fast-then-very-slow": "Fluctuating",
}


def anatomy(species):
    """The body and breeding facts for the ANATOMY page. female is in eighths, or -1 for genderless."""
    def name_of(field, table):
        item = species.get(field)
        return table.get(item["name"], item["name"].replace("-", " ").title()) if item else ""
    return {
        "shape": name_of("shape", SHAPES),
        "color": species["color"]["name"].title() if species.get("color") else "",
        "eggGroups": [EGG_GROUPS.get(g["name"], g["name"].title()) for g in species["egg_groups"]],
        "eggCycles": species["hatch_counter"] or 0,
        "female": species["gender_rate"],
        "growth": name_of("growth_rate", GROWTH),
        "catchRate": species["capture_rate"],
        "baby": species["is_baby"],         # babies hatch, but can't breed themselves
    }


# ===================== TRAINER TAGS =====================

REGIONS = ("Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos", "Alola", "Galar", "Paldea", "Hisui", "Kitakami")
# Gym towns, and other roles that don't name their region
REGION_OF = {
    "Kanto": "Pewter Cerulean Vermilion Celadon Fuchsia Saffron Cinnabar Viridian",
    "Johto": "Violet Azalea Goldenrod Ecruteak Cianwood Olivine Mahogany Blackthorn",
    "Hoenn": "Rustboro Dewford Mauville Lavaridge Petalburg Fortree Mossdeep Sootopolis",
    "Sinnoh": "Oreburgh Eterna Veilstone Pastoria Hearthome Canalave Snowpoint Sunyshore",
    "Unova": "Striaton Nacrene Castelia Nimbasa Driftveil Mistralton Icirrus Opelucid Aspertia Virbank Humilau",
    "Kalos": "Santalune Cyllage Shalour Coumarine Lumiose Laverre Anistar Snowbelle",
    "Galar": "Turffield Hulbury Motostoke Stow-on-Side Ballonlea Circhester Spikemuth Hammerlocke",
    "Paldea": "Cortondo Artazon Levincia Cascarrafa Medali Montenevera Alfornada Glaseado",
}
OTHER_ROLES = {
    "Team Rocket Boss": "Kanto", "Team Aqua Boss": "Hoenn", "Team Magma Boss": "Hoenn", "Pyramid King": "Hoenn",
    "Lorekeeper": "Hoenn", "Team Galactic Boss": "Sinnoh", "Iron Island trainer": "Sinnoh",
    "Tower Tycoon": "Sinnoh", "Team Plasma": "Unova", "Team Plasma King": "Unova", "Blueberry Champion": "Unova",
    "Blueberry Elite Four": "Unova", "Team Flare Boss": "Kalos", "Clemont's sister": "Kalos",
    "Aether President": "Alola", "Team Skull": "Alola", "Team Skull Boss": "Alola", "Akala Kahuna": "Alola",
    "Melemele Kahuna": "Alola", "Poni Kahuna": "Alola", "Ula'ula Kahuna": "Alola", "Team Star": "Paldea",
    "Team Star's Big Boss": "Paldea", "Horizons hero": "Paldea", "Horizons captain": "Paldea",
    "Isle of Armor rival": "Galar", "Former Steel Gym Leader": "Galar",
    "Diamond Clan leader": "Hisui", "Pearl Clan leader": "Hisui", "Hisui merchant": "Hisui",
}
# Characters only in the anime, whatever their role says
ANIME_ROLES = ("Anime ", "Horizons ", "Talks and walks upright", "Clemont's sister")
ANIME_NAMES = {"Jessie", "James"}


def trainer_tags(name, role):
    """Where a trainer is from, and whether they're from the games or the anime"""
    source = "Anime" if name in ANIME_NAMES or role.startswith(ANIME_ROLES) else "Game"
    region = OTHER_ROLES.get(role, "")
    if not region:
        region = next((r for r in REGIONS if r in role), "")
    if not region:
        town = role.split(" Gym Leader")[0]
        region = next((r for r, towns in REGION_OF.items() if town in towns.split()), "")
    return {"region": region, "source": source}


def all_trainer_roles():
    """Every (name, role) in extras/trainers.txt"""
    lines = (dex.EXTRAS / "trainers.txt").read_text(encoding="utf-8").splitlines()
    return [tuple(line.split("|")[:2]) for line in lines if line and not line.startswith("#")]


def describe(number, files, extras):
    species = dex.get_json(f"/api/v2/pokemon-species/{number}/")
    debuts, form_debuts, trainers = extras
    name = dex.english(species["names"], "name")
    evolutions = []
    if species.get("evolution_chain"):
        evolutions = dex.build_evolutions(dex.get_json(species["evolution_chain"]["url"])["chain"])
    forms = []
    for form, sprites in dex.list_forms(species):
        form["stats"] = [form["stats"][s] for s in ("hp", "atk", "def", "spa", "spd", "spe")]
        form["pictures"] = find_pictures(form["key"], sprites, files)
        forms.append(form)
    return {
        "id": number, "name": name, "genus": dex.english(species["genera"], "genus"),
        "rank": "Mythical" if species["is_mythical"] else "Legendary" if species["is_legendary"] else "",
        "entries": [{"game": e["version"]["name"], "text": dex.clean_text(e["flavor_text"])}
                    for e in species["flavor_text_entries"] if e["language"]["name"] == "en"],
        "evolutions": evolutions,
        "debuts": debuts.get(number, []) +
                  [{"form": label, **where} for label, where in form_debuts.get(number, [])],
        "trainers": [{**t, **trainer_tags(t["name"], t["role"])} for t in trainers.get(name, [])],
        "anatomy": anatomy(species),
        "forms": forms,
    }


def main():
    print("Listing the sprites...")
    files = list_sprites()
    print("Downloading the data...")
    download_everything()
    extras = dex.read_extras()
    everyone = [describe(i, files, extras) for i in range(1, dex.LAST_POKEMON + 1)]
    out = PROJECT / "resources" / "dex.json"
    out.parent.mkdir(exist_ok=True)
    text = json.dumps({"sprites": SPRITES, "pokemon": everyone}, separators=(",", ":"), ensure_ascii=False)
    out.write_text(text, encoding="utf-8")
    print(f"{len(everyone)} Pokemon, {sum(len(p['forms']) for p in everyone)} forms, "
          f"{out.stat().st_size / 1e6:.1f} MB in {out}")


if __name__ == "__main__":
    main()
