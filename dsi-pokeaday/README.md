# Poke-A-Day for the DSi

A new Pokémon every day, the same one as the Windows version, plus the full Pokédex from the
ESP32 version. Needs a modded DSi, because it reads its files from the SD card. No Wi-Fi needed.

## What goes on the SD card

| On the card | What it is |
|---|---|
| `Poke-A-Day.nds` | The app. Start it from TWiLight Menu++ |
| `pokeaday` folder | The Pokémon: text and pictures, about 280 MB. Has to be at the top level |
| `pokeaday/seen.txt` | Your dex tracker. The app makes it. Keep it if you replace the folder! |

## Using it

| Touch | What it does |
|---|---|
| Top bar | Previous, ART / PIXEL / 3D, shiny, next |
| DEX | Entries from every game. Tap the left or right half to change |
| STATS | Base stats, height, weight, abilities (hidden ones in gold) |
| EVO | Evolutions. Tap one to go there |
| FORMS | Megas, regional forms, Gigantamax... Tap one to switch to it |
| MORE | Size next to a person, notable trainers, first anime appearances |
| LIST | Every Pokémon, by generation. TODAY, RANDOM, and the dex tracker (the gold number) |

| Button | What it does |
|---|---|
| Left, Right | Previous or next Pokémon |
| Up, Down | Previous or next screenful |
| L, R | Previous or next tab |
| X, Y | Shiny, picture style |
| A | Next screenful. On MORE, the next small tab |
| B | Back to DEX |
| START, SELECT | Today's Pokémon, a random one |
| L + R + START | Quit |

The daily Pokémon depends on the DSi's clock, so set the date right in System Settings.

## The code

| File | What it does |
|---|---|
| `source/main.cpp` | Starts the DSi's screens, reads the clock, touch screen and buttons. Start reading here |
| `source/App.h` | What happens when you tap or press something |
| `source/Pages.h` | What every page looks like |
| `source/DexData.h` | Reads Pokémon from the card, picks today's, keeps the tracker |
| `source/Draw.h` | Boxes, circles, text and pictures |
| `source/Assets.h` | The letters and icons. Made by `make_assets_dsi.py` |
| `build_dsi.py` | Makes the `pokeaday` folder. Uses code from `../esp32-pokedex` |

## Changing the app

Install [BlocksDS](https://blocksds.skylyrac.net/docs/setup/), open its terminal in this folder and
type `make`. That makes `pokeaday.nds`. Copy it to the card as `Poke-A-Day.nds`.

Good first changes: the colors at the top of `Pages.h`, or what a button does at the end of `App.h`.

## Changing the Pokémon files

The facts come from the Windows version's `windows/resources/dex.json` and `habitats.json`, so the DSi
always knows the same things. Only the pictures are downloaded.

    python -m pip install requests pillow numpy soundfile
    python build_dsi.py                 (everything; skips what's already done)
    python build_dsi.py --text          (only the text: quick, and needs no internet)
    python build_dsi.py --ids 1,25,150  (only these Pokémon)

Then copy what's in `sd_card/pokeaday` over the folder on the card. To change a Pokémon's facts,
change the Windows data (see `../windows/tools`), then run the `--text` one and copy `text`,
`index.csv` and `habitats.txt`.

## Credits

Data and art come from [PokéAPI](https://pokeapi.co). Anime debuts, and the checks on the trainers,
come from [Bulbapedia](https://bulbapedia.bulbagarden.net) (CC BY-NC-SA). The font is JetBrains Mono
(SIL Open Font License, see `../esp32-pokedex/extras`). Built with BlocksDS. Pokémon belongs to
Nintendo / Game Freak / The Pokémon Company. Keep this for personal use.
