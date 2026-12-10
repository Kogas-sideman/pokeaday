#!/bin/bash
# Starts the Pokédex full screen on the TV. setup.sh makes the Pi run this when it turns on.

cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1

# Draw with the Pi's graphics chip, straight onto the screen, with no desktop.
# The app fits itself to the TV's size.
export QT_QPA_PLATFORM=eglfs
export QT_QPA_EGLFS_INTEGRATION=eglfs_kms
export QT_QPA_EGLFS_HIDECURSOR=1            # no mouse pointer in the middle of the TV

# Messages go to a file, since the screen is busy. It starts fresh each time, so it never fills the card.
exec ./build/PokeADay --tv 2> "$HOME/pokedex-tv.log"
