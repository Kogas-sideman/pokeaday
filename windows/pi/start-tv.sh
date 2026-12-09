#!/bin/bash
# Starts the Pokédex full screen on the TV. setup.sh makes the Pi run this when it turns on.

cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1

# How big the screen is, like 1920x1080
size=$(grep -oE '[0-9]+x[0-9]+' /sys/class/graphics/fb0/modes 2> /dev/null | head -n 1)
if [ -z "$size" ]; then size=$(tr ',' 'x' 2> /dev/null < /sys/class/graphics/fb0/virtual_size); fi
width=${size%x*}
height=${size#*x}

# Make the 720 x 480 Pokédex as big as fits. Qt then draws everything at that size, so it stays sharp.
QT_SCALE_FACTOR=$(awk -v w="${width:-0}" -v h="${height:-0}" \
    'BEGIN { s = w / 720; if (h / 480 < s) s = h / 480; if (s < 1) s = 1; printf "%.3f", s }')
export QT_SCALE_FACTOR

# Draw straight onto the screen, with no desktop
if [ -e /dev/fb0 ]; then
    export QT_QPA_PLATFORM=linuxfb
else
    export QT_QPA_PLATFORM=eglfs
fi

# Messages go to a file, since the screen is busy. It starts fresh each time, so it never fills the card.
exec ./build/PokeADay --tv 2> "$HOME/pokedex-tv.log"
