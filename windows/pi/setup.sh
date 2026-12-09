#!/bin/bash
# Sets up a Raspberry Pi to show the Pokédex full screen on a TV. It starts by itself when the Pi turns on.
#
# Run it once on the Pi, as your normal user (not with sudo). If the code is on the SD card:
#     bash /boot/firmware/pokeaday/pi/setup.sh
# Running it again later updates the app from the same folder.

set -euo pipefail                       # stop at the first thing that goes wrong

SOURCE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"     # the folder with the app's code, above this script
APP="$HOME/pokeaday"                                            # where it gets copied and built

if [ "$(id -u)" -eq 0 ]; then
    echo "Run this without sudo. It asks for your password when it needs it."
    exit 1
fi
if [ ! -f "$SOURCE/CMakeLists.txt" ] || [ ! -d "$SOURCE/src" ]; then
    echo "Can't find the app's code in $SOURCE"
    exit 1
fi

echo
echo "== 1/4  Installing what the app needs. The first time takes a while =="
sudo apt-get update
sudo apt-get install -y build-essential cmake qt6-base-dev fonts-dejavu-core

echo
echo "== 2/4  Copying the code to $APP =="
mkdir -p "$APP"
if [ "$SOURCE" != "$APP" ]; then
    rm -rf "$APP/src" "$APP/resources" "$APP/pi"                # old copies, so deleted files don't linger
    cp -r "$SOURCE/src" "$SOURCE/resources" "$SOURCE/pi" "$SOURCE/CMakeLists.txt" "$APP/"
fi

echo
echo "== 3/4  Building. About 10 minutes on a Pi 3 =="
cmake -S "$APP" -B "$APP/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$APP/build" -j 2       # 2 at a time, so a Pi 3 doesn't run out of memory

echo
echo "== 4/4  Starting it when the Pi turns on =="
sudo usermod -aG video,input "$USER"                          # allowed to draw on the screen and read the keyboard
if command -v raspi-config > /dev/null; then
    sudo raspi-config nonint do_boot_behaviour B2               # log in on the TV by itself, no desktop
else
    echo "No raspi-config here, so turn on automatic login yourself."
fi

# Start the Pokedex at that login. Only on the TV (tty1), never over SSH.
PROFILE="$HOME/.profile"
if [ -f "$HOME/.bash_profile" ]; then PROFILE="$HOME/.bash_profile"; fi     # bash reads only this one if it's there
if ! grep -qF "# Pokedex TV" "$PROFILE" 2> /dev/null; then
    cat >> "$PROFILE" << 'EOF'

# Pokedex TV: start the Pokedex on the TV's screen. Press any key during the countdown to get a terminal instead.
if [ "$(tty)" = /dev/tty1 ] && [ -x "$HOME/pokeaday/build/PokeADay" ]; then
    echo "Starting the Pokedex. Press any key for a terminal instead."
    if ! read -r -s -n 1 -t 5; then
        exec bash "$HOME/pokeaday/pi/start-tv.sh"
    fi
fi
EOF
fi

# Linux turns the screen off after 10 minutes with no typing. Not on a TV that's for looking at.
CMDLINE=/boot/firmware/cmdline.txt
if [ ! -f "$CMDLINE" ]; then CMDLINE=/boot/cmdline.txt; fi
if [ -f "$CMDLINE" ] && ! grep -q "consoleblank" "$CMDLINE"; then
    sudo sed -i '1 s/$/ consoleblank=0/' "$CMDLINE"            # it's all one line
fi

echo
echo "All done. Restart the Pi and the Pokédex comes up on the TV:"
echo "    sudo reboot"
