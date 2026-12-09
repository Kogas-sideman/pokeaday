/*
  Pages.h - what every page looks like. The style comes from the Poke-A-Day widget.

  The screen is 320 x 480, in strips from top to bottom:
    0    header: the blue light, the title and the battery
    34   name bar: previous, name, next
    84   the page itself
    430  tabs
*/
#pragma once

#include "Draw.h"
#include "DexData.h"
#include "Power.h"

// ===================== LAYOUT AND COLORS =====================

const int HEADER_H = 34;
const int PAGE_Y = 84;
const int TABS_Y = 430;
const int SUBTABS_H = 30;         // the row of small tabs on the ART and MORE pages

const uint16_t COLOR_BG = COLOR(0x0A0A0A);
const uint16_t COLOR_SURFACE = COLOR(0x131318);
const uint16_t COLOR_PANEL = COLOR(0x1B1B1E);
const uint16_t COLOR_LINE = COLOR(0x333338);
const uint16_t COLOR_ACCENT = COLOR(0xE0453A);       // the widget's red, a bit brighter for this screen
const uint16_t COLOR_TEXT = COLOR(0xF2F2F2);
const uint16_t COLOR_SOFT = COLOR(0xC4C4C8);
const uint16_t COLOR_DIM = COLOR(0x93939A);
const uint16_t COLOR_BLACK = COLOR(0x111111);
const uint16_t COLOR_GOLD = COLOR(0xFFDD57);
const uint16_t COLOR_GREEN = COLOR(0x7AC74C);

enum Page { PAGE_ART, PAGE_DEX, PAGE_STATS, PAGE_EVO, PAGE_FORMS, PAGE_MORE, PAGE_COUNT };
const char* const PAGE_NAMES[PAGE_COUNT] = { "ART", "DEX", "STATS", "EVO", "FORMS", "MORE" };
const Icon* const PAGE_ICONS[PAGE_COUNT] = { &ICON_ART, &ICON_DEX, &ICON_STATS, &ICON_EVO, &ICON_FORMS, &ICON_MORE };

// Picture styles: what the small tab says, and the folders on the card
struct ArtStyle {
  const char* label;
  const char* folder;
  const char* shinyFolder;
  const char* animation;          // moving versions, or nullptr if there aren't any
  const char* shinyAnimation;
};
const int STYLE_COUNT = 3;
const ArtStyle STYLES[STYLE_COUNT] = {
  { "ART", "art", "art_s", nullptr, nullptr },
  { "PIXEL", "pixel", "pixel_s", "anim", "anim_s" },
  { "3D", "home", "home_s", nullptr, nullptr },
};

enum MoreView { MORE_SIZE, MORE_TRAINERS, MORE_ANIME, MORE_COUNT };
const char* const MORE_NAMES[MORE_COUNT] = { "SIZE", "TRAINERS", "ANIME" };

// ===================== WHAT'S ON SCREEN =====================

std::vector<DexItem> dex;         // every Pokemon on the card
int current = 0;                  // position in dex (not the dex number)
Pokemon pokemon;                  // full details of the one on screen
int formIndex = 0;                // which of its forms, 0 is the normal one

int page = PAGE_ART;
int style = 0;                    // which picture style, from STYLES
bool shiny = false;
int entryIndex = 0;               // DEX: which entry is showing
int formsPage = 0;                // FORMS: which screenful
int moreView = MORE_SIZE;         // MORE: which small tab
int animePage = 0;                // MORE > ANIME: which screenful

bool listOpen = false;            // the list of all Pokemon, on top of the page
int listTop = 0;                  // the first one in it

Picture picture;                  // the big one, 240 x 240
Picture mini;                     // a small one, 72 x 72, reused for each item in a list
Animation animation;              // the moving sprite, if the PIXEL style has one
uint16_t* backdrop = nullptr;     // what's behind the big picture, to put back between its moves

const Form& currentForm() {
  static const Form NONE;         // in case the file couldn't be read
  return pokemon.forms.empty() ? NONE : pokemon.forms[formIndex];
}

uint16_t typeColor(int i) {
  const std::vector<String>& types = currentForm().types;
  if (types.empty()) return COLOR(0x888888);
  return lookUp(TYPES, types[min(i, (int)types.size() - 1)]).color;
}

// Where is this dex number in our list? Returns -1 if it isn't on the card.
int findInDex(int id) {
  for (int i = 0; i < (int)dex.size(); i++) {
    if (dex[i].id == id) return i;
  }
  return -1;
}

// ===================== SMALL PARTS =====================

// A glowing glass light, like the one on the widget
void drawLight(int x, int y, int radius) {
  fillCircle(x, y, radius + 2, COLOR(0x2E2E33));
  fillCircle(x, y, radius, COLOR(0x174A6E));
  fillCircle(x, y, radius * 0.8f, COLOR(0x2471A3));
  fillCircle(x - radius * 0.1f, y - radius * 0.1f, radius * 0.5f, COLOR(0x5DADE2));
  fillCircle(x - radius * 0.35f, y - radius * 0.35f, max(1.2f, radius * 0.22f), COLOR(0xE8F6FF));
}

