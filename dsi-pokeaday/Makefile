# Builds pokeaday.nds with BlocksDS. Install it (https://blocksds.skylyrac.net/docs/setup/), open its
# terminal in this folder and type: make
# GitHub builds it the same way on every push (see .github/workflows/dsi.yml).

NAME          := pokeaday
GAME_TITLE    := Poke-A-Day
GAME_SUBTITLE := A new Pokemon every day
GAME_AUTHOR   := Cj
GAME_ICON     := icon.gif

SOURCEDIRS    := source
INCLUDEDIRS   := source
LIBS          := -lnds9
LIBDIRS       := $(BLOCKSDS)/libs/libnds

BLOCKSDS      ?= /opt/blocksds/core
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
