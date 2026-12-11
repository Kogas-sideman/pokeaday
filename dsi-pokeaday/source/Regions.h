/*
  Regions.h - which games happened in which region, so the DEX page can show only one region's
  entries. The same lists as the Windows version (windows/src/Regions.cpp).
*/
#pragma once
#include "DexData.h"

const int REGION_COUNT = 11;
const char* const REGION_NAMES[REGION_COUNT] = {
  "All", "Kanto", "Johto", "Hoenn", "Sinnoh", "Hisui", "Unova", "Kalos", "Alola", "Galar", "Paldea",
};
// The games of each region, separated by commas (none for "All")
const char* const REGION_GAMES[REGION_COUNT] = {
  "",
  "red,blue,yellow,firered,leafgreen,lets-go-pikachu,lets-go-eevee",
  "gold,silver,crystal,heartgold,soulsilver",
  "ruby,sapphire,emerald,omega-ruby,alpha-sapphire",
  "diamond,pearl,platinum,brilliant-diamond,shining-pearl",
  "legends-arceus",
  "black,white,black-2,white-2",
  "x,y,legends-za",
  "sun,moon,ultra-sun,ultra-moon",
  "sword,shield",
  "scarlet,violet",
};

// Finds a region by its name. Unknown names give 0, "All".
int findRegion(const char* name) {
  for (int i = 0; i < REGION_COUNT; i++) {
    if (!strcmp(name, REGION_NAMES[i])) return i;
  }
  return 0;
}

// Is one of this entry's games in the region?
bool entryInRegion(const DexEntry& entry, int region) {
  if (region <= 0 || region >= REGION_COUNT) return true;
  char game[32], other[32];
  for (int i = 0; itemOf(entry.games, i, game, sizeof(game)); i++) {
    for (int j = 0; itemOf(REGION_GAMES[region], j, other, sizeof(other)); j++) {
      if (!strcmp(game, other)) return true;
    }
  }
  return false;
}

// Puts the numbers of the entries to show in "out" and says how many. If the region has none,
// it shows them all and sets fellBack, like Windows does.
int entriesFor(const Pokemon& p, int region, int* out, int room, bool* fellBack) {
  int count = 0;
  for (int i = 0; i < p.entries.count && count < room; i++) {
    if (entryInRegion(p.entries[i], region)) out[count++] = i;
  }
  if (fellBack) *fellBack = false;
  if (count > 0) return count;
  if (fellBack) *fellBack = region > 0 && p.entries.count > 0;
  for (int i = 0; i < p.entries.count && count < room; i++) out[count++] = i;
  return count;
}