void drawBattery() {
  if (batteryPercent < 0) return;
  uint16_t color = charging ? COLOR_GOLD : (batteryPercent <= 15) ? COLOR_ACCENT : COLOR_GREEN;
  const int x = SCREEN_W - 38, y = 11;
  fillRound(x, y, 25, 13, 3, COLOR_DIM);
  fillRect(x + 26, y + 4, 2, 5, COLOR_DIM);
  fillRound(x + 1, y + 1, 23, 11, 2, COLOR_SURFACE);
  fillRect(x + 3, y + 3, max(1, 19 * batteryPercent / 100), 7, color);
  int right = x - 6;
  drawRight(String(batteryPercent) + "%", right, 9, FONT_SMALL, COLOR_SOFT);
  if (charging) drawIcon(ICON_BOLT, right - textWidth(String(batteryPercent) + "%", FONT_SMALL) - 13, 11, COLOR_GOLD);
}

const char* const TITLE = "POK\x81" "DEX";      // \x81 is our font's capital E with an accent

void drawHeader() {
  // A red plate with a slanted end, like the lid of the device, on a dark bar
  const int plateW = 158;
  for (int y = 0; y < HEADER_H; y++) {
    int edge = plateW - y * 20 / HEADER_H;          // the plate gets narrower on the way down
    int shade = 32 - y * 13 / HEADER_H;             // and darker
    uint16_t red = mix(0, COLOR(0xD03A30), shade);
    fillRect(0, y, edge, 1, red);
    fillRect(edge, y, SCREEN_W - edge, 1, COLOR_SURFACE);
    drawPixel(edge, y, red, 16);                    // softens the slanted edge
    fillRect(edge + 5, y, 3, 1, red, 22);           // a thin stripe next to it
  }
  fillRect(0, 0, plateW, 1, 0xFFFF, 8);             // light catching the top
  fillRect(0, HEADER_H - 1, SCREEN_W, 1, COLOR_BLACK);
  drawLight(20, 16, 10);
  drawText(TITLE, 42, 7, FONT_MEDIUM, mix(0, COLOR(0xD03A30), 12), 2);       // shadow
  drawText(TITLE, 41, 5, FONT_MEDIUM, COLOR_TEXT, 2);
  drawBattery();
}

void drawArrowButton(int x, int y, int w, int h, const Icon& icon) {
  drawBox(x, y, w, h, 6, COLOR_PANEL, COLOR_LINE);
  drawIcon(icon, x + (w - icon.w) / 2, y + (h - icon.h) / 2, COLOR_ACCENT);
}

void drawNameBar() {
  // The background fades from the Pokemon's type color to black
  uint16_t color = typeColor(0);
  const int height = PAGE_Y - HEADER_H;
  for (int y = 0; y < height; y++) {
    int amount = 90 - 62 * y / height;              // out of 255
    for (int x = 0; x < SCREEN_W; x++) {
      canvas[(HEADER_H + y) * SCREEN_W + x] =
        smoothColor(8 + redOf(color) * amount / 255, 8 + greenOf(color) * amount / 255,
                    8 + blueOf(color) * amount / 255, x, y);
    }
  }
  fillRect(0, PAGE_Y - 2, SCREEN_W, 2, color);

  drawArrowButton(6, HEADER_H + 7, 38, 34, ICON_LEFT);
  drawArrowButton(SCREEN_W - 44, HEADER_H + 7, 38, 34, ICON_RIGHT);

  const int center = SCREEN_W / 2;
  drawCentered(capitals(pokemon.name), center, HEADER_H + 1, FONT_LARGE, COLOR_TEXT);
  char number[8];
  snprintf(number, sizeof(number), "#%04d", pokemon.id);
  String line = number;
  if (formIndex > 0) line += "  " + currentForm().label;
  if (line.length() > 26) line = currentForm().label;             // a few are very long
  int x = center - (textWidth(line, FONT_SMALL) + 18) / 2;
  x = drawText(line, x, HEADER_H + 29, FONT_SMALL, formIndex > 0 ? COLOR_GOLD : COLOR_SOFT);
  drawIcon(ICON_DOWN, x + 6, HEADER_H + 34, 11, 7, COLOR_SOFT);    // hints that tapping opens the list
}

void drawTabs() {
  fillRect(0, TABS_Y, SCREEN_W, SCREEN_H - TABS_Y, COLOR_SURFACE);
  fillRect(0, TABS_Y, SCREEN_W, 1, COLOR_LINE);
  for (int i = 0; i < PAGE_COUNT; i++) {
    int left = i * SCREEN_W / PAGE_COUNT, right = (i + 1) * SCREEN_W / PAGE_COUNT;
    int center = (left + right) / 2;
    bool active = (i == page);
    uint16_t color = active ? COLOR_ACCENT : COLOR_DIM;
    if (active) {
      fillRect(left, TABS_Y + 1, right - left, SCREEN_H - TABS_Y - 1, COLOR_ACCENT, 4);
      fillRect(left + 6, TABS_Y, right - left - 12, 3, COLOR_ACCENT);
    }
    drawIcon(*PAGE_ICONS[i], center - 11, TABS_Y + 8, color);
    drawCentered(PAGE_NAMES[i], center, TABS_Y + 32, FONT_SMALL, active ? COLOR_TEXT : COLOR_DIM);
  }
}

