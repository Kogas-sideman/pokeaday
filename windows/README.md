# Poke-A-Day for Windows

A Pokédex with your own new Pokémon every day, in a widescreen window. It also runs full screen on a TV from a
Raspberry Pi.

## Using it

The big picture is on the left, and the pages are on the right:

| Page | What's there |
|---|---|
| DEX | Entries from every game, or just one region's (see Settings). The arrows go through them |
| STATS | Base stats, height, weight, abilities |
| EVO | Evolutions. Choose one to go there |
| FORMS | Megas, regional forms, Gigantamax and more. Choose one to see it |
| ANATOMY | Size next to a person, average height and weight, body shape and color, gender, egg groups, hatching, growth and catch rate |
| MORE | Notable trainers (from the games or the anime), first anime appearances |

## Your Pokédex

Everyone gets their own Pokémon each day, and a different one from their friends. All 1,510 forms of all 1,025
Pokémon are shuffled into your own deck the first time you start the app, and you get one a day, with no repeats
until you've had every one.

- **Shiny days:** about 1 day in 20, your Pokémon is shiny. The first time you open the app that day, you get a
  rare-encounter reveal, and the shiny goes in your **Trophy Case**.
- **Poké Balls:** you earn one for 10, 25, 50, 75, 100, 250, 500, 800, 1,000 and all 1,025 Pokémon, and a Beast
  Ball for all 485 extra forms. Only your daily Pokémon count, not ones you look up.
- **Trainer card:** your name, trainer ID, start date, counts and Poké Balls. Pick one of 10 sprites (a boy and a
  girl in the style of each of Gen 1 to 5) and an outfit color, or import your own picture (a PNG or JPG up to 20 MB), which fills the picture box.

There's no way to reroll your Pokémon or your shiny days.

![The trainer card](../docs/images/card.png)

## Habitats

At the bottom of the DEX page, **LIVES IN** shows where the Pokémon lives: one or two of 17 biomes,
like Forest, Cave, Sea or Snow & ice. Choose one to see everyone who lives there, with a ✓ on the ones
you've had, and choose any of them to go to it. You can wander from one to the next, or jump to another
biome along the top. The leaf button at the top right opens them too.

Legendaries you only ever meet once, Ultra Beasts and Paradox Pokémon live in **???**: nobody knows
where.

![A habitat](../docs/images/habitats.png)

## Finding things

**To find a Pokémon, just start typing** its name, number or type, then press Enter. You can also choose the name
at the top for the full list. The speaker button next to the name plays its cry.

Everything works with the mouse, or with only the keyboard (or a TV remote):

| Key | What it does |
|---|---|
| Arrows | Move the red highlight to the next thing in that direction |
| Left, Right on the name | Previous or next Pokémon |
| Enter | Press whatever has the highlight |
| Esc or Backspace | Close what's open, or go back to the tabs |
| Page Up, Page Down | Previous or next page |
| Home | Today's Pokémon |

The buttons at the top right are the habitats, the trainer card, the dex tracker, settings, and close.

**Settings** has everything in one place: which region's Pokédex entries to show, the art style (official art,
pixel sprites or 3D), whether pixel sprites move, cries (on or off, how loud, new or the old Game Boy ones), and
the window: windowed, borderless (drag it by the red lid) or fullscreen, and always on top. Your trainer card
opens from there too.

## Getting the app

Download the zip from [**Releases**](https://github.com/Kogas-sideman/pokeaday/releases/latest), unzip it anywhere
and run `PokeADay.exe`. Windows may say "Windows protected your PC", because the app isn't signed with a paid
certificate: click **More info**, then **Run anyway**.

For the very newest changes, GitHub also builds it after every change. Open the **Actions** tab, click the newest
"Windows app" run, and download **PokeADay-Windows** near the bottom (you need to be signed in to GitHub). These are
kept for 30 days; press **Run workflow** to make a new one.

To make a release, set the version at the top of `CMakeLists.txt`. Then on GitHub open **Actions** > **Windows
app** > **Run workflow**, tick **Make a release** and press the green button. GitHub builds and tests it, then makes
a draft release with the Windows zip and the DSi file. Check it on the **Releases** page and press **Publish**.

## Building it yourself

Needs Visual Studio with "Desktop development with C++", and Qt 6.4 or newer (MSVC 2022 64-bit) with
**Qt Multimedia** ticked in the Qt installer.

1. Close the app if it's running. Windows can't replace a program that's open.
2. Open this folder in Visual Studio, and choose **x64-Release** at the top.
3. Press `Ctrl+Shift+B`. The app is `out/build/x64-Release/PokeADay.exe`.

If it can't find the Qt files, run `windeployqt --qmldir qml PokeADay.exe` in that folder once (the `qml` folder is
the one next to this README).

The tests run with `ctest` in the build folder. `tests/shoot` takes screenshots of the screens.

