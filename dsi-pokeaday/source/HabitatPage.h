/*
  HabitatPage.h - a habitat: every Pokemon that lives in one biome, like the Windows version's.

  Top screen:     the biome's painted scene, its name, how many live there and how many you've seen
  Bottom screen:  bar (previous biome, the name: tap it for all 17, next biome, close),
                  a grid of the Pokemon living there (a tick on the ones you've seen), and the pager

  It opens from LIVES IN on the DEX page. The + pad moves the highlight, A opens it, L and R go to the
  previous or next biome, and B closes it (or the list of biomes, if that's open).
*/
#pragma once

const int HABITAT_COLUMNS = 5, HABITAT_ROWS = 2;
const int HABITAT_PER_SCREEN = HABITAT_COLUMNS * HABITAT_ROWS;
const int HABITAT_CELL_W = 50, HABITAT_CELL_H = 58;
const int SCENE_W = 256, SCENE_H = 144;

int habitat = -1;                 // which biome is open, or -1 for none
int habitatScreen = 0;            // which screenful of its Pokemon
int habitatCursor = 0;            // the highlighted one (a place in its members)
bool pickingBiome = false;        // the list of all biomes instead of the grid

// The scene: its width and height, then its pixels in the screen's own colors
uint16_t scene[2 + SCENE_W * SCENE_H];

// ===================== WHERE THINGS ARE =====================

const Box HABITAT_PREVIOUS = { 3, 2, 30, 20 };
const Box HABITAT_NAME = { 37, 2, 144, 20 };
const Box HABITAT_NEXT = { 185, 2, 30, 20 };
const Box HABITAT_CLOSE = { 223, 2, 30, 20 };

Box habitatCell(int slot) {
  return { 3 + slot % HABITAT_COLUMNS * HABITAT_CELL_W, PAGE_Y + 2 + slot / HABITAT_COLUMNS * HABITAT_CELL_H,
           HABITAT_CELL_W - 1, HABITAT_CELL_H - 2 };
}

Box biomeChoice(int i) {
  return { 3 + i % 3 * 84, PAGE_Y + 4 + i / 3 * 22, 82, 18 };
}

// LIVES IN, on the DEX page: one or two buttons
Box livesInBox(int i, int bottom) {
  return { 64 + i * 96, bottom - 17, 92, 16 };
}

// ===================== WHAT'S IN A HABITAT =====================

int habitatSeen(int b) {
  int count = 0;
  for (int i = 0; i < biomes[b].count; i++) count += wasSeen(biomes[b].members[i].id);
  return count;
}

int habitatScreens() {
  return habitat < 0 ? 1 : larger(1, (biomes[habitat].count + HABITAT_PER_SCREEN - 1) / HABITAT_PER_SCREEN);
}

// The biomes the Pokemon on screen lives in, in this form. Puts up to two in "found" and says how many.
int livesInBiomes(int found[2]) {
  char id[24];
  int count = 0;
  const char* list = biomesOf(pokemon, currentForm().key);
  for (int i = 0; count < 2 && itemOf(list, i, id, sizeof(id)); i++) {
    int b = findBiome(id);
    if (b >= 0) found[count++] = b;
  }
  return count;
}

// ===================== OPENING AND MOVING =====================

void loadScene(int b) {
  void* buffer = scene;
  if (!loadFromPack("scenes", 0, b, buffer, sizeof(scene))) scene[0] = 0;      // no picture: just a color
}

// Opens a biome, with the highlight on the Pokemon on screen if it lives there
void openHabitat(int b) {
  if (b < 0 || b >= biomeCount) return;
  habitat = b;
  pickingBiome = false;
  habitatCursor = 0;
  for (int i = 0; i < biomes[b].count; i++) {
    if (biomes[b].members[i].id == pokemon.id && biomes[b].members[i].key == currentForm().key) {
      habitatCursor = i;
      break;
    }
  }
  habitatScreen = habitatCursor / HABITAT_PER_SCREEN;
  loadScene(b);
  topChanged = bottomChanged = true;
}

void closeHabitat() {
  habitat = -1;
  pickingBiome = false;
  topChanged = bottomChanged = true;
}

// The + pad: along by dx, down by dy. Going past a screenful's edge turns to the next one.
void moveHabitatCursor(int dx, int dy) {
  if (habitat < 0 || biomes[habitat].count == 0) return;
  habitatCursor = limit(habitatCursor + dx + dy * HABITAT_COLUMNS, 0, biomes[habitat].count - 1);
  habitatScreen = habitatCursor / HABITAT_PER_SCREEN;
  bottomChanged = true;
}

void turnHabitatScreen(int direction) {
  int screens = habitatScreens();
  habitatScreen = (habitatScreen + direction + screens) % screens;
  habitatCursor = limit(habitatScreen * HABITAT_PER_SCREEN + habitatCursor % HABITAT_PER_SCREEN, 0,
                        larger(0, biomes[habitat].count - 1));
  bottomChanged = true;
}

// ===================== DRAWING =====================