// A row of small tabs under the name. "selected" is underlined.
void drawSubTabs(const char* const labels[], int count, int selected, int width) {
  fillRect(0, PAGE_Y, SCREEN_W, SUBTABS_H, COLOR_SURFACE);
  fillRect(0, PAGE_Y + SUBTABS_H - 1, SCREEN_W, 1, COLOR_LINE);
  for (int i = 0; i < count; i++) {
    int left = i * width / count, right = (i + 1) * width / count;
    bool active = (i == selected);
    drawCentered(labels[i], (left + right) / 2, PAGE_Y + 6, FONT_SMALL, active ? COLOR_ACCENT : COLOR_DIM, 1);
    if (active) fillRect(left + 8, PAGE_Y + SUBTABS_H - 3, right - left - 16, 3, COLOR_ACCENT);
  }
}

void drawTypeBadge(const String& type, int x, int y, int width) {
  NamedColor t = lookUp(TYPES, type);
  fillRound(x, y, width, 24, 5, mix(t.color, 0, 10));              // darker edge at the bottom
  fillRound(x, y, width, 22, 5, t.color);
  drawCentered(t.label, x + width / 2, y + 3, FONT_SMALL, COLOR_BLACK, 1);
}

// The gray line at the start of a section
void drawHeading(const char* text, int x, int y) {
  drawText(text, x, y, FONT_SMALL, COLOR_DIM, 2);
}

// "<  3 / 12  >" at the bottom of a page
void drawPager(int y, int position, int count) {
  if (count < 2) return;
  drawArrowButton(14, y, 46, 26, ICON_LEFT);
  drawArrowButton(SCREEN_W - 60, y, 46, 26, ICON_RIGHT);
  drawCentered(String(position + 1) + " / " + String(count), SCREEN_W / 2, y + 3, FONT_BODY, COLOR_SOFT);
}

void drawNothing(const String& line1, const String& line2 = "") {
  const int y = (PAGE_Y + TABS_Y) / 2;
  drawCentered(line1, SCREEN_W / 2, y - 12, FONT_BODY, COLOR_SOFT);
  drawCentered(line2, SCREEN_W / 2, y + 12, FONT_SMALL, COLOR_DIM);
}

// A glow in the Pokemon's type colors. With two types, it goes from one to the other.
void drawGlow(int top, int height) {
  uint16_t a = typeColor(0), b = typeColor(1);
  const int centerY = height / 2;
  const int reach = 178 * 178;                      // the glow has faded out this far from the center
  static int red[SCREEN_W], green[SCREEN_W], blue[SCREEN_W];      // the color of each column
  for (int x = 0; x < SCREEN_W; x++) {
    int part = constrain((x - 70) * 256 / 180, 0, 256);            // how much of the second color
    red[x] = (redOf(a) * (256 - part) + redOf(b) * part) >> 8;
    green[x] = (greenOf(a) * (256 - part) + greenOf(b) * part) >> 8;
    blue[x] = (blueOf(a) * (256 - part) + blueOf(b) * part) >> 8;
  }
  for (int y = 0; y < height; y++) {
    uint16_t* row = canvas + (top + y) * SCREEN_W;
    for (int x = 0; x < SCREEN_W; x++) {
      int dx = x - SCREEN_W / 2, dy = y - centerY;
      int strength = max(0, 256 - (dx * dx + dy * dy) * 256 / reach);
      strength = strength * strength / 256 * 100 / 256;            // 100 out of 256 in the middle
      row[x] = smoothColor(8 + red[x] * strength / 256, 8 + green[x] * strength / 256,
                           8 + blue[x] * strength / 256, x, y);
    }
  }
}

// A scanner look: faint dots, and a bracket in each corner
void drawScanner(int top, int height) {
  for (int y = top + 14; y < top + height; y += 16) {
    for (int x = 16; x < SCREEN_W; x += 16) drawPixel(x, y, 0xFFFF, 4);
  }
  uint16_t color = mix(typeColor(0), 0xFFFF, 8);
  for (int side = 0; side < 2; side++) {
    int x = side ? SCREEN_W - 10 : 8;
    int lineX = side ? SCREEN_W - 26 : 8;
    fillRect(x, top + 8, 2, 18, color, 20);
    fillRect(lineX, top + 8, 18, 2, color, 20);
    fillRect(x, top + height - 26, 2, 18, color, 20);
    fillRect(lineX, top + height - 10, 18, 2, color, 20);
  }
}

// ===================== ART =====================

const int ART_Y = PAGE_Y + SUBTABS_H, ART_H = 252;          // the glowing area
const int PICTURE_X = 40, PICTURE_Y = ART_Y + 6;            // the 240 x 240 picture in it

void drawShinyStars() {
  const int STARS[][3] = { { 46, 60, 18 }, { 264, 44, 24 }, { 284, 150, 14 }, { 30, 166, 14 }, { 66, 24, 12 }, { 252, 214, 18 } };
  for (const int* s : STARS) drawIcon(ICON_STAR, s[0] - s[2] / 2, ART_Y + s[1] - s[2] / 2, s[2], s[2], COLOR_GOLD);
}

void saveBackdrop() {
  for (int y = 0; y < picture.size; y++) {
    memcpy(backdrop + y * picture.size, canvas + (PICTURE_Y + y) * SCREEN_W + PICTURE_X, picture.size * 2);
  }
}

