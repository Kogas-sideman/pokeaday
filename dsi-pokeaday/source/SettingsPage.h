/*
  SettingsPage.h - the settings page, opened with the gear on the bar. The same choices as the
  Windows version's settings, without the ones only a computer has (window size, always on top).

    REGION ........ All, Kanto ... Paldea: which games' entries the DEX page shows
    ART STYLE ..... ART, PIXEL, 3D
    PIXEL SPRITES . Moving or Still
    CRIES ......... On or Off, quieter (-) or louder (+), New or Game Boy
*/
#pragma once

enum SettingRow { ROW_REGION, ROW_STYLE, ROW_SPRITES, ROW_CRIES, ROW_VOLUME, ROW_KIND, ROW_NONE };

const int SETTINGS_LABEL_X = 6;
const int SETTINGS_CHIPS_X = 90;

// Where each choice's button is. Returns a box with no width if there's no such choice.
Box settingsBox(int row, int i) {
  switch (row) {
    case ROW_REGION:  return i < 6 ? Box{ 3 + i * 42, 39, 40, 16 } : Box{ 3 + (i - 6) * 42, 57, 40, 16 };
    case ROW_STYLE:   return { SETTINGS_CHIPS_X + i * 54, 77, 50, 16 };
    case ROW_SPRITES: return { SETTINGS_CHIPS_X + i * 54, 96, 50, 16 };
    case ROW_CRIES:   return { SETTINGS_CHIPS_X + i * 38, 115, 34, 16 };
    case ROW_VOLUME:  return i == 0 ? Box{ 170, 115, 22, 16 } : Box{ 230, 115, 22, 16 };
    case ROW_KIND:    return { SETTINGS_CHIPS_X + i * 56, 134, 52, 16 };
  }
  return { 0, 0, 0, 0 };
}

int settingsChoiceCount(int row) {
  switch (row) {
    case ROW_REGION:  return REGION_COUNT;
    case ROW_STYLE:   return STYLE_COUNT;
    case ROW_VOLUME:  return 2;
    default:          return 2;
  }
}

// Which button is at (x, y)? Returns false if none.
bool settingsHit(int x, int y, int* row, int* choice) {
  for (int r = ROW_REGION; r < ROW_NONE; r++) {
    for (int i = 0; i < settingsChoiceCount(r); i++) {
      if (settingsBox(r, i).contains(x, y)) {
        *row = r;
        *choice = i;
        return true;
      }
    }
  }
  return false;
}

void drawChoice(int row, int i, const char* label, bool chosen) {
  drawButton(settingsBox(row, i), label, chosen ? COLOR_ACCENT : COLOR_SOFT, chosen);
}

void drawSettingsPage() {
  drawText("REGION", SETTINGS_LABEL_X, PAGE_Y + 2, FONT_TINY, COLOR_DIM);
  drawRight("Which games' entries", SCREEN_W - 6, PAGE_Y + 2, FONT_TINY, COLOR_DIM);
  for (int i = 0; i < REGION_COUNT; i++) drawChoice(ROW_REGION, i, REGION_NAMES[i], settings.region == i);

  drawText("ART STYLE", SETTINGS_LABEL_X, 79, FONT_TINY, COLOR_DIM);
  for (int i = 0; i < STYLE_COUNT; i++) drawChoice(ROW_STYLE, i, STYLES[i].label, settings.style == i);

  drawText("PIXEL SPRITES", SETTINGS_LABEL_X, 98, FONT_TINY, COLOR_DIM);
  drawChoice(ROW_SPRITES, 0, "Moving", settings.moving);
  drawChoice(ROW_SPRITES, 1, "Still", !settings.moving);

  drawText("CRIES", SETTINGS_LABEL_X, 117, FONT_TINY, COLOR_DIM);
  drawChoice(ROW_CRIES, 0, "On", settings.cries);
  drawChoice(ROW_CRIES, 1, "Off", !settings.cries);
  drawChoice(ROW_VOLUME, 0, "-", false);
  drawChoice(ROW_VOLUME, 1, "+", false);
  char volume[8];
  snprintf(volume, sizeof(volume), "%d%%", settings.volume);
  drawCentered(volume, 211, 117, FONT_TINY, COLOR_TEXT);
  drawChoice(ROW_KIND, 0, "New", !settings.oldCries);
  drawChoice(ROW_KIND, 1, "Game Boy", settings.oldCries);
}
