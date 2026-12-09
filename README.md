# Poke-A-Day

A Pokédex with a new Pokémon every day, for three devices:

| Folder | What it is |
|---|---|
| `src`, `resources`, `tools` | The Windows app (this page) |
| `esp32-pokedex` | The pocket version, on a Waveshare ESP32-S3 touchscreen. Has its own README |
| `dsi-pokeaday` | The Nintendo DSi version. Has its own README |

## Using the Windows app

| Tab | What's there |
|---|---|
| ART | Official art, moving pixel sprites or 3D, normal or shiny. Click left or right to flip through |
| DEX | Entries from every game. Use the arrows or the mouse wheel |
| STATS | Base stats, height, weight, abilities |
| EVO | Evolutions. Click one to go there |
| FORMS | Megas, regional forms, Gigantamax and more. Click one to switch to it |
| MORE | Size next to a person, notable trainers, first anime appearances |

**To find a Pokémon, just start typing** its name, number or type, then press Enter. You can also click
the name at the top for the full list.

| Key | What it does |
|---|---|
| Left, Right | Previous or next Pokémon |
| Up, Down | Previous or next entry, or scroll |
| Page Up, Page Down | Previous or next tab |
| Home | Today's Pokémon |
| Esc | Close the list or the tracker |

The buttons at the top right are wide/tall, the dex tracker, the game filter and close. Drag the window by its top bar.

**Wide or tall.** The first button switches between the tall window (320 × 620) and a wide one (720 × 480).
In wide, the picture stays on the left and the other tabs open on the right, so there's no ART tab.
The app remembers which one you used last.

## Getting the app

GitHub builds it after every change. Open the **Actions** tab, click the newest "Windows app" run, and download
**PokeADay-Windows** near the bottom. Unzip it anywhere and run `PokeADay.exe`. Downloads are kept for 30 days;
press **Run workflow** to make a new one.

## Building it yourself

Needs Visual Studio with "Desktop development with C++", and Qt 6 (MSVC 2022 64-bit).

1. Close the app if it's running. Windows can't replace a program that's open.
2. Open this folder in Visual Studio, and choose **x64-Release** at the top.
3. Press `Ctrl+Shift+B`. The app is `out/build/x64-Release/PokeADay.exe`.

If it can't find the Qt DLLs, run `windeployqt PokeADay.exe` in that folder once.

## The code

| File | What it does |
|---|---|
| `src/main.cpp` | Starts the app. Start reading here |
| `src/PokedexWidget.cpp` | What happens when you click, scroll or type |
| `src/Pages.cpp` | What every page looks like |
| `src/Draw.cpp` | Colors, text, boxes and icons |
| `src/DexData.cpp` | Reads the Pokémon, and picks today's |
| `src/ImageStore.cpp` | Downloads pictures once and keeps them |
| `src/GameFilter.cpp`, `src/DexTracker.cpp` | The two extra windows |
| `resources/dex.json` | All the text. Made by `tools/build_windows.py`, so don't edit it by hand |

Good first changes: the colors at the top of `Draw.h`, or a new key in `keyPressEvent` in `PokedexWidget.cpp`.

## Security

- The app never listens for connections, so there's nothing for anyone to connect to.
- It only talks to `raw.githubusercontent.com/PokeAPI/sprites`, over HTTPS, and doesn't follow links elsewhere.
- Downloads must be real PNG or GIF pictures of a sensible size. Nothing that's downloaded is ever run.
- It has no accounts or passwords and sends nothing about you. Like any website, GitHub can see your IP address.
- Never put passwords or Wi-Fi details in the code. `.gitignore` keeps `secrets.h` and `.env` off GitHub.

## Credits

Data and art come from [PokéAPI](https://pokeapi.co). Anime debuts, and the checks on the trainers, come from
[Bulbapedia](https://bulbapedia.bulbagarden.net) (CC BY-NC-SA). The font is JetBrains Mono (SIL Open Font
License, in `resources/fonts`). Pokémon belongs to Nintendo / Game Freak / The Pokémon Company. This is a fan
project for personal use, so keep the repository private.