// Draws the animation's new picture over the old one, and sends only that part of the screen
void drawAnimation() {
  const int scale = animation.scale, w = animation.w * scale, h = animation.h * scale;
  const int left = (picture.size - w) / 2, top = (picture.size - h) / 2;
  for (int y = 0; y < h; y++) {
    uint16_t* to = canvas + (PICTURE_Y + top + y) * SCREEN_W + PICTURE_X + left;
    memcpy(to, backdrop + (top + y) * picture.size + left, w * 2);
    for (int x = 0; x < animation.w; x++) {
      uint16_t color;
      if (!animation.colorAt(x, y / scale, color)) continue;
      for (int i = 0; i < scale; i++) to[x * scale + i] = color;
    }
  }
  showScreen(PICTURE_Y + top, PICTURE_Y + top + h - 1);
}

void drawArtPage() {
  const char* const labels[] = { STYLES[0].label, STYLES[1].label, STYLES[2].label };
  drawSubTabs(labels, STYLE_COUNT, style, 220);
  uint16_t shinyColor = shiny ? COLOR_GOLD : COLOR_DIM;
  fillRect(220, PAGE_Y + 5, 1, SUBTABS_H - 11, COLOR_LINE);
  drawIcon(ICON_STAR, 230, PAGE_Y + 7, 15, 15, shinyColor);
  drawText("SHINY", 251, PAGE_Y + 6, FONT_SMALL, shinyColor, 2);

  const int top = ART_Y, height = ART_H;
  drawGlow(top, height);
  drawScanner(top, height);
  if (pokemon.rank.length()) {
    String rank = capitals(pokemon.rank);
    int width = textWidth(rank, FONT_SMALL, 1) + 14;
    drawBox(16, top + 16, width, 20, 5, COLOR_BG, COLOR_GOLD);
    drawText(rank, 23, top + 18, FONT_SMALL, COLOR_GOLD, 1);
  }
  if (picture.ok) {
    // A soft shadow on the floor
    int x = PICTURE_X, y = PICTURE_Y;
    int middle = x + (picture.left + picture.right) / 2, half = (picture.right - picture.left) * 4 / 10;
    for (int dy = -9; dy <= 9; dy++) {
      for (int dx = -half; dx <= half; dx++) {
        int away = dx * dx * 256 / (half * half + 1) + dy * dy * 256 / 81;
        if (away < 256) drawPixel(middle + dx, y + picture.bottom - 4 + dy, 0, (256 - away) * 22 / 256);
      }
    }
    if (animation.ok) {                             // it moves in front of everything that's here so far
      if (shiny) drawShinyStars();
      saveBackdrop();
      animation.restart();
    }
    drawPicture(picture, x, y, picture.size);
  } else {
    drawCentered("No picture", SCREEN_W / 2, top + height / 2 - 10, FONT_BODY, COLOR_DIM);
  }
  if (shiny && !animation.ok) drawShinyStars();

  fillRect(0, top + height, SCREEN_W, TABS_Y - top - height, COLOR_BG);
  fillRect(0, top + height, SCREEN_W, 1, COLOR_LINE);
  drawCentered(pokemon.genus, SCREEN_W / 2, top + height + 6, FONT_BODY, COLOR_SOFT);
  const std::vector<String>& types = currentForm().types;
  const int width = 106, gap = 10;
  int x = (SCREEN_W - (int)types.size() * (width + gap) + gap) / 2;
  for (const String& type : types) {
    drawTypeBadge(type, x, top + height + 31, width);
    x += width + gap;
  }
}

// ===================== DEX =====================

const int ENTRY_Y = PAGE_Y + 84;          // top of the panel with the text
const int ENTRY_CHARS = 29;               // letters that fit on a line
const int GAME_LINE_H = 20, ENTRY_LINE_H = 21;

// Draws the names of all the games with this entry, each in its own color. Names that don't fit
// go on the next line, so every game is as easy to read as any other. Returns the next free y.
int drawGames(const std::vector<String>& games, int left, int y, int width) {
  int x = left;
  for (int i = 0; i < (int)games.size(); i++) {
    NamedColor game = lookUp(GAMES, games[i]);
    String label = game.label;
    bool isLast = (i == (int)games.size() - 1);
    int needed = textWidth(label, FONT_BODY) + (isLast ? 0 : FONT_BODY.w + 4);       // room for the slash
    if (x > left && x + needed > left + width) {
      x = left;
      y += GAME_LINE_H;
    }
    drawText(label, x, y, FONT_BODY, readable(game.color));
    x += textWidth(label, FONT_BODY);
    if (!isLast) {
      drawText("/", x + 4, y, FONT_BODY, COLOR_DIM);
      x += FONT_BODY.w + 8;
    }
  }
  return y + GAME_LINE_H;
}