void drawHabitatTop() {
  canvas = topCanvas;
  drawHeader();
  if (scene[0] == SCENE_W && scene[1] == SCENE_H) {
    memcpy(canvas + ART_Y * SCREEN_W, scene + 2, sizeof(uint16_t) * SCENE_W * SCENE_H);
  } else {
    fillRect(0, ART_Y, SCREEN_W, SCENE_H, COLOR_PANEL);
  }

  // How many live here, on a dark strip along the bottom of the scene
  const Biome& b = biomes[habitat];
  fillRect(0, NAME_Y - 18, SCREEN_W, 18, COLOR_BLACK, 20);
  char text[64];
  snprintf(text, sizeof(text), "%d Pok\x80mon live here \x85 you've seen %d", b.count, habitatSeen(habitat));
  drawCentered(text, SCREEN_W / 2, NAME_Y - 15, FONT_TINY, COLOR_TEXT);

  fillRect(0, NAME_Y, SCREEN_W, SCREEN_H - NAME_Y, COLOR_SURFACE);
  fillRect(0, NAME_Y, SCREEN_W, 2, COLOR_ACCENT);
  drawIcon(ICON_LEAF, 8, NAME_Y + 7, 16, 16, COLOR_ACCENT);
  char name[24];
  capitals(b.name, name, sizeof(name));
  drawText(name, 30, NAME_Y + 4, FONT_LARGE, COLOR_TEXT);
  drawRight("HABITAT", SCREEN_W - 8, NAME_Y + 9, FONT_TINY, COLOR_DIM, 1);
}

void drawHabitatBar() {
  fillRect(0, 0, SCREEN_W, BAR_H, COLOR_SURFACE);
  fillRect(0, BAR_H, SCREEN_W, 1, COLOR_ACCENT);
  drawArrow(HABITAT_PREVIOUS, false);
  drawArrow(HABITAT_NEXT, true);
  drawBox(HABITAT_NAME.x, HABITAT_NAME.y, HABITAT_NAME.w, HABITAT_NAME.h, 4, pickingBiome ? mix(COLOR_PANEL, COLOR_ACCENT, 8) : COLOR_PANEL,
          pickingBiome ? COLOR_ACCENT : COLOR_LINE);
  drawIcon(ICON_LEAF, HABITAT_NAME.x + 6, HABITAT_NAME.y + 4, 12, 12, COLOR_ACCENT);
  drawText(biomes[habitat].name, HABITAT_NAME.x + 24, HABITAT_NAME.y + 3, FONT_BODY, COLOR_TEXT);
  drawIcon(ICON_DOWN, HABITAT_NAME.x + HABITAT_NAME.w - 16, HABITAT_NAME.y + 7, 9, 6, COLOR_DIM);
  drawBox(HABITAT_CLOSE.x, HABITAT_CLOSE.y, HABITAT_CLOSE.w, HABITAT_CLOSE.h, 4, COLOR_PANEL, COLOR_LINE);
  drawCentered("X", HABITAT_CLOSE.x + HABITAT_CLOSE.w / 2, HABITAT_CLOSE.y + 3, FONT_BODY, COLOR_SOFT);
}

void drawBiomePicker() {
  for (int i = 0; i < biomeCount; i++) {
    drawButton(biomeChoice(i), biomes[i].name, i == habitat ? COLOR_ACCENT : COLOR_SOFT, i == habitat);
  }
}

void drawHabitatGrid() {
  const Biome& b = biomes[habitat];
  for (int slot = 0; slot < HABITAT_PER_SCREEN; slot++) {
    int i = habitatScreen * HABITAT_PER_SCREEN + slot;
    if (i >= b.count) break;
    const Member& m = b.members[i];
    Box cell = habitatCell(slot);
    bool highlighted = (i == habitatCursor);
    int position = findInDex(m.id);
    drawBox(cell.x, cell.y, cell.w, cell.h, 5, highlighted ? mix(COLOR_PANEL, COLOR_ACCENT, 6) : COLOR_PANEL,
            highlighted ? COLOR_ACCENT : COLOR_LINE);
    if (position < 0) {                   // not on this card
      drawCentered("?", cell.x + cell.w / 2, cell.y + 14, FONT_LARGE, COLOR_DIM);
      continue;
    }
    if (loadPicture(mini, "mini", m.id, m.key)) drawPicture(mini, cell.x + 4, cell.y + 1, 40);
    char name[24];
    snprintf(name, sizeof(name), "%s", dex[position].name);
    if ((int)strlen(name) > 7) {          // too long: "Great Tusk" becomes "Great."
      int end = 6;
      while (end > 1 && name[end - 1] == ' ') end--;
      strcpy(name + end, ".");
    }
    drawCentered(name, cell.x + cell.w / 2, cell.y + 42, FONT_TINY, m.key != m.id ? COLOR_GOLD : COLOR_TEXT);
    if (wasSeen(m.id)) drawIcon(ICON_CHECK, cell.x + cell.w - 13, cell.y + 3, 10, 10, COLOR(0x6FD38A));
  }
  if (b.count == 0) drawNothing("Nobody lives here");
  drawPager(habitatScreen, habitatScreens());
}

void drawHabitatBottom() {
  canvas = bottomCanvas;
  fillRect(0, 0, SCREEN_W, SCREEN_H, COLOR_BG);
  if (pickingBiome) drawBiomePicker();
  else drawHabitatGrid();
  drawHabitatBar();
  drawTabs();
}

// The LIVES IN row on the DEX page, with its bottom at "bottom"
void drawLivesIn(int bottom) {
  int found[2];
  int count = livesInBiomes(found);
  if (count == 0) return;
  drawText("LIVES IN", 8, bottom - 15, FONT_TINY, COLOR_DIM);
  for (int i = 0; i < count; i++) {
    Box box = livesInBox(i, bottom);
    drawBox(box.x, box.y, box.w, box.h, 4, COLOR_PANEL, COLOR(0x6FD38A));
    drawText(biomes[found[i]].name, box.x + 5, box.y + 1, FONT_TINY, COLOR_TEXT);
    drawIcon(ICON_RIGHT, box.x + box.w - 10, box.y + 4, 6, 8, COLOR(0x6FD38A));
  }
}
