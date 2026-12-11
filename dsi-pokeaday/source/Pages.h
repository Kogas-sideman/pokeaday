/*
  Pages.h - what both screens look like. The style comes from the Poke-A-Day widget.

  Top screen, from top to bottom:
    0    header: the blue light, the title and the countdown
    20   the picture
    164  the name and types

  Bottom screen:
    0    bar: previous, settings, shiny, cry, list, next
    25   the page itself
    162  tabs: DEX, STATS, EVO, FORMS, ANATOMY, MORE (the same as the Windows version)
*/
#pragma once

#include "DexData.h"
#include "Habitats.h"
#include "Regions.h"
#include "Settings.h"
#include "Animation.h"
#include "Hardware.h"
#include "Draw.h"

// ===================== LAYOUT AND COLORS =====================

const int HEADER_H = 20;
const int ART_Y = 20, ART_H = 144;
const int NAME_Y = 164;

const int BAR_H = 24;
const int PAGE_Y = 25;
const int TABS_Y = 162;
const int PAGER_H = 18;
const int PAGER_Y = TABS_Y - PAGER_H;
const int SUBTABS_H = 18;                 // the row of small tabs on the MORE page

const uint16_t COLOR_BG = COLOR(0x0A0A0A);
const uint16_t COLOR_SURFACE = COLOR(0x151519);
const uint16_t COLOR_PANEL = COLOR(0x202024);
const uint16_t COLOR_LINE = COLOR(0x3A3A40);
const uint16_t COLOR_ACCENT = COLOR(0xE0453A);       // the widget's red, a bit brighter for this screen
const uint16_t COLOR_TEXT = COLOR(0xF8F8F8);
const uint16_t COLOR_SOFT = COLOR(0xC8C8CC);
const uint16_t COLOR_DIM = COLOR(0x98989F);
const uint16_t COLOR_BLACK = COLOR(0x101010);
const uint16_t COLOR_GOLD = COLOR(0xFFDD57);
const uint16_t COLOR_PERSON = COLOR(0x8FA3B5);

// The first six are the tabs. LIST and SETTINGS open from the bar.
enum Page { PAGE_DEX, PAGE_STATS, PAGE_EVO, PAGE_FORMS, PAGE_ANATOMY, PAGE_MORE, PAGE_LIST, PAGE_SETTINGS, PAGE_COUNT };
const int TAB_COUNT = 6;
const char* const PAGE_NAMES[PAGE_COUNT] = { "DEX", "STATS", "EVO", "FORMS", "ANATOMY", "MORE", "LIST", "SETTINGS" };
const Icon* const PAGE_ICONS[PAGE_COUNT] = { &ICON_DEX, &ICON_STATS, &ICON_EVO, &ICON_FORMS, &ICON_BODY, &ICON_MORE,
                                             &ICON_LIST, &ICON_GEAR };

// Picture styles: what the button says, and the folders on the card
struct ArtStyle {
  const char* label;
  const char* folder;
  const char* shinyFolder;
};
const int STYLE_COUNT = 3;
const ArtStyle STYLES[STYLE_COUNT] = {
  { "ART", "art", "art_s" },
  { "PIXEL", "pixel", "pixel_s" },
  { "3D", "home", "home_s" },
};

enum MoreView { MORE_TRAINERS, MORE_ANIME, MORE_COUNT };
const char* const MORE_NAMES[MORE_COUNT] = { "TRAINERS", "ANIME" };

// ===================== WHAT'S ON SCREEN =====================

// Set these when something changes, and main.cpp redraws that screen
bool topChanged = true, bottomChanged = true;
bool artChanged = false;                  // only the picture area of the top screen (a moving sprite)

int current = 0;                  // position in dex (not the dex number)
Pokemon pokemon;                  // full details of the one on screen
int formIndex = 0;                // which of its forms, 0 is the normal one

int page = PAGE_DEX;
int subPage = 0;                  // DEX, EVO, FORMS, TRAINERS, ANIME: which screenful
int moreView = MORE_TRAINERS;     // MORE: which small tab
bool shiny = false;

int listTop = 0;                  // LIST: the first one showing
bool trackerOpen = false;         // LIST: the dex tracker instead of the list

int todaysId = 0;                 // the Pokemon of the day
int secondsLeft = 0;              // until the next one

Picture picture;                  // the big one
Picture mini;                     // a small one, reused for each item in a list

const Form& currentForm() {
  static const Form NONE = { 0, "", { "", "" }, 0, 0, { 0, 0, 0, 0, 0, 0 }, "" };
  return pokemon.forms.count ? pokemon.forms[formIndex] : NONE;        // NONE if the file couldn't be read
}

uint16_t typeColor(int i) {
  const Form& form = currentForm();
  return lookUp(TYPES, form.types[i][0] ? form.types[i] : form.types[0]).color;
}

// ===================== SMALL PARTS =====================

