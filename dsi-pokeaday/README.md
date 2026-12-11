# Poke-A-Day for the DSi

A new Pokémon every day, and everything the Windows version knows about every Pokémon: entries from
every game, stats, evolutions, forms, ANATOMY, habitats, trainers, anime appearances and cries. Needs a
modded DSi, because it reads its files from the SD card. No Wi-Fi needed.

It runs on a 3DS too: TWiLight Menu++ on a 3DS starts it in the 3DS's DSi mode, so it's the same app and
the same files.

## What goes on the SD card

| On the card | What it is |
|---|---|
| `Poke-A-Day.nds` | The app. Start it from TWiLight Menu++ |
| `pokeaday` folder | The Pokémon: text, pictures, cries, moving sprites and habitats, about 475 MB. Has to be at the top level |
| `pokeaday/seen.txt` | Your dex tracker. The app makes it. Keep it if you replace the folder! |
| `pokeaday/settings.txt` | Your settings. The app makes it. Keep it too |

## Using it

The top screen shows the Pokémon. The bottom screen is for touching.

| Touch | What it does |
|---|---|
| Bar | Previous, settings, shiny, the cry, the list, next |
| DEX | Entries from the games of your region (in settings). Tap the left or right half to change. LIVES IN opens its habitat |
| STATS | Base stats, height, weight, abilities (hidden ones in gold) |
| EVO | Evolutions. Tap one to go there |
| FORMS | Megas, regional forms, Gigantamax... Tap one to switch to it |
| ANATOMY | Size next to a person, then its body, gender, egg groups, hatching, growth and catch rate |
| MORE | Notable trainers (from the games or the anime) and first anime appearances |
| List (bar) | Every Pokémon, by generation. TODAY, RANDOM, and the dex tracker (the gold number) |
| Settings (bar) | Region, art style (ART, PIXEL, 3D), moving or still pixel sprites, cries |

A **habitat** shows its painted scene on the top screen and every Pokémon living there on the bottom,
with a tick on the ones you've seen. Tap one to go there. The bar goes to the previous or next biome,
and the name in the middle lists all 17.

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

In a habitat, the + pad moves around the Pokémon, A opens one, L and R change biome and B closes it.

The daily Pokémon depends on the DSi's clock, so set the date right in System Settings.

## The code

Only `main.cpp` and `HardwareDS.cpp` use the DSi itself. Everything else is plain C++, so the tests in
`tests` run it on a PC, and a 3DS version could use it too.

| File | What it does |
|---|---|
| `source/main.cpp` | Starts the DSi's screens, reads the clock, touch screen and buttons. Start reading here |
| `source/App.h` | What happens when you tap or press something |
| `source/Pages.h` | What every page looks like |
| `source/AnatomyPage.h`, `HabitatPage.h`, `SettingsPage.h` | The ANATOMY tab, a habitat, the settings |
| `source/DexData.h` | Reads Pokémon from the card, picks today's, keeps the tracker |
| `source/Regions.h`, `Habitats.h`, `Settings.h` | Which games are in which region, the biomes, the settings file |
| `source/Cries.h`, `Animation.h` | Cries and moving pixel sprites |
| `source/Hardware.h`, `HardwareDS.cpp` | The few things the app needs from the console: time and sound |
| `source/Draw.h` | Boxes, circles, text and pictures |
| `source/Assets.h` | The letters and icons. Made by `make_assets_dsi.py` |
| `build_dsi.py` | Makes the `pokeaday` folder from the Windows version's data |
| `make_scenes_dsi.py` | Paints the habitat scenes in `scenes` from the Windows version's |
| `tests` | Tests that run on a PC: `make -C tests test`, and `make -C tests audit` checks no text runs off the screen |

## Changing the app

Install [BlocksDS](https://blocksds.skylyrac.net/docs/setup/), open its terminal in this folder and
type `make`. That makes `pokeaday.nds`. Copy it to the card as `Poke-A-Day.nds`.

GitHub also builds it on every push that changes the DSi version: open the run under **Actions** >
**DSi**, and `pokeaday.nds` is under **Artifacts**.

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