void drawDexPage() {
  // Top: a small picture with the category and types next to it
  drawBox(8, PAGE_Y + 5, 74, 74, 8, mix(COLOR_BG, typeColor(0), 7), mix(COLOR_BG, typeColor(0), 18));
  drawPicture(picture, 11, PAGE_Y + 8, 68);
  drawText(pokemon.genus, 94, PAGE_Y + 5, FONT_BODY, COLOR_TEXT);
  int x = 94;
  for (const String& type : currentForm().types) {
    drawTypeBadge(type, x, PAGE_Y + 50, 106);
    x += 112;
  }
  const Form& form = currentForm();
  drawText(String(form.heightM, 1) + " m", 94, PAGE_Y + 27, FONT_SMALL, COLOR_DIM);
  drawText(form.weightKg > 0 ? String(form.weightKg, 1) + " kg" : String("??? kg"), 206, PAGE_Y + 27, FONT_SMALL, COLOR_DIM);

  // Bottom: the entry
  const int height = TABS_Y - ENTRY_Y - 4;
  drawBox(8, ENTRY_Y, SCREEN_W - 16, height, 8, COLOR_PANEL, COLOR_LINE);
  if (pokemon.entries.empty()) {
    drawCentered("No entries", SCREEN_W / 2, ENTRY_Y + height / 2 - 10, FONT_BODY, COLOR_DIM);
    return;
  }
  const DexEntry& entry = pokemon.entries[entryIndex];
  int y = drawGames(entry.games, 15, ENTRY_Y + 5, SCREEN_W - 30);
  fillRect(15, y + 1, SCREEN_W - 30, 1, COLOR_LINE);
  drawLines(wrapText(entry.text, ENTRY_CHARS), 15, y + 5, FONT_READING, ENTRY_LINE_H, COLOR_TEXT);
  drawPager(TABS_Y - 34, entryIndex, pokemon.entries.size());
}

// ===================== STATS =====================

String feetAndInches(float meters) {
  int inches = (int)(meters * 39.3701f + 0.5f);
  String text = String(inches % 12) + "\"";
  return inches >= 12 ? String(inches / 12) + "'" + text : text;
}

void drawFact(const char* heading, const String& value, const String& other, int x, int y) {
  drawBox(x, y, 147, 62, 8, COLOR_PANEL, COLOR_LINE);
  drawHeading(heading, x + 10, y + 5);
  drawText(value, x + 10, y + 22, FONT_BODY, COLOR_TEXT);
  drawText(other, x + 10, y + 42, FONT_SMALL, COLOR_DIM);
}

void drawStatsPage() {
  const Form& form = currentForm();
  int y = PAGE_Y + 8, total = 0;
  drawHeading("BASE STATS", 10, y);
  for (int value : form.stats) total += value;
  drawRight("TOTAL " + String(total), SCREEN_W - 12, y, FONT_SMALL, COLOR_ACCENT);

  // Bars made of blocks, going from red to green, like on the widget. 255 is the highest possible.
  const int BLOCKS = 20, barX = 94, blockW = 9;
  y += 24;
  for (int i = 0; i < 6; i++) {
    int value = constrain(form.stats[i], 0, 255);
    drawText(STAT_LABELS[i], 10, y, FONT_BODY, COLOR_SOFT);
    drawRight(String(form.stats[i]), 84, y, FONT_BODY, COLOR_TEXT);
    int filled = constrain((value * BLOCKS + 127) / 255, value > 0 ? 1 : 0, BLOCKS);
    uint16_t color = fromHue(min(120, value * 120 / 180), 205);
    for (int b = 0; b < BLOCKS; b++) {
      int x = barX + b * (blockW + 2);
      fillRect(x, y + 3, blockW, 14, b < filled ? color : COLOR_PANEL);
      if (b < filled) {
        fillRect(x, y + 3, blockW, 2, 0xFFFF, 9);
        fillRect(x, y + 15, blockW, 2, 0, 11);
      }
    }
    y += 25;
  }

  y += 4;
  drawFact("HEIGHT", String(form.heightM, 1) + " m", feetAndInches(form.heightM), 8, y);
  if (form.weightKg > 0) drawFact("WEIGHT", String(form.weightKg, 1) + " kg", String(form.weightKg * 2.20462f, 1) + " lb", 165, y);
  else drawFact("WEIGHT", "???", "Unknown", 165, y);

  y += 67;
  drawBox(8, y, SCREEN_W - 16, TABS_Y - y - 4, 8, COLOR_PANEL, COLOR_LINE);
  drawHeading("ABILITIES", 18, y + 5);
  int lineY = y + 23;
  if (form.abilities.empty()) drawText("Unknown", 18, lineY, FONT_BODY, COLOR_DIM);
  for (const String& ability : form.abilities) {
    int hidden = ability.indexOf(" (hidden)");
    String name = hidden >= 0 ? ability.substring(0, hidden) : ability;
    int x = drawText(name, 18, lineY, FONT_BODY, COLOR_TEXT);
    if (hidden >= 0) drawText("HIDDEN", x + 10, lineY + 2, FONT_SMALL, COLOR_GOLD, 1);
    lineY += 18;
  }
}

// ===================== EVO =====================