struct Box {
  int x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// A glowing glass light, like the one on the widget
void drawLight(int x, int y, float radius) {
  fillCircle(x, y, radius + 1.5f, COLOR(0x303038));
  fillCircle(x, y, radius, COLOR(0x174A6E));
  fillCircle(x, y, radius * 0.8f, COLOR(0x2471A3));
  fillCircle(x - radius * 0.1f, y - radius * 0.1f, radius * 0.5f, COLOR(0x5DADE2));
  fillCircle(x - radius * 0.35f, y - radius * 0.35f, radius > 6 ? radius * 0.22f : 1.0f, COLOR(0xE8F6FF));
}

void drawIconIn(const Box& b, const Icon& icon, int w, int h, uint16_t color) {
  drawIcon(icon, b.x + (b.w - w) / 2, b.y + (b.h - h) / 2, w, h, color);
}

void drawArrow(const Box& b, bool right) {
  drawBox(b.x, b.y, b.w, b.h, 4, COLOR_PANEL, COLOR_LINE);
  drawIconIn(b, right ? ICON_RIGHT : ICON_LEFT, 8, 10, COLOR_ACCENT);
}

void drawButton(const Box& b, const char* label, uint16_t color, bool active = false) {
  drawBox(b.x, b.y, b.w, b.h, 4, active ? mix(COLOR_PANEL, color, 8) : COLOR_PANEL, active ? color : COLOR_LINE);
  drawCentered(label, b.x + b.w / 2, b.y + (b.h - FONT_TINY.h) / 2, FONT_TINY, color);
}

void drawTypeBadge(const char* type, int x, int y, int width) {
  NamedColor t = lookUp(TYPES, type);
  fillRound(x, y, width, 16, 4, mix(t.color, COLOR_BLACK, 10));          // darker edge at the bottom
  fillRound(x, y, width, 15, 4, t.color);
  drawCentered(t.label, x + width / 2, y + 1, FONT_TINY, COLOR_BLACK);
}

// "<  3 / 12  >" at the bottom of a page
const Box PAGER_LEFT = { 6, PAGER_Y, 40, PAGER_H - 2 };
const Box PAGER_RIGHT = { SCREEN_W - 46, PAGER_Y, 40, PAGER_H - 2 };

void drawPager(int position, int count) {
  if (count < 2) return;
  drawArrow(PAGER_LEFT, false);
  drawArrow(PAGER_RIGHT, true);
  char text[24];
  snprintf(text, sizeof(text), "%d / %d", position + 1, count);
  drawCentered(text, SCREEN_W / 2, PAGER_Y + 1, FONT_BODY, COLOR_SOFT);
}

void drawNothing(const char* line1, const char* line2 = "") {
  const int y = (PAGE_Y + TABS_Y) / 2;
  drawCentered(line1, SCREEN_W / 2, y - 12, FONT_BODY, COLOR_SOFT);
  drawCentered(line2, SCREEN_W / 2, y + 5, FONT_TINY, COLOR_DIM);
}

// Tenths as text: 17 becomes "1.7"
const char* tenths(int value, char* text, int size) {
  snprintf(text, size, "%d.%d", value / 10, value % 10);
  return text;
}

const char* feetAndInches(int tenthsOfMeters, char* text, int size) {
  int inches = (tenthsOfMeters * 3937 + 500) / 1000;
  if (inches >= 12) snprintf(text, size, "%d'%d\"", inches / 12, inches % 12);
  else snprintf(text, size, "%d\"", inches);
  return text;
}

// A glow in the Pokemon's type colors. With two types, it goes from one to the other.
void drawGlow(int top, int height) {
  uint16_t a = typeColor(0), b = typeColor(1);
  const int centerY = height / 2;
  const int reach = 138 * 138;                      // the glow has faded out this far from the center
  static int red[SCREEN_W], green[SCREEN_W], blue[SCREEN_W];             // the color of each column
  for (int x = 0; x < SCREEN_W; x++) {
    int part = limit((x - 56) * 256 / 144, 0, 256);                      // how much of the second color
    red[x] = (redOf(a) * (256 - part) + redOf(b) * part) >> 8;
    green[x] = (greenOf(a) * (256 - part) + greenOf(b) * part) >> 8;
    blue[x] = (blueOf(a) * (256 - part) + blueOf(b) * part) >> 8;
  }
  for (int y = 0; y < height; y++) {
    uint16_t* row = canvas + (top + y) * SCREEN_W;
    int dy = y - centerY;
    for (int x = 0; x < SCREEN_W; x++) {
      int dx = x - SCREEN_W / 2;
      int strength = 256 - (dx * dx + dy * dy) * 256 / reach;
      if (strength < 0) strength = 0;
      strength = (strength * strength >> 8) * 110 >> 8;                  // 110 out of 256 in the middle
      row[x] = smoothColor(8 + (red[x] * strength >> 8), 8 + (green[x] * strength >> 8),
                           8 + (blue[x] * strength >> 8), x, y);
    }
  }
}

// A scanner look: faint dots, and a bracket in each corner
void drawScanner(int top, int height) {
  for (int y = top + 12; y < top + height; y += 12) {
    for (int x = 8; x < SCREEN_W; x += 12) drawPixel(x, y, COLOR_WHITE, 4);
  }
  uint16_t color = mix(typeColor(0), COLOR_WHITE, 8);
  for (int side = 0; side < 2; side++) {
    int x = side ? SCREEN_W - 7 : 5;
    int lineX = side ? SCREEN_W - 17 : 5;
    fillRect(x, top + 5, 2, 12, color, 20);
    fillRect(lineX, top + 5, 12, 2, color, 20);
    fillRect(x, top + height - 17, 2, 12, color, 20);
    fillRect(lineX, top + height - 7, 12, 2, color, 20);
  }
}

// ===================== TOP SCREEN =====================

void drawHeader() {
  fillRect(0, 0, SCREEN_W, HEADER_H, COLOR_SURFACE);
  fillRect(0, HEADER_H - 1, SCREEN_W, 1, COLOR_LINE);
  drawLight(12, 9, 6);
  drawText("POKE-A-DAY", 25, 3, FONT_TINY, COLOR_ACCENT, 2);
  char text[16];
  snprintf(text, sizeof(text), "%02d:%02d:%02d", secondsLeft / 3600, secondsLeft / 60 % 60, secondsLeft % 60);
  drawRight(text, SCREEN_W - 7, 2, FONT_BODY, COLOR_TEXT);
  drawText("NEXT IN", SCREEN_W - 7 - 8 * FONT_BODY.w - 50, 3, FONT_TINY, COLOR_DIM);
}

void drawTag(const char* text, int x, int y, uint16_t color) {
  drawBox(x, y, textWidth(text, FONT_TINY) + 10, 15, 4, COLOR_BG, color);
  drawText(text, x + 5, y + 1, FONT_TINY, color);
}

void drawNameBar() {
  // The background fades from the Pokemon's type color to black
  uint16_t color = typeColor(0);
  const int height = SCREEN_H - NAME_Y;
  for (int y = 0; y < height; y++) {
    int amount = 90 - 62 * y / height;              // out of 255
    for (int x = 0; x < SCREEN_W; x++) {
      canvas[(NAME_Y + y) * SCREEN_W + x] = smoothColor(8 + redOf(color) * amount / 255,
        8 + greenOf(color) * amount / 255, 8 + blueOf(color) * amount / 255, x, y);
    }
  }
  fillRect(0, NAME_Y, SCREEN_W, 2, color);

  const Form& form = currentForm();
  int x = SCREEN_W - 6;
  for (int i = 1; i >= 0; i--) {
    if (!form.types[i][0]) continue;
    x -= 52;
    drawTypeBadge(form.types[i], x, NAME_Y + 7, 50);
  }
  char name[32];
  capitals(pokemon.name, name, sizeof(name));
  const Font& font = textWidth(name, FONT_LARGE) <= x - 10 ? FONT_LARGE : FONT_MEDIUM;     // long names
  drawText(name, 7, NAME_Y + 2 + (26 - font.h) / 2, font, COLOR_TEXT);
}

// Where a moving sprite goes: half as big again, standing near the bottom of the picture area
void animationBox(int side, int* x, int* y, int* size) {
  *size = smaller(ART_H - 8, side * 3 / 2);
  *x = (SCREEN_W - *size) / 2;
  *y = larger(ART_Y, ART_Y + ART_H - *size - 10);     // big ones touch the top, never the header
}

// In HabitatPage.h, further down
extern int habitat;
void drawHabitatTop();
void drawHabitatBottom();
int habitatScreens();
int livesInBiomes(int found[2]);
void drawLivesIn(int bottom);

// The glow and scanner lines behind the picture, kept so a moving sprite can be redrawn on them
// without working them out again (that's most of the work of the top screen)
uint16_t artBackground[SCREEN_W * ART_H];

// Everything in the picture area that goes on top of the background
void drawArtForeground();

void drawTopScreen() {
  if (habitat >= 0) {
    drawHabitatTop();
    return;
  }
  canvas = topCanvas;
  drawHeader();
  drawGlow(ART_Y, ART_H);
  drawScanner(ART_Y, ART_H);
  memcpy(artBackground, canvas + ART_Y * SCREEN_W, sizeof(artBackground));
  drawArtForeground();
  drawNameBar();
}

// Only the picture area, for the next picture of a moving sprite: the kept background, then the rest
void drawArt() {
  canvas = topCanvas;
  memcpy(canvas + ART_Y * SCREEN_W, artBackground, sizeof(artBackground));
  drawArtForeground();
}

void drawArtForeground() {
  if (animation.frames > 0) {
    // A moving pixel sprite, half as big again, standing near the bottom
    int x, y, size;
    animationBox(animation.side, &x, &y, &size);
    for (int dy = -5; dy <= 5; dy++) {
      int half = size * 3 / 10;
      for (int dx = -half; dx <= half; dx++) {
        int away = dx * dx * 256 / (half * half) + dy * dy * 256 / 25;
        if (away < 256) drawPixel(SCREEN_W / 2 + dx, y + size - 3 + dy, COLOR_BLACK, (256 - away) * 22 / 256);
      }
    }
    drawAnimation(animation, frameAt(animation, frameCount() * 50 / 3), x, y, size);      // 60 frames is 1000 ms
  } else if (picture.size) {
    // A soft shadow on the floor
    const int x = (SCREEN_W - picture.size) / 2, y = ART_Y + (ART_H - picture.size) / 2;
    int middle = x + (picture.left + picture.right) / 2;
    int half = larger(4, (picture.right - picture.left) * 4 / 10);
    for (int dy = -6; dy <= 6; dy++) {
      for (int dx = -half; dx <= half; dx++) {
        int away = dx * dx * 256 / (half * half) + dy * dy * 256 / 36;
        int shadowY = y + picture.bottom - 4 + dy;
        if (away < 256 && shadowY < NAME_Y) drawPixel(middle + dx, shadowY, COLOR_BLACK, (256 - away) * 22 / 256);
      }
    }
    drawPicture(picture, x, y, picture.size);
  } else {
    drawCentered("No picture", SCREEN_W / 2, ART_Y + ART_H / 2 - 7, FONT_BODY, COLOR_DIM);
  }

  if (shiny) {
    const int STARS[][3] = { { 48, 52, 12 }, { 214, 40, 16 }, { 222, 104, 10 }, { 34, 110, 10 }, { 66, 22, 8 }, { 196, 126, 12 } };
    for (const int* s : STARS) drawIcon(ICON_STAR, s[0] - s[2] / 2, ART_Y + s[1] - s[2] / 2, s[2], s[2], COLOR_GOLD);
  }

  // Corners: the number and form on the left, what's special about it on the right
  char number[12];
  snprintf(number, sizeof(number), "#%04d", pokemon.id);
  drawText(number, 12, ART_Y + 10, FONT_MEDIUM, COLOR_SOFT);
  if (formIndex > 0) drawWrapped(currentForm().label, 12, ART_Y + 26, 10, FONT_TINY, 11, COLOR_GOLD);
  int y = ART_Y + 11;
  if (pokemon.id == todaysId) {
    drawTag("TODAY", SCREEN_W - 12 - 40, y, COLOR_ACCENT);
    y += 18;
  }
  if (pokemon.rank[0]) {
    char rank[16];
    capitals(pokemon.rank, rank, sizeof(rank));
    drawTag(rank, SCREEN_W - 12 - textWidth(rank, FONT_TINY) - 10, y, COLOR_GOLD);
  }
}

// ===================== BAR AND TABS =====================

const Box BAR_PREVIOUS = { 3, 2, 30, 20 };
const Box BAR_NEXT = { SCREEN_W - 33, 2, 30, 20 };
const Box BAR_SETTINGS = { 37, 2, 42, 20 };
const Box BAR_SHINY = { 83, 2, 42, 20 };
const Box BAR_CRY = { 129, 2, 42, 20 };
const Box BAR_LIST = { 175, 2, 44, 20 };

void drawBarButton(const Box& b, const Icon& icon, bool on, uint16_t color) {
  uint16_t shown = on ? color : COLOR_DIM;
  drawButton(b, "", shown, on);
  drawIconIn(b, icon, 14, 14, shown);
}

void drawBar() {
  fillRect(0, 0, SCREEN_W, BAR_H, COLOR_SURFACE);
  fillRect(0, BAR_H, SCREEN_W, 1, typeColor(0));
  drawArrow(BAR_PREVIOUS, false);
  drawArrow(BAR_NEXT, true);
  drawBarButton(BAR_SETTINGS, ICON_GEAR, page == PAGE_SETTINGS, COLOR_ACCENT);
  drawBarButton(BAR_SHINY, ICON_STAR, shiny, COLOR_GOLD);
  drawBarButton(BAR_CRY, ICON_SPEAKER, false, COLOR_ACCENT);
  drawBarButton(BAR_LIST, ICON_LIST, page == PAGE_LIST, COLOR_ACCENT);
}

void drawTabs() {
  fillRect(0, TABS_Y, SCREEN_W, SCREEN_H - TABS_Y, COLOR_SURFACE);
  fillRect(0, TABS_Y, SCREEN_W, 1, COLOR_LINE);
  for (int i = 0; i < TAB_COUNT; i++) {
    int left = i * SCREEN_W / TAB_COUNT, right = (i + 1) * SCREEN_W / TAB_COUNT;
    int center = (left + right) / 2;
    bool active = (i == page);
    if (active) {
      fillRect(left, TABS_Y + 1, right - left, SCREEN_H - TABS_Y - 1, COLOR_ACCENT, 4);
      fillRect(left + 4, TABS_Y, right - left - 8, 2, COLOR_ACCENT);
    }
    drawIcon(*PAGE_ICONS[i], center - 7, TABS_Y + 4, 14, 14, active ? COLOR_ACCENT : COLOR_DIM);
    drawCentered(PAGE_NAMES[i], center, TABS_Y + 18, FONT_TINY, active ? COLOR_TEXT : COLOR_DIM);
  }
}

// ===================== DEX =====================

const int ENTRY_CHARS = 34;               // letters that fit on a line
const int GAME_LINE_H = 13, ENTRY_LINE_H = 13;

// Draws the names of all the games with this entry, each in its own color. Names that don't fit
// go on the next line. Returns the next free y.
int drawGames(const char* games, int left, int y, int width) {
  int x = left;
  char key[32], another[32];
  for (int i = 0; itemOf(games, i, key, sizeof(key)); i++) {
    NamedColor game = lookUp(GAMES, key);
    bool isLast = !itemOf(games, i + 1, another, sizeof(another));
    int needed = textWidth(game.label, FONT_TINY);
    if (x > left && x + needed > left + width) {
      x = left;
      y += GAME_LINE_H;
    }
    x = drawText(game.label, x, y, FONT_TINY, readable(game.color));
    if (!isLast) x = drawText("/", x + 3, y, FONT_TINY, COLOR_DIM) + 3;
  }
  return y + GAME_LINE_H;
}

// How many lines drawGames needs for these games
int countGameLines(const char* games, int width) {
  int x = 0, lines = 1;
  char key[32], another[32];
  for (int i = 0; itemOf(games, i, key, sizeof(key)); i++) {
    NamedColor game = lookUp(GAMES, key);
    bool isLast = !itemOf(games, i + 1, another, sizeof(another));
    int needed = textWidth(game.label, FONT_TINY);
    if (x > 0 && x + needed > width) {
      x = 0;
      lines++;
    }
    x += needed + (isLast ? 0 : 6 + FONT_TINY.w);
  }
  return lines;
}

// Where the entry's box ends: above the pager when there are more entries, and above LIVES IN
int dexEntryBottom(int entryCount, bool livesIn) {
  int bottom = entryCount > 1 ? PAGER_Y : TABS_Y;
  return livesIn ? bottom - 19 : bottom;
}

// How an entry's text is drawn: big letters if they fit, or else small ones
struct EntryLook {
  const Font* font;
  int charsPerLine, lineHeight;
};

// Picks the biggest letters that fit between "top" and "bottom". Returns false if none do
// (then "look" is the smallest, and the text runs over).
bool fitEntry(const char* text, int top, int bottom, EntryLook* look) {
  static const EntryLook LOOKS[] = { { &FONT_BODY, ENTRY_CHARS, ENTRY_LINE_H }, { &FONT_TINY, 39, 11 },
                                     { &FONT_TINY, 39, 10 }, { &FONT_TINY, 39, 9 } };
  for (const EntryLook& l : LOOKS) {
    *look = l;
    if (top + countLines(text, l.charsPerLine) * l.lineHeight <= bottom) return true;
  }
  return false;
}

void drawDexPage() {
  // The category, with height and weight on the right
  const Form& form = currentForm();
  char number[16], text[40];
  drawText(pokemon.genus, 8, PAGE_Y + 3, FONT_TINY, COLOR_SOFT);
  if (form.weight > 0) {
    int length = snprintf(text, sizeof(text), "%sm ", tenths(form.height, number, sizeof(number)));
    snprintf(text + length, sizeof(text) - length, "%skg", tenths(form.weight, number, sizeof(number)));
  } else {
    snprintf(text, sizeof(text), "%sm ???kg", tenths(form.height, number, sizeof(number)));
  }
  drawRight(text, SCREEN_W - 8, PAGE_Y + 3, FONT_TINY, COLOR_DIM);

  // Only the entries from the region in the settings (all of them if it has none)
  int shown[48];
  bool fellBack = false;
  int count = entriesFor(pokemon, settings.region, shown, 48, &fellBack);
  if (fellBack) {
    char note[48];
    snprintf(note, sizeof(note), "No %s entries. Showing all.", REGION_NAMES[settings.region]);
    fillRect(0, PAGE_Y + 1, SCREEN_W, 15, COLOR_BG);       // instead of the category and size line
    drawText(note, 8, PAGE_Y + 3, FONT_TINY, COLOR_GOLD);
  }
  const int top = PAGE_Y + 17;
  int found[2];
  bool livesIn = livesInBiomes(found) > 0;
  if (livesIn) drawLivesIn(dexEntryBottom(count, false) - 1);     // LIVES IN goes under the entry
  int bottom = dexEntryBottom(count, livesIn);
  drawBox(4, top, SCREEN_W - 8, bottom - top - 2, 5, COLOR_PANEL, COLOR_LINE);
  if (count == 0) {
    drawNothing("No entries");
    return;
  }
  const DexEntry& entry = pokemon.entries[shown[limit(subPage, 0, count - 1)]];
  int y = drawGames(entry.games, 10, top + 2, SCREEN_W - 20);
  fillRect(10, y, SCREEN_W - 20, 1, COLOR_LINE);
  // A few entries are very long, so those get smaller letters, closer together
  EntryLook look;
  fitEntry(entry.text, y + 1, bottom - 4, &look);
  drawWrapped(entry.text, 9, y + 1, look.charsPerLine, *look.font, look.lineHeight, COLOR_TEXT);
  drawPager(subPage, count);
}

// ===================== STATS =====================

void drawStatsPage() {
  const Form& form = currentForm();
  int y = PAGE_Y + 3, total = 0;
  char text[40], number[16];
  for (int value : form.stats) total += value;
  drawText("BASE STATS", 8, y, FONT_TINY, COLOR_DIM, 1);
  snprintf(text, sizeof(text), "TOTAL %d", total);
  drawRight(text, SCREEN_W - 8, y, FONT_TINY, COLOR_ACCENT);

  // Bars made of blocks, going from red to green, like on the widget. 255 is the highest possible.
  const int BLOCKS = 20, barX = 70, blockW = 7;
  y += 13;
  for (int i = 0; i < 6; i++) {
    int value = limit(form.stats[i], 0, 255);
    drawText(STAT_LABELS[i], 8, y, FONT_BODY, COLOR_SOFT);
    snprintf(text, sizeof(text), "%d", form.stats[i]);
    drawRight(text, 62, y, FONT_BODY, COLOR_TEXT);
    int filled = limit((value * BLOCKS + 127) / 255, value > 0 ? 1 : 0, BLOCKS);
    uint16_t color = fromHue(smaller(120, value * 120 / 180), 205);
    for (int b = 0; b < BLOCKS; b++) {
      int x = barX + b * (blockW + 2);
      fillRect(x, y + 3, blockW, 9, b < filled ? color : COLOR_PANEL);
      if (b < filled) {
        fillRect(x, y + 3, blockW, 1, COLOR_WHITE, 9);
        fillRect(x, y + 11, blockW, 1, COLOR_BLACK, 11);
      }
    }
    y += 13;
  }

  // Height and weight on the left, abilities on the right
  y += 2;
  const int h = TABS_Y - y - 2;
  drawBox(4, y, 108, h, 5, COLOR_PANEL, COLOR_LINE);
  drawText("HT", 10, y + 4, FONT_TINY, COLOR_DIM);
  snprintf(text, sizeof(text), "%sm", tenths(form.height, number, sizeof(number)));
  drawText(text, 27, y + 4, FONT_TINY, COLOR_TEXT);
  drawRight(feetAndInches(form.height, number, sizeof(number)), 107, y + 4, FONT_TINY, COLOR_DIM);
  drawText("WT", 10, y + 20, FONT_TINY, COLOR_DIM);
  if (form.weight > 0) {
    snprintf(text, sizeof(text), "%skg", tenths(form.weight, number, sizeof(number)));
    drawText(text, 27, y + 20, FONT_TINY, COLOR_TEXT);
    snprintf(text, sizeof(text), "%dlb", (form.weight * 22046 + 50000) / 100000);
    drawRight(text, 107, y + 20, FONT_TINY, COLOR_DIM);
  } else {
    drawText("???", 27, y + 20, FONT_TINY, COLOR_TEXT);
  }

  drawBox(115, y, SCREEN_W - 119, h, 5, COLOR_PANEL, COLOR_LINE);
  char ability[48];
  int lineY = y + 2;
  if (!form.abilities[0]) drawText("Unknown", 121, lineY, FONT_TINY, COLOR_DIM);
  for (int i = 0; itemOf(form.abilities, i, ability, sizeof(ability)); i++) {
    char* hidden = strstr(ability, " (hidden)");
    if (hidden) *hidden = '\0';                     // show hidden ones in gold instead
    drawText(ability, 121, lineY, FONT_TINY, hidden ? COLOR_GOLD : COLOR_TEXT);
    if (hidden && strlen(ability) < 15) drawRight("HIDDEN", SCREEN_W - 9, lineY, FONT_TINY, mix(COLOR_PANEL, COLOR_GOLD, 18));
    lineY += 12;
  }
}

// ===================== EVO =====================

const int EVOS_PER_PAGE = 6;

// Up to 3 evolutions are wide rows. More than that go in two columns.
Box evoBox(int slot) {
  int count = pokemon.evolutions.count;
  int space = (count > EVOS_PER_PAGE ? PAGER_Y : TABS_Y) - PAGE_Y - 2;
  if (count <= 3) {
    int h = smaller(45, space / 3);
    int top = PAGE_Y + 2 + (space - h * count) / 2;
    return { 4, top + slot * h, SCREEN_W - 8, h - 2 };
  }
  int h = space / 3;
  return { 4 + slot % 2 * 125, PAGE_Y + 2 + slot / 2 * h, 123, h - 2 };
}

void drawEvoPage() {
  int count = pokemon.evolutions.count;
  for (int slot = 0; slot < EVOS_PER_PAGE; slot++) {
    int i = subPage * EVOS_PER_PAGE + slot;
    if (i >= count) break;
    const Evolution& e = pokemon.evolutions[i];
    Box b = evoBox(slot);
    int position = findInDex(e.id);
    bool isCurrent = (e.id == pokemon.id);
    uint16_t color = position >= 0 ? lookUp(TYPES, dex[position].types[0]).color : COLOR_DIM;
    drawBox(b.x, b.y, b.w, b.h, 5, mix(COLOR_PANEL, color, isCurrent ? 7 : 2), isCurrent ? COLOR_ACCENT : COLOR_LINE);

    int size = smaller(40, b.h - 2);
    if (loadPicture(mini, "mini", e.id, e.id)) drawPicture(mini, b.x + 3, b.y + (b.h - size) / 2, size);
    bool wide = count <= 3;
    int textX = b.x + size + (wide ? 12 : 5);
    int chars = (b.x + b.w - textX - 2) / FONT_TINY.w;
    const char* how = e.from == 0 ? "First stage" : e.how;
    char name[32];
    capitals(e.name, name, sizeof(name));
    const Font& nameFont = wide ? FONT_MEDIUM : FONT_TINY;
    int lines = smaller(countLines(how, chars), wide ? 2 : 3);
    int lineH = wide ? 12 : 10;
    int y = b.y + (b.h - nameFont.h - lines * lineH) / 2;
    drawText(name, textX, y, nameFont, COLOR_TEXT);
    drawWrapped(how, textX, y + nameFont.h - (wide ? 0 : 1), chars, FONT_TINY, lineH, e.from == 0 ? COLOR_DIM : COLOR_GOLD);
  }
  if (count == 1) drawCentered("Does not evolve", SCREEN_W / 2, PAGE_Y + 102, FONT_TINY, COLOR_DIM);
  drawPager(subPage, (count + EVOS_PER_PAGE - 1) / EVOS_PER_PAGE);
}

// ===================== FORMS =====================

const int FORMS_PER_PAGE = 8;

// Where the form at this position on the screen goes (0 to 7)
Box formBox(int slot) {
  int space = (pokemon.forms.count > FORMS_PER_PAGE ? PAGER_Y : TABS_Y) - PAGE_Y - 2;
  int h = space / 2;
  return { 4 + slot % 4 * 62, PAGE_Y + 2 + slot / 4 * h, 61, h - 2 };
}

void drawFormsPage() {
  int count = pokemon.forms.count;
  if (count < 2) {
    drawNothing("No other forms");
    return;
  }
  for (int slot = 0; slot < FORMS_PER_PAGE; slot++) {
    int i = subPage * FORMS_PER_PAGE + slot;
    if (i >= count) break;
    const Form& f = pokemon.forms[i];
    Box b = formBox(slot);
    bool selected = (i == formIndex);
    uint16_t color = lookUp(TYPES, f.types[0]).color;
    drawBox(b.x, b.y, b.w, b.h, 5, mix(COLOR_PANEL, color, selected ? 8 : 4), selected ? COLOR_ACCENT : COLOR_LINE);

    const int chars = (b.w - 1) / FONT_TINY.w, lineH = 10;
    int lines = countLines(f.label, chars);
    int size = limit(b.h - lines * lineH - 4, 16, 40);
    if (loadPicture(mini, "mini", pokemon.id, f.key)) {
      drawPicture(mini, b.x + (b.w - size) / 2, b.y + 1 + (b.h - lines * lineH - 4 - size) / 2, size);
    }
    drawWrapped(f.label, b.x + b.w / 2, b.y + b.h - lines * lineH - 3, chars, FONT_TINY, lineH,
                selected ? COLOR_TEXT : COLOR_SOFT, true, true);
  }
  drawPager(subPage, (count + FORMS_PER_PAGE - 1) / FORMS_PER_PAGE);
}

// ===================== MORE > SIZE =====================

const int PERSON_HEIGHT = 17;             // in tenths of a meter

// The Pokemon next to a person, standing on a floor at "floor", with room up to "top"
void drawSizeChart(int top, int floor) {
  const Form& form = currentForm();
  drawGlow(top, floor - top);
  if (!picture.size || form.height <= 0) {
    drawNothing("No size data");
    return;
  }

  // How many pixels is a tenth of a meter? Both have to fit, in height and side by side.
  int artW = picture.right - picture.left, artH = picture.bottom - picture.top;
  const float personShape = (float)ICON_PERSON.w / ICON_PERSON.h;
  float width = (float)form.height * artW / artH;
  float scale = (floor - top - 6.0f) / larger(form.height, PERSON_HEIGHT);
  float sideways = 200.0f / (width + PERSON_HEIGHT * personShape);
  if (sideways < scale) scale = sideways;

  // Lines at a round distance, so there are about 2 to 5 of them
  const int STEPS[] = { 5, 10, 20, 50, 100, 200, 500 };
  int step = STEPS[0];
  for (int s : STEPS) {
    step = s;
    if ((floor - top) / (s * scale) <= 5) break;
  }
  for (int i = 1; floor - i * step * scale > top + 6; i++) {
    int y = (int)(floor - i * step * scale);
    for (int x = 34; x < SCREEN_W - 6; x += 5) fillRect(x, y, 2, 1, COLOR_WHITE, 7);
    char label[16];
    if (step < 10) snprintf(label, sizeof(label), "%d.%dm", i * step / 10, i * step % 10);
    else snprintf(label, sizeof(label), "%dm", i * step / 10);
    drawText(label, 5, y - 6, FONT_TINY, COLOR_DIM);
  }

  int personH = larger(3, (int)(PERSON_HEIGHT * scale)), personW = larger(2, (int)(personH * personShape));
  int w = larger(2, (int)(width * scale)), h = larger(2, (int)(form.height * scale));
  int gap = (SCREEN_W - 34 - personW - w) / 3;
  int personX = 34 + gap;
  drawIcon(ICON_PERSON, personX, floor - personH, personW, personH, COLOR_PERSON);
  drawPicture(picture, picture.left, picture.top, artW, artH, personX + personW + gap, floor - h, w, h);
  fillRect(0, floor, SCREEN_W, 1, typeColor(0));

  char feet[16], meters[16], text[64];
  snprintf(text, sizeof(text), "PERSON %s", feetAndInches(PERSON_HEIGHT, feet, sizeof(feet)));
  drawText(text, 6, floor + 2, FONT_TINY, COLOR_PERSON);
  char name[24];
  capitals(pokemon.name, name, sizeof(name));
  snprintf(text, sizeof(text), "%s %s/%sm", name, feetAndInches(form.height, feet, sizeof(feet)),
           tenths(form.height, meters, sizeof(meters)));
  drawRight(text, SCREEN_W - 6, floor + 2, FONT_TINY, COLOR_TEXT);
}

// ===================== MORE > TRAINERS =====================

// The role with the region in front, unless the role already says it: "Kanto · Pewter Gym Leader"
const char* trainerRole(const Trainer& t, char* text, int size) {
  if (t.region && t.region[0] && !strstr(t.role, t.region)) snprintf(text, size, "%s \x85 %s", t.region, t.role);
  else snprintf(text, size, "%s", t.role);
  return text;
}

const int TRAINERS_PER_PAGE = 4;
const int MORE_Y = PAGE_Y + SUBTABS_H + 2;        // where trainers and anime start

void drawTrainers() {
  int count = pokemon.trainers.count;
  if (count == 0) {
    drawNothing("No notable trainers yet", "Add one in extras/trainers.txt");
    return;
  }
  const int rowH = 24;
  for (int row = 0; row < TRAINERS_PER_PAGE; row++) {
    int i = subPage * TRAINERS_PER_PAGE + row;
    if (i >= count) break;
    const Trainer& t = pokemon.trainers[i];
    int y = MORE_Y + row * rowH;
    drawBox(4, y, SCREEN_W - 8, rowH - 2, 5, COLOR_PANEL, COLOR_LINE);
    fillCircle(17, y + 10.5f, 8, mix(COLOR_PANEL, typeColor(0), 20));
    drawText(t.name, 14, y + 3, FONT_BODY, COLOR_TEXT, 0, 1);            // just the first letter
    int x = drawText(t.name, 29, y + 4, FONT_BODY, COLOR_TEXT);

    // GAME or ANIME on the far right (an old card doesn't say)
    int right = SCREEN_W - 7;
    if (t.source && t.source[0]) {
      bool anime = !strcmp(t.source, "Anime");
      const char* tag = anime ? "ANIME" : "GAME";
      int w = textWidth(tag, FONT_TINY) + 6;
      uint16_t color = anime ? COLOR(0x9B8CF2) : COLOR(0x5DADE2);
      drawBox(right - w, y + 4, w, 14, 3, mix(COLOR_PANEL, color, 6), color);
      drawText(tag, right - w + 3, y + 5, FONT_TINY, color);
      right -= w + 4;
    }

    // The role (with its region) goes on the right if there's room, or it's cut short
    char role[80];
    trainerRole(t, role, sizeof(role));
    int room = (right - x - 5) / FONT_TINY.w;
    int length = strlen(role);
    if (length <= room) drawRight(role, right, y + 5, FONT_TINY, COLOR_DIM);
    else if (room > 3) {
      int end = drawText(role, x + 5, y + 5, FONT_TINY, COLOR_DIM, 0, room - 2);
      drawText("..", end, y + 5, FONT_TINY, COLOR_DIM);
    }
  }
  drawPager(subPage, (count + TRAINERS_PER_PAGE - 1) / TRAINERS_PER_PAGE);
}

// ===================== MORE > ANIME =====================

const int ANIME_CHARS = 33;

int debutHeight(const Debut& d) {
  return 12 + countLines(d.title, ANIME_CHARS) * 13 + 12 + 5;
}

// Finds the first item on a screenful. Asking for one past the last gives the number of items.
// If screens isn't nullptr, it's set to how many screenfuls there are.
int animeStart(int wanted, int* screens = nullptr) {
  const int space = PAGER_Y - MORE_Y;
  int screen = 0, used = 0, start = wanted == 0 ? 0 : pokemon.debuts.count;
  for (int i = 0; i < pokemon.debuts.count; i++) {
    int h = debutHeight(pokemon.debuts[i]);
    if (used > 0 && used + h > space) {
      screen++;
      used = 0;
      if (screen == wanted) start = i;
    }
    used += h;
  }
  if (screens) *screens = screen + 1;
  return start;
}

void drawAnime() {
  if (pokemon.debuts.count == 0) {
    drawNothing("Not in the anime yet", "as of December 2026");
    return;
  }
  int screens;
  int first = animeStart(subPage, &screens), end = animeStart(subPage + 1);
  int y = MORE_Y;
  for (int i = first; i < end; i++) {
    const Debut& d = pokemon.debuts[i];
    int h = debutHeight(d);
    bool isForm = d.form[0] != '\0';
    drawBox(4, y, SCREEN_W - 8, h - 2, 5, COLOR_PANEL, COLOR_LINE);
    fillRound(4, y, 3, h - 2, 1, isForm ? COLOR_GOLD : COLOR_ACCENT);
    if (isForm) {
      char text[80];
      snprintf(text, sizeof(text), "%s (%s)", pokemon.name, d.form);
      drawText(text, 12, y + 1, FONT_TINY, COLOR_GOLD, 0, 39);
    } else {
      drawText(i == 0 ? "FIRST APPEARANCE" : "FIRST IN THE MAIN SHOW", 12, y + 1, FONT_TINY, COLOR_DIM, 1);
    }
    int lines = drawWrapped(d.title, 12, y + 12, ANIME_CHARS, FONT_BODY, 13, COLOR_TEXT);
    drawText(d.where, 12, y + 13 + lines * 13, FONT_TINY, COLOR_DIM);
    y += h;
  }
  drawPager(subPage, screens);
}

void drawMorePage() {
  if (moreView == MORE_TRAINERS) drawTrainers();
  else drawAnime();

  fillRect(0, PAGE_Y, SCREEN_W, SUBTABS_H, COLOR_SURFACE);
  fillRect(0, PAGE_Y + SUBTABS_H - 1, SCREEN_W, 1, COLOR_LINE);
  for (int i = 0; i < MORE_COUNT; i++) {
    int left = i * SCREEN_W / MORE_COUNT, right = (i + 1) * SCREEN_W / MORE_COUNT;
    bool active = (i == moreView);
    drawCentered(MORE_NAMES[i], (left + right) / 2, PAGE_Y + 2, FONT_TINY, active ? COLOR_ACCENT : COLOR_DIM, 1);
    if (active) fillRect(left + 8, PAGE_Y + SUBTABS_H - 2, right - left - 16, 2, COLOR_ACCENT);
  }
}

// ===================== LIST AND TRACKER =====================

const int LIST_ROWS = 4;
const int LIST_ROW_H = 24;
const int LIST_Y = PAGE_Y + 20;
const int TRACKER_COLUMNS = 8, TRACKER_ROWS = 3;
const int TRACKER_CELL = 32;
const int GEN_COUNT = 9;
const int GEN_STARTS[GEN_COUNT + 1] = { 1, 152, 252, 387, 494, 650, 722, 810, 906, 99999 };

const Box LIST_PREVIOUS = { 4, PAGER_Y, 34, PAGER_H - 2 };
const Box LIST_TODAY = { 41, PAGER_Y, 50, PAGER_H - 2 };
const Box LIST_RANDOM = { 94, PAGER_Y, 56, PAGER_H - 2 };
const Box LIST_TRACKER = { 153, PAGER_Y, 62, PAGER_H - 2 };
const Box LIST_NEXT = { 218, PAGER_Y, 34, PAGER_H - 2 };

Box genBox(int g) {
  return { 34 + g * 24, PAGE_Y + 2, 22, 16 };
}

int listPageSize() {
  return trackerOpen ? TRACKER_COLUMNS * TRACKER_ROWS : LIST_ROWS;
}

// Keeps the list from scrolling past either end
void setListTop(int position) {
  listTop = limit(position, 0, larger(0, dex.count - listPageSize()));
}

void drawList() {
  for (int row = 0; row < LIST_ROWS && listTop + row < dex.count; row++) {
    const DexItem& item = dex[listTop + row];
    int y = LIST_Y + row * LIST_ROW_H;
    bool isCurrent = (listTop + row == current);
    fillRect(0, y, SCREEN_W, LIST_ROW_H - 1, isCurrent ? mix(COLOR_BG, COLOR_ACCENT, 9) : row % 2 ? COLOR_BG : COLOR_SURFACE);
    fillRect(0, y, 3, LIST_ROW_H - 1, lookUp(TYPES, item.types[0]).color);
    if (loadPicture(mini, "mini", item.id, item.id)) drawPicture(mini, 7, y, 23);
    char number[12];
    snprintf(number, sizeof(number), "#%04d", item.id);
    drawText(number, 36, y + 6, FONT_TINY, COLOR_DIM);
    drawText(item.name, 72, y + 4, FONT_MEDIUM, COLOR_TEXT);
    if (wasSeen(item.id)) drawIcon(ICON_STAR, SCREEN_W - 68, y + 8, 8, 8, COLOR_GOLD);       // seen as a daily
    for (int i = 0; i < 2; i++) {
      if (!item.types[i][0]) continue;
      NamedColor type = lookUp(TYPES, item.types[i]);
      drawRight(type.label, SCREEN_W - 6, y + (item.types[1][0] ? i * 11 : 5), FONT_TINY, readable(type.color));
    }
  }
}

// Every daily Pokemon you've seen so far. The others are just their number.
void drawTracker() {
  for (int i = 0; i < TRACKER_COLUMNS * TRACKER_ROWS && listTop + i < dex.count; i++) {
    const DexItem& item = dex[listTop + i];
    int x = i % TRACKER_COLUMNS * TRACKER_CELL, y = LIST_Y + i / TRACKER_COLUMNS * TRACKER_CELL;
    bool caught = wasSeen(item.id);
    uint16_t color = lookUp(TYPES, item.types[0]).color;
    drawBox(x + 1, y, TRACKER_CELL - 2, TRACKER_CELL - 2, 4, caught ? mix(COLOR_PANEL, color, 8) : COLOR_SURFACE,
            listTop + i == current ? COLOR_ACCENT : caught ? mix(COLOR_PANEL, color, 18) : COLOR_PANEL);
    if (caught && loadPicture(mini, "mini", item.id, item.id)) {
      drawPicture(mini, x + 2, y + 1, 28);
    } else {
      char number[12];
      snprintf(number, sizeof(number), "%d", item.id);
      drawCentered(number, x + TRACKER_CELL / 2, y + 9, FONT_TINY, mix(COLOR_SURFACE, COLOR_DIM, 18));
    }
  }
}

void drawListPage() {
  // Generations, 1 to 9
  fillRect(0, PAGE_Y, SCREEN_W, LIST_Y - PAGE_Y, COLOR_SURFACE);
  drawText("GEN", 8, PAGE_Y + 4, FONT_TINY, COLOR_DIM);
  int id = dex[listTop].id;
  for (int g = 0; g < GEN_COUNT; g++) {
    bool active = (id >= GEN_STARTS[g] && id < GEN_STARTS[g + 1]);
    Box b = genBox(g);
    char number[4] = { (char)('1' + g), '\0' };
    drawButton(b, number, active ? COLOR_ACCENT : COLOR_SOFT, active);
  }
  if (trackerOpen) drawTracker();
  else drawList();

  fillRect(0, PAGER_Y - 2, SCREEN_W, TABS_Y - PAGER_Y + 2, COLOR_BG);
  drawArrow(LIST_PREVIOUS, false);
  drawArrow(LIST_NEXT, true);
  drawButton(LIST_TODAY, "TODAY", COLOR_ACCENT);
  drawButton(LIST_RANDOM, "RANDOM", COLOR_SOFT);
  char text[16];
  snprintf(text, sizeof(text), "%d/%d", seenCount, TOTAL);
  drawButton(LIST_TRACKER, text, COLOR_GOLD, trackerOpen);
}

// ===================== EVERYTHING TOGETHER =====================

// How many screenfuls does this page have?
// How many entries the DEX page shows, with the region in the settings
int countEntries() {
  int shown[48];
  return entriesFor(pokemon, settings.region, shown, 48, nullptr);
}

#include "SettingsPage.h"                 // the settings page, drawn like the others
#include "AnatomyPage.h"                  // the ANATOMY tab
#include "HabitatPage.h"                  // a habitat, opened from LIVES IN

int subPageCount() {
  if (habitat >= 0) return habitatScreens();
  int screens = 1;
  if (page == PAGE_DEX) screens = countEntries();
  else if (page == PAGE_EVO) screens = (pokemon.evolutions.count + EVOS_PER_PAGE - 1) / EVOS_PER_PAGE;
  else if (page == PAGE_FORMS) screens = (pokemon.forms.count + FORMS_PER_PAGE - 1) / FORMS_PER_PAGE;
  else if (page == PAGE_ANATOMY) screens = 3;
  else if (page == PAGE_MORE && moreView == MORE_TRAINERS) screens = (pokemon.trainers.count + TRAINERS_PER_PAGE - 1) / TRAINERS_PER_PAGE;
  else if (page == PAGE_MORE && moreView == MORE_ANIME) animeStart(0, &screens);
  return larger(1, screens);
}

void drawBottomScreen() {
  if (habitat >= 0) {
    drawHabitatBottom();
    return;
  }
  canvas = bottomCanvas;
  fillRect(0, 0, SCREEN_W, SCREEN_H, COLOR_BG);
  if (page == PAGE_DEX) drawDexPage();
  else if (page == PAGE_STATS) drawStatsPage();
  else if (page == PAGE_EVO) drawEvoPage();
  else if (page == PAGE_FORMS) drawFormsPage();
  else if (page == PAGE_ANATOMY) drawAnatomyPage();
  else if (page == PAGE_MORE) drawMorePage();
  else if (page == PAGE_SETTINGS) drawSettingsPage();
  else drawListPage();
  drawBar();
  drawTabs();
}

// The startup screen, also used for errors
void drawMessage(const char* title, const char* line1, const char* line2 = "") {
  canvas = topCanvas;
  for (int y = 0; y < SCREEN_H; y++) {
    for (int x = 0; x < SCREEN_W; x++) {
      int dx = x - SCREEN_W / 2, dy = y - 80;
      int strength = larger(0, 256 - (dx * dx + dy * dy) / 50);          // fades out 113 pixels away
      strength = strength * strength / 1024;                             // 64 in the middle
      canvas[y * SCREEN_W + x] = smoothColor(8 + strength / 5, 8 + strength * 2 / 3, 8 + strength, x, y);
    }
  }
  drawLight(SCREEN_W / 2, 80, 24);
  drawCentered(title, SCREEN_W / 2, 124, FONT_MEDIUM, COLOR_ACCENT, 3);
  fillRect(SCREEN_W / 2 - 24, 145, 48, 1, COLOR_LINE);

  canvas = bottomCanvas;
  fillRect(0, 0, SCREEN_W, SCREEN_H, COLOR_BG);
  drawCentered(line1, SCREEN_W / 2, 78, FONT_BODY, COLOR_SOFT);
  drawCentered(line2, SCREEN_W / 2, 98, FONT_BODY, COLOR_DIM);
}