## On a TV, with a Raspberry Pi

The same app runs full screen on a TV from a Raspberry Pi 3 or newer, and starts by itself when the Pi turns on.
It needs Wi-Fi for the pictures and cries, and a keyboard to get around.

1. On the PC, open **Raspberry Pi Imager**. Pick your Pi, then **Raspberry Pi OS (other)** > **Raspberry Pi OS Lite
   (64-bit)**, then the SD card. In the settings it offers, set a username and password, your **Wi-Fi**, and your
   **time zone** (that decides when the new Pokémon shows up). Write the card.
2. Take the card out and put it back in. A drive called **bootfs** shows up. Copy this `windows` folder onto it and
   rename it `pokeaday`.
3. Put the card in the Pi, plug in the TV and a keyboard, then the power. The first start takes a few minutes.
   Log in, then type:

   ```
   bash /boot/firmware/pokeaday/pi/setup.sh
   ```

   It installs Qt and builds the app, which takes about 15 minutes on a Pi 3. Then type `sudo reboot`.

Every time the Pi starts, there's a 5-second countdown. Press any key during it to get a terminal instead of the
Pokédex. To update the app, copy the new code onto **bootfs** again and run `setup.sh` again. If something goes
wrong, the app's messages are in `~/pokedex-tv.log`.

`pi/start-tv.sh` runs `PokeADay --tv`, which fills the screen and draws with the Pi's graphics chip.

## The code

The screens are in QML (in `qml/`), which says what's on screen and where. The C++ (in `src/`) loads the
Pokémon, downloads pictures and cries, and keeps the settings.

| File | What it does |
|---|---|
| `src/main.cpp` | Starts the app. Start reading here |
| `qml/Main.qml`, `qml/Stage.qml` | The window, and everything on it laid out on a 1280 × 720 stage |
| `qml/Theme.qml` | Colors, text sizes and the font |
| `qml/ArtPanel.qml`, `qml/DexPage.qml`... | One file per part of the screen |
| `src/DexState.cpp` | Which Pokémon is on screen, and today's |
| `src/Deck.cpp` | Your own shuffled deck of daily Pokémon, and your shiny days |
| `src/TrainerProfile.cpp` | Your trainer ID, start date, name and sprite |
| `src/Tracker.cpp` | The Pokémon, forms and shinies you've had, and the Poké Balls they earn |
| `qml/TrainerCard.qml`, `qml/TrainerSprites.qml` | The trainer card, the Trophy Case and the 10 sprites |
| `qml/AnatomyPage.qml` | The ANATOMY page |
| `qml/BiomePage.qml`, `qml/BiomeScene.qml` | The habitat pages, and the 17 painted scenes |
| `src/DexData.cpp` | Reads the Pokémon from `resources/dex.json` |
| `src/FileStore.cpp` | Downloads pictures and cries once and keeps them |
| `src/AppSettings.cpp` | The settings |
| `resources/dex.json` | All the text. Made by `tools/build_windows.py`, so don't edit it by hand |
| `resources/habitats.json` | Where each Pokémon lives. Made by `tools/build_habitats.py` |

Habitats come from where you can catch each Pokémon in the games: every place has a biome in
`tools/biome_places.txt`. Pokémon you can't catch in the wild take their evolution family's, and the rest
(most of Gen 9) are sorted by hand in `tools/biome_by_hand.txt`. To move a Pokémon, add or change its line
there (like `25|forest,urban`) and run `python tools/build_habitats.py`.

Good first changes: the colors in `qml/Theme.qml`, or a new key in `Keys.onPressed` in `qml/Stage.qml`.

## Security

- The app never listens for connections, so there's nothing for anyone to connect to.
- It only talks to PokeAPI's pictures and cries on `raw.githubusercontent.com`, over HTTPS, and doesn't follow links
  elsewhere.
- Downloads must be real PNG or GIF pictures or Ogg cries, of a sensible size. Nothing that's downloaded is ever run.
- A picture you import for your trainer card must be a real PNG or JPG, up to 20 MB, and is never opened if it
  says it's over 10,000 pixels a side. It's saved again as a fresh copy in the app's own folder, shrunk to 512
  pixels on its longest side.
- It has no accounts or passwords and sends nothing about you. Like any website, GitHub can see your IP address.
- Never put passwords or Wi-Fi details in the code. `.gitignore` keeps `secrets.h` and `.env` off GitHub.

## Credits

Data and art, including the Poké Ball icons, come from [PokéAPI](https://pokeapi.co). The trainer sprites were drawn
for this app. Anime debuts, and the checks on the trainers, come from
[Bulbapedia](https://bulbapedia.bulbagarden.net) (CC BY-NC-SA). The font is JetBrains Mono (SIL Open Font
License, in `resources/fonts`). Pokémon belongs to Nintendo / Game Freak / The Pokémon Company. This is a fan
project for personal use, so keep the repository private.