struct Box {
  int x, y, w, h;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// Up to 5 evolutions are big rows. More than that (Eevee!) is the first one, then two columns.
Box evoBox(int i) {
  int count = pokemon.evolutions.size();
  const int top = PAGE_Y + 6, space = TABS_Y - PAGE_Y - 8;
  if (count <= 5) {
    int h = min(110, space / max(1, count));
    return { 8, top + i * h, SCREEN_W - 16, h - 6 };
  }
  int rows = 1 + count / 2;
  int h = space / rows;
  if (i == 0) return { 8, top, SCREEN_W - 16, h - 5 };
  return { 8 + (i - 1) % 2 * 153, top + (1 + (i - 1) / 2) * h, 151, h - 5 };
}

void drawEvoPage() {
  int count = pokemon.evolutions.size();
  bool small = count > 5;
  for (int i = 0; i < count; i++) {
    const Evolution& e = pokemon.evolutions[i];
    Box b = evoBox(i);
    int position = findInDex(e.id);
    bool isCurrent = (e.id == pokemon.id);
    uint16_t color = position >= 0 ? lookUp(TYPES, dex[position].types[0]).color : COLOR_DIM;
    drawBox(b.x, b.y, b.w, b.h, 8, mix(COLOR_PANEL, color, isCurrent ? 7 : 2), isCurrent ? COLOR_ACCENT : COLOR_LINE);
    if (isCurrent) drawBox(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 7, mix(COLOR_PANEL, color, 7), COLOR_ACCENT);

    int size = min(72, b.h - 6) - (small && i > 0 ? 8 : 0);
    if (position >= 0 && loadPicture(mini, "mini", e.id)) drawPicture(mini, b.x + 4, b.y + (b.h - size) / 2, size);
    int textX = b.x + size + (small ? 8 : 16);
    int chars = (b.x + b.w - textX - 4) / FONT_SMALL.w;
    const Font& nameFont = (small && i > 0) ? FONT_SMALL : FONT_MEDIUM;
    std::vector<String> how = wrapText(e.from == 0 ? String("First stage") : e.how, chars);
    const int lineH = small ? 14 : 16;
    int textH = nameFont.h + (int)how.size() * lineH;
    int y = b.y + (b.h - textH) / 2;
    drawText(capitals(e.name), textX, y, nameFont, COLOR_TEXT);
    drawLines(how, textX, y + nameFont.h, FONT_SMALL, lineH, e.from == 0 ? COLOR_DIM : COLOR_GOLD);
  }
  if (count == 1) drawNothing("Does not evolve");
}

// ===================== FORMS =====================

const int FORMS_PER_PAGE = 9;

int formsPageCount() {
  return ((int)pokemon.forms.size() + FORMS_PER_PAGE - 1) / FORMS_PER_PAGE;
}

// Where the form at this position on the screen goes (0 to 8)
Box formBox(int slot) {
  int h = (TABS_Y - PAGE_Y - 8 - (formsPageCount() > 1 ? 32 : 0)) / 3;
  return { 8 + slot % 3 * 102, PAGE_Y + 5 + slot / 3 * h, 99, h - 4 };
}

void drawFormsPage() {
  if (pokemon.forms.size() < 2) {
    drawNothing("No other forms");
    return;
  }
  for (int slot = 0; slot < FORMS_PER_PAGE; slot++) {
    int i = formsPage * FORMS_PER_PAGE + slot;
    if (i >= (int)pokemon.forms.size()) break;
    const Form& f = pokemon.forms[i];
    Box b = formBox(slot);
    bool selected = (i == formIndex);
    uint16_t color = f.types.empty() ? COLOR_DIM : lookUp(TYPES, f.types[0]).color;
    uint16_t fill = mix(COLOR_PANEL, color, selected ? 8 : 4);
    drawBox(b.x, b.y, b.w, b.h, 8, fill, selected ? COLOR_ACCENT : COLOR_LINE);
    if (selected) drawBox(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 7, fill, COLOR_ACCENT);

    std::vector<String> label = wrapText(f.label, (b.w - 2) / FONT_SMALL.w);
    int textH = (int)label.size() * 14;
    int size = min(72, b.h - textH - 5);
    if (loadPicture(mini, "mini", f.key)) drawPicture(mini, b.x + (b.w - size) / 2, b.y + 3 + (b.h - textH - 5 - size) / 2, size);
    int y = b.y + b.h - textH - 3;
    for (const String& line : label) {
      drawCentered(line, b.x + b.w / 2, y, FONT_SMALL, selected ? COLOR_TEXT : COLOR_SOFT);
      y += 14;
    }
  }
  drawPager(TABS_Y - 32, formsPage, formsPageCount());
}

// ===================== MORE > SIZE =====================

const float PERSON_M = 1.7f;

void drawSizeChart() {
  const Form& form = currentForm();
  const int top = PAGE_Y + SUBTABS_H, floor = 372;
  drawGlow(top, floor - top);
  fillRect(0, floor, SCREEN_W, TABS_Y - floor, COLOR_BG);
  if (!picture.ok || form.heightM <= 0) {
    drawNothing("No size data");
    return;
  }

  // How many pixels is a meter? Both have to fit, in height and side by side.
  int artW = picture.right - picture.left, artH = picture.bottom - picture.top;
  const float personShape = (float)ICON_PERSON.w / ICON_PERSON.h;
  float widthM = form.heightM * artW / artH;
  float scale = (floor - top - 18) / max(form.heightM, PERSON_M);
  scale = min(scale, 252.0f / (widthM + PERSON_M * personShape));

  // Lines at a round distance, so there are about 2 to 6 of them
  const float STEPS[] = { 0.5f, 1, 2, 5, 10, 20, 50 };
  float step = STEPS[0];
  for (float s : STEPS) {
    step = s;
    if ((floor - top) / (s * scale) <= 6) break;
  }
  for (int i = 1; floor - i * step * scale > top + 12; i++) {
    int y = (int)(floor - i * step * scale);
    for (int x = 46; x < SCREEN_W - 8; x += 6) fillRect(x, y, 3, 1, 0xFFFF, 6);
    drawText(step < 1 ? String(i * step, 1) + "m" : String((int)(i * step)) + "m", 8, y - 8, FONT_SMALL, COLOR_DIM);
  }

  int personH = max(3, (int)(PERSON_M * scale)), personW = max(2, (int)(personH * personShape));
  int w = max(2, (int)(widthM * scale)), h = max(2, (int)(form.heightM * scale));
  int gap = (SCREEN_W - 46 - personW - w) / 3;
  int personX = 46 + gap;
  drawIcon(ICON_PERSON, personX, floor - personH, personW, personH, COLOR(0x8FA3B5));
  drawPicture(picture, picture.left, picture.top, artW, artH, personX + personW + gap, floor - h, w, h);
  fillRect(0, floor, SCREEN_W, 2, typeColor(0));

  drawHeading("PERSON", 16, floor + 8);
  drawText(feetAndInches(PERSON_M), 16, floor + 24, FONT_MEDIUM, COLOR(0x8FA3B5));
  String name = capitals(pokemon.name);
  drawRight(name, SCREEN_W - 16, floor + 8, FONT_SMALL, COLOR_DIM, 1);
  drawRight(feetAndInches(form.heightM) + " / " + String(form.heightM, 1) + " m", SCREEN_W - 16, floor + 24, FONT_MEDIUM, COLOR_TEXT);
}

// ===================== MORE > TRAINERS =====================

void drawTrainers() {
  const int top = PAGE_Y + SUBTABS_H + 6, rowH = 43, MAX_ROWS = 7;
  if (pokemon.trainers.empty()) {
    drawNothing("No notable trainers yet", "Add one in extras/trainers.txt");
    return;
  }
  int count = pokemon.trainers.size();
  for (int i = 0; i < min(count, MAX_ROWS); i++) {
    const Trainer& t = pokemon.trainers[i];
    int y = top + i * rowH;
    drawBox(8, y, SCREEN_W - 16, rowH - 4, 8, COLOR_PANEL, COLOR_LINE);
    fillCircle(31, y + 19, 14, mix(COLOR_PANEL, typeColor(0), 20));
    drawCentered(t.name.substring(0, 1), 31, y + 8, FONT_MEDIUM, COLOR_TEXT);
    drawText(t.name, 56, y + 1, FONT_MEDIUM, COLOR_TEXT);
    drawText(t.role, 56, y + 21, FONT_SMALL, COLOR_DIM);
  }
  if (count > MAX_ROWS) drawRight("+" + String(count - MAX_ROWS) + " more", SCREEN_W - 18, top + MAX_ROWS * rowH - 42, FONT_SMALL, COLOR_GOLD);
}

// ===================== MORE > ANIME =====================

const int ANIME_Y = PAGE_Y + SUBTABS_H + 6;
const int ANIME_CHARS = 31;

int debutHeight(const Debut& d) {
  return 16 + (int)wrapText(d.title, ANIME_CHARS).size() * 19 + 16 + 14;
}

// Splits the list into screenfuls. Returns the first item of each, plus one past the end.
std::vector<int> animePages() {
  std::vector<int> starts = { 0 };
  int used = 0;
  const int space = TABS_Y - ANIME_Y - 38;
  for (int i = 0; i < (int)pokemon.debuts.size(); i++) {
    int h = debutHeight(pokemon.debuts[i]);
    if (used > 0 && used + h > space) {
      starts.push_back(i);
      used = 0;
    }
    used += h;
  }
  starts.push_back(pokemon.debuts.size());
  return starts;
}

void drawAnime() {
  if (pokemon.debuts.empty()) {
    drawNothing("Not in the anime yet", "as of December 2026");
    return;
  }
  std::vector<int> pages = animePages();
  animePage = constrain(animePage, 0, (int)pages.size() - 2);
  int y = ANIME_Y;
  for (int i = pages[animePage]; i < pages[animePage + 1]; i++) {
    const Debut& d = pokemon.debuts[i];
    int h = debutHeight(d);
    bool isForm = d.form.length() > 0;
    drawBox(8, y, SCREEN_W - 16, h - 4, 8, COLOR_PANEL, COLOR_LINE);
    fillRound(8, y, 4, h - 4, 2, isForm ? COLOR_GOLD : COLOR_ACCENT);
    if (isForm) drawText(pokemon.name + " (" + d.form + ")", 20, y + 4, FONT_SMALL, COLOR_GOLD);
    else drawHeading(i == 0 ? "FIRST APPEARANCE" : "FIRST IN THE MAIN SHOW", 20, y + 4);
    int next = drawLines(wrapText(d.title, ANIME_CHARS), 20, y + 20, FONT_BODY, 19, COLOR_TEXT);
    drawText(d.where, 20, next + 1, FONT_SMALL, COLOR_DIM);
    y += h;
  }
  drawPager(TABS_Y - 32, animePage, (int)pages.size() - 1);
}

void drawMorePage() {
  if (moreView == MORE_SIZE) drawSizeChart();
  else if (moreView == MORE_TRAINERS) drawTrainers();
  else drawAnime();
  drawSubTabs(MORE_NAMES, MORE_COUNT, moreView, SCREEN_W);
}

// ===================== THE LIST OF ALL POKEMON =====================

const int LIST_ROWS = 7;
const int LIST_ROW_H = 50;
const int LIST_Y = 78;
const int GEN_COUNT = 9;
const int GEN_STARTS[GEN_COUNT + 1] = { 1, 152, 252, 387, 494, 650, 722, 810, 906, 99999 };

// Keeps the list from scrolling past either end
void setListTop(int position) {
  listTop = constrain(position, 0, max(0, (int)dex.size() - LIST_ROWS));
}

void drawList() {
  // Generations, 1 to 9
  fillRect(0, HEADER_H, SCREEN_W, LIST_Y - HEADER_H, COLOR_SURFACE);
  drawText("GEN", 8, HEADER_H + 14, FONT_SMALL, COLOR_DIM, 1);
  int id = dex[listTop].id;
  for (int g = 0; g < GEN_COUNT; g++) {
    bool active = (id >= GEN_STARTS[g] && id < GEN_STARTS[g + 1]);
    int x = 41 + g * 31;
    drawBox(x, HEADER_H + 7, 28, 30, 6, active ? COLOR_ACCENT : COLOR_PANEL, active ? COLOR_ACCENT : COLOR_LINE);
    drawCentered(String(g + 1), x + 14, HEADER_H + 12, FONT_BODY, active ? COLOR_TEXT : COLOR_SOFT);
  }

  for (int row = 0; row < LIST_ROWS && listTop + row < (int)dex.size(); row++) {
    const DexItem& item = dex[listTop + row];
    int y = LIST_Y + row * LIST_ROW_H;
    bool isCurrent = (listTop + row == current);
    uint16_t color = lookUp(TYPES, item.types[0]).color;
    fillRect(0, y, SCREEN_W, LIST_ROW_H - 1, isCurrent ? mix(COLOR_BG, COLOR_ACCENT, 9) : row % 2 ? COLOR_BG : COLOR_SURFACE);
    fillRect(0, y, 4, LIST_ROW_H - 1, color);
    if (loadPicture(mini, "mini", item.id)) drawPicture(mini, 10, y + 1, 48);
    char number[8];
    snprintf(number, sizeof(number), "#%04d", item.id);
    drawText(number, 68, y + 5, FONT_SMALL, COLOR_DIM);
    drawText(item.name, 68, y + 22, FONT_MEDIUM, COLOR_TEXT);
    for (int i = 0; i < 2; i++) {
      if (!item.types[i].length()) continue;
      NamedColor type = lookUp(TYPES, item.types[i]);
      drawRight(type.label, SCREEN_W - 12, y + (item.types[1].length() ? 7 + i * 18 : 16), FONT_SMALL, readable(type.color));
    }
  }

  fillRect(0, TABS_Y - 2, SCREEN_W, SCREEN_H - TABS_Y + 2, COLOR_SURFACE);
  fillRect(0, TABS_Y - 2, SCREEN_W, 1, COLOR_LINE);
  drawArrowButton(8, TABS_Y + 6, 70, 38, ICON_LEFT);
  drawArrowButton(SCREEN_W - 78, TABS_Y + 6, 70, 38, ICON_RIGHT);
  drawBox(86, TABS_Y + 6, 71, 38, 6, COLOR_PANEL, COLOR_LINE);
  drawCentered("RANDOM", 121, TABS_Y + 17, FONT_SMALL, COLOR_GOLD);
  drawBox(163, TABS_Y + 6, 71, 38, 6, COLOR_PANEL, COLOR_LINE);
  drawCentered("CLOSE", 198, TABS_Y + 17, FONT_SMALL, COLOR_SOFT);
}

// ===================== EVERYTHING TOGETHER =====================

void drawPage() {
  unsigned long started = millis();
  fillRect(0, 0, SCREEN_W, SCREEN_H, COLOR_BG);
  drawHeader();
  if (listOpen) {
    drawList();
  } else {
    if (page == PAGE_ART) drawArtPage();
    else if (page == PAGE_DEX) drawDexPage();
    else if (page == PAGE_STATS) drawStatsPage();
    else if (page == PAGE_EVO) drawEvoPage();
    else if (page == PAGE_FORMS) drawFormsPage();
    else drawMorePage();
    drawNameBar();
    drawTabs();
  }
  unsigned long drawn = millis();
  showScreen();
  Serial.printf("#%04d %s, %s: drew in %lu ms, sent in %lu ms\n", pokemon.id, pokemon.name.c_str(),
                listOpen ? "LIST" : PAGE_NAMES[page], drawn - started, millis() - drawn);
}

// The startup screen, also used for errors and for saying goodbye
void showMessage(const String& title, const String& hint) {
  Serial.println(title + " - " + hint);
  fillRect(0, 0, SCREEN_W, SCREEN_H, COLOR_BG);
  for (int y = 40; y < 352; y++) {
    for (int x = 0; x < SCREEN_W; x++) {
      int dx = x - 160, dy = y - 196;
      int strength = max(0, 256 - (dx * dx + dy * dy) / 95);       // fades out 156 pixels away
      strength = strength * strength / 1024;                       // 64 in the middle
      canvas[y * SCREEN_W + x] = smoothColor(8 + strength / 5, 8 + strength * 2 / 3, 8 + strength, x, y);
    }
  }
  drawLight(160, 196, 34);
  drawCentered(title, SCREEN_W / 2, 262, FONT_MEDIUM, COLOR_ACCENT, 3);
  fillRect(130, 294, 60, 2, COLOR_LINE);
  drawCentered(hint, SCREEN_W / 2, 306, FONT_SMALL, COLOR_SOFT);
  showScreen();
}
