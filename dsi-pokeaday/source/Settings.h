/*
  Settings.h - the choices on the settings page, kept in settings.txt on the card.

  The file is one "name=value" a line, like:
    region=Kanto   style=art   sprites=moving   cries=on   volume=60   cryKind=new
  Anything it doesn't understand is skipped, so a damaged file just means the usual choices.
*/
#pragma once
#include "DexData.h"
#include "Regions.h"

struct Settings {
  int region = 0;             // in REGION_NAMES: 0 is All
  int style = 0;              // in STYLES: ART, PIXEL, 3D
  bool moving = true;         // pixel sprites move (only up to #649 have moving ones)
  bool cries = true;          // a Pokemon says its cry when it opens
  int volume = 60;            // 0 to 100, in steps of 10
  bool oldCries = false;      // the Game Boy cries instead of the new ones
};

Settings settings;

const char* const STYLE_KEYS[3] = { "art", "pixel", "3d" };

void loadSettings() {
  settings = Settings();
  char path[160];
  snprintf(path, sizeof(path), "%s/settings.txt", FOLDER);
  FILE* file = fopen(path, "rb");
  if (!file) return;
  char line[64];
  while (fgets(line, sizeof(line), file)) {
    line[strcspn(line, "\r\n")] = '\0';
    char* value = strchr(line, '=');
    if (!value) continue;
    *value++ = '\0';
    if (!strcmp(line, "region")) {
      settings.region = findRegion(value);
    } else if (!strcmp(line, "style")) {
      for (int i = 0; i < 3; i++) if (!strcmp(value, STYLE_KEYS[i])) settings.style = i;
    } else if (!strcmp(line, "sprites")) {
      if (!strcmp(value, "still")) settings.moving = false;
      else if (!strcmp(value, "moving")) settings.moving = true;
    } else if (!strcmp(line, "cries")) {
      if (!strcmp(value, "off")) settings.cries = false;
      else if (!strcmp(value, "on")) settings.cries = true;
    } else if (!strcmp(line, "volume")) {
      int v = atoi(value);
      if (value[0] >= '0' && value[0] <= '9' && v >= 0 && v <= 100) settings.volume = v / 10 * 10;
    } else if (!strcmp(line, "cryKind")) {
      if (!strcmp(value, "gameboy")) settings.oldCries = true;
      else if (!strcmp(value, "new")) settings.oldCries = false;
    }
  }
  fclose(file);
}

void saveSettings() {
  char path[160];
  snprintf(path, sizeof(path), "%s/settings.txt", FOLDER);
  FILE* file = fopen(path, "wb");
  if (!file) return;
  fprintf(file, "region=%s\nstyle=%s\nsprites=%s\ncries=%s\nvolume=%d\ncryKind=%s\n",
          REGION_NAMES[limit(settings.region, 0, REGION_COUNT - 1)], STYLE_KEYS[limit(settings.style, 0, 2)],
          settings.moving ? "moving" : "still", settings.cries ? "on" : "off", settings.volume,
          settings.oldCries ? "gameboy" : "new");
  fclose(file);
}
