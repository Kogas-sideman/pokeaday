# ESP32-S3 Pokédex

Board: Waveshare ESP32-S3-Touch-LCD-3.5. All 1,025 Pokémon and their forms, with no Wi-Fi needed.

## Step 1: build the SD card files (on the PC)

    python -m pip install requests pillow numpy
    python build_dex.py                 (everything, about 1.3 GB; skips what's already done)
    python build_dex.py --last 151      (only the first 151)
    python build_dex.py --text          (only rewrites the text: quick)
    python build_dex.py --preview 25    (makes a PNG so you can check the art)

Then copy the `pokedex` folder from inside `sd_card` to the top level of a FAT32 microSD card.

## Step 2: put the Pokédex on the board

Open `pokedex_03_forms/pokedex_03_forms.ino` in the Arduino IDE. The Tools menu settings are
listed at the top of the sketch. Put the SD card in with the board unplugged, plug in USB-C,
then press Upload.

| Folder | What it is |
|---|---|
| `pokedex_03_forms` | Current version: the Poke-A-Day look, forms, size chart, trainers, anime |
| `pokedex_02_info` | Version 2, up to Gen 5. Needs the old card files |
| `pokedex_01_first_look` | First version: pictures only, slower, simpler to read |
| `extras` | Anime debuts and notable trainers, as text you can edit |
| `case` | 3D-printable case for the board and an LP103665 battery. Has its own README |
| `screen_test_2` | Cycles red, green, blue and white. Use it if the screen goes blank |
| `screen_test` | An earlier screen test. Its ID check never gets an answer, even from a working screen |

## Using it

Hold it with the USB-C port at the top. Tap the name for a list of every Pokémon, with a button
for each generation and a RANDOM button.

| Tab | What's there |
|---|---|
| ART | Official art, moving DS-style battle sprite or 3D-style, normal or shiny. Tap left or right to go through them |
| DEX | Entries from every game |
| STATS | Base stats, height, weight, abilities |
| EVO | Evolutions. Tap one to go there |
| FORMS | Megas, regional forms, Gigantamax, Unown letters... Tap one to see its art, stats and size |
| MORE | Size next to a person, notable trainers, first anime appearances |

**PWR button:** press briefly to turn the screen off or on. Hold for 2 seconds to turn everything
off. Left alone, the screen dims after 1 minute. After 5 minutes it turns itself off (or only the
screen, if it's plugged in). To change the times, edit `DIM_AFTER` and `OFF_AFTER` in the sketch.

If the screen is lit but blank: press BOOT to wake it. If that doesn't help, unplug the board
and reseat the wide ribbon cable.

## Adding your own trainers

Open `extras/trainers.txt` and add a line like `Cj|The best there ever was|Gengar,Lucario`. Then run
`python build_dex.py --text` and copy the `data` folder to the card again. The screen has room for
7 trainers per Pokémon.

## What's on the card

| Path | What it is |
|---|---|
| `pokedex/index.csv` | One line per Pokémon: `id,name,type1,type2` |
| `pokedex/data/0025.json` | Everything that's text: entries, evolutions, forms, trainers, debuts |
| `pokedex/art/0025.bin` | Official artwork |
| `pokedex/anim/0025.bin` | Moving pixel sprite, in the style of Black and White |
| `pokedex/pixel/0025.bin` | Still pixel sprite, only for the few forms that don't have a moving one |
| `pokedex/home/0025.bin` | 3D-style render |
| `art_s`, `anim_s`, `pixel_s`, `home_s` | Shiny versions |
| `pokedex/mini/0025.bin` | Small official artwork, for lists |

Forms have higher numbers: `10034` is Mega Charizard X. The `key` in the JSON says which.

Big pictures are 240 × 240 and small ones 72 × 72. Each file has all the colors first (RGB565, 2 bytes
per pixel, low byte first), then how solid each pixel is (0 to 15, two pixels per byte). That's
144,000 and 12,960 bytes, always. Moving sprites have their own format: `to_animation()` in
`build_dex.py` explains it.

## Credits

Data and art come from [PokéAPI](https://pokeapi.co). Anime debuts, and the checks on the trainers,
come from [Bulbapedia](https://bulbapedia.bulbagarden.net) (CC BY-NC-SA). The font is JetBrains Mono
(SIL Open Font License, see `extras`). Pokémon belongs to Nintendo / Game Freak / The Pokémon Company.
Keep this for personal use.
