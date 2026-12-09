/*
  Pokedex, sketch 2: info pages
  Board: Waveshare ESP32-S3-Touch-LCD-3.5

  Tabs at the bottom:
    ART ....... the picture. Tap its left or right half for the previous or next Pokemon.
                Tap the tab again to switch: official art, pixel sprite, 3D-style.
                Tap SHINY in the corner to see the shiny version
    DEX ....... Pokedex entries. Tap the lower panel's left or right half to change game
    STATS ..... base stats, height, weight and ability
    EVO ....... evolutions. Tap one to jump to it

  The < and > at the top change Pokemon on every page.
  The BOOT button also goes to the next Pokemon, and wakes the screen if it goes blank.

  PWR button:
    Press briefly ....... turns the screen off or on
    Hold 2 seconds ...... turns everything off (let go when it says Goodbye)
  Left alone, the screen dims after 1 minute. After 5 it turns itself off, or only the screen
  if it's plugged in. It remembers which Pokemon you were looking at.

  Arduino IDE > Tools:
    Board ................ ESP32S3 Dev Module
    USB CDC On Boot ...... Enabled
    Flash Size ........... 16MB
    Partition Scheme ..... 16M Flash (3MB APP/9.9MB FATFS)
    PSRAM ................ OPI PSRAM

  The other tabs in the Arduino IDE:
    Screen.h ... starts the screen and sends pictures to it
    DexData.h .. reads Pokemon from the SD card
    Power.h .... battery, PWR button and brightness
*/

#include "Screen.h"
#include "DexData.h"
#include "Power.h"
#include <Preferences.h>
#include "TouchDrvFT6X36.hpp"

// ===================== SETTINGS =====================

const int SD_CLK = 11;
const int SD_CMD = 10;
const int SD_D0 = 9;
const int BOOT_BUTTON = 0;          // reads LOW while pressed

const unsigned long DIM_AFTER = 60 * 1000UL;        // 1 minute, in milliseconds
const unsigned long OFF_AFTER = 5 * 60 * 1000UL;    // 5 minutes
const int BRIGHT = 255, DIM = 40;                   // brightness, 0 to 255

const int IMAGE_SIZE = 240;         // set by build_dex.py
const int THUMB_SIZE = IMAGE_SIZE / 2;
const size_t IMAGE_BYTES = IMAGE_SIZE * IMAGE_SIZE * 2;

const int HEADER_H = 44;
const int TABS_Y = 432;             // the tabs fill the screen from here down
const int ENTRY_Y = 190;            // top of the panel on the DEX page

const uint16_t COLOR_BG = COLOR(0x0D0D0D);
const uint16_t COLOR_PANEL = COLOR(0x1A1A1A);
const uint16_t COLOR_LINE = COLOR(0x333333);
const uint16_t COLOR_ACCENT = COLOR(0xC0392B);
const uint16_t COLOR_TEXT = COLOR(0xEEEEEE);
const uint16_t COLOR_DIM = COLOR(0x999999);
const uint16_t COLOR_BLACK = COLOR(0x111111);
const uint16_t COLOR_GOLD = COLOR(0xFFDD57);
const uint16_t COLOR_GREEN = COLOR(0x7AC74C);

enum Page { PAGE_ART, PAGE_DEX, PAGE_STATS, PAGE_EVO, PAGE_COUNT };
const char* const PAGE_NAMES[PAGE_COUNT] = { "ART", "DEX", "STATS", "EVO" };

// Picture styles: what the first tab says, and the folders on the card
struct ArtStyle {
  const char* label;
  const char* folder;
  const char* shinyFolder;
};
const ArtStyle STYLES[] = {
  { "ART", "art", "art_s" },
  { "PIXEL", "pixel", "pixel_s" },
  { "3D", "home", "home_s" },
};
const int STYLE_COUNT = 3;

// The SHINY button, in the top right corner of the ART page
const int SHINY_X = 262, SHINY_Y = 52, SHINY_W = 50, SHINY_H = 30;

// ===================== GLOBALS =====================

TouchDrvFT6X36 touch;

std::vector<DexItem> dex;           // every Pokemon on the card
int current = 0;                    // position in dex (not the dex number)
Pokemon pokemon;                    // full details of the one on screen
int page = PAGE_ART;
int entryIndex = 0;                 // which dex entry is showing
int style = 0;                      // which picture style, from STYLES
bool shiny = false;

uint16_t* image = nullptr;          // the 240 x 240 picture
uint16_t* thumb = nullptr;          // a 120 x 120 copy for the DEX page
bool imageOk = false;

bool ready = false;                 // true once setup() has finished without an error
bool touchWorks = false;
bool wasPressed = false;

unsigned long lastActivity = 0;     // when something was last pressed
int brightness = BRIGHT;            // BRIGHT, DIM or 0 (off)
bool lockedByButton = false;        // PWR turned the screen off, so only PWR turns it on
Preferences saved;                  // small memory that survives being switched off

// ===================== TEXT =====================
// The built-in font is 6 x 8 pixels per letter, multiplied by the text size.

void drawText(const String& text, int x, int y, int size, uint16_t color) {
  gfx->setTextSize(size);
  gfx->setTextColor(color);
  gfx->setCursor(x, y);
  gfx->print(text);
}

void drawCentered(const String& text, int centerX, int y, int size, uint16_t color) {
  drawText(text, centerX - (int)text.length() * 6 * size / 2, y, size, color);
}

void drawRight(const String& text, int rightX, int y, int size, uint16_t color) {
  drawText(text, rightX - (int)text.length() * 6 * size, y, size, color);
}

// Breaks text into lines of at most maxChars, without cutting words in half
std::vector<String> wrapText(const String& text, int maxChars) {
  std::vector<String> lines;
  int start = 0;
  int length = text.length();
  while (start < length) {
    int end = start + maxChars;
    if (end >= length) {
      end = length;
    } else {
      int space = end;
      while (space > start && text[space] != ' ') space--;
      if (space > start) end = space;       // otherwise one huge word: cut it
    }
    lines.push_back(text.substring(start, end));
    start = end;
    while (start < length && text[start] == ' ') start++;
  }
  return lines;
}

// Draws wrapped text in a box. Uses size 2, or size 1 if it wouldn't fit. Returns the next free y.
int drawParagraph(const String& text, int x, int y, int width, int height, uint16_t color) {
  for (int size = 2; size >= 1; size--) {
    int lineHeight = 8 * size + 4;
    std::vector<String> lines = wrapText(text, width / (6 * size));
    if (size == 2 && (int)lines.size() * lineHeight > height) continue;   // try smaller
    for (const String& line : lines) {
      if (height < lineHeight) break;
      drawText(line, x, y, size, color);
      y += lineHeight;
      height -= lineHeight;
    }
    return y;
  }
  return y;
}

void showMessage(const String& title, const String& hint) {
  Serial.println(title + " - " + hint);
  gfx->fillScreen(COLOR_BG);
  drawCentered(title, SCREEN_W / 2, 210, 2, COLOR_ACCENT);
  drawCentered(hint, SCREEN_W / 2, 245, 1, COLOR_TEXT);
  showScreen();
}

// ===================== PICTURES =====================

// The .bin files are already in the screen's format, so there's nothing to decode
bool loadImage(const char* folder, int id) {
  char path[40];
  snprintf(path, sizeof(path), "/pokedex/%s/%04d.bin", folder, id);
  File file = SD_MMC.open(path);
  if (!file) {
    Serial.printf("Can't open %s\n", path);
    return false;
  }
  size_t bytesRead = file.read((uint8_t*)image, IMAGE_BYTES);
  file.close();
  return bytesRead == IMAGE_BYTES;
}

// Makes the half-size copy. Each small pixel is the average of a 2 x 2 block of big ones.
void makeThumb() {
  for (int y = 0; y < THUMB_SIZE; y++) {
    for (int x = 0; x < THUMB_SIZE; x++) {
      int red = 0, green = 0, blue = 0;
      for (int i = 0; i < 4; i++) {
        uint16_t pixel = image[(y * 2 + i / 2) * IMAGE_SIZE + x * 2 + i % 2];
        red += pixel >> 11;
        green += (pixel >> 5) & 0x3F;
        blue += pixel & 0x1F;
      }
      thumb[y * THUMB_SIZE + x] = (red / 4) << 11 | (green / 4) << 5 | (blue / 4);
    }
  }
}

// ===================== PARTS OF THE PAGES =====================

// A small battery with its level, centered at the bottom of the header
void drawBattery() {
  if (batteryPercent < 0) return;
  String label = String(batteryPercent) + "%";
  if (charging) label += " charging";
  int x = (SCREEN_W - 26 - (int)label.length() * 6) / 2;
  uint16_t color = charging ? COLOR_GOLD : (batteryPercent <= 15) ? COLOR_ACCENT : COLOR_GREEN;
  gfx->fillRect(x, 30, 18, 9, COLOR_DIM);                                 // outline
  gfx->fillRect(x + 18, 32, 2, 5, COLOR_DIM);                             // tip
  gfx->fillRect(x + 1, 31, 16, 7, COLOR_BG);
  gfx->fillRect(x + 1, 31, max(1, 16 * batteryPercent / 100), 7, color);  // level
  drawText(label, x + 26, 31, 1, COLOR_DIM);
}

void drawHeader() {
  char number[8];
  snprintf(number, sizeof(number), "#%04d ", dex[current].id);
  gfx->fillRect(0, 0, SCREEN_W, HEADER_H, COLOR_PANEL);
  drawText("<", 14, 10, 3, COLOR_ACCENT);
  drawRight(">", SCREEN_W - 14, 10, 3, COLOR_ACCENT);
  drawCentered(String(number) + dex[current].name, SCREEN_W / 2, batteryPercent < 0 ? 14 : 8, 2, COLOR_TEXT);
  drawBattery();
}

void drawTabs() {
  int width = SCREEN_W / PAGE_COUNT;
  for (int i = 0; i < PAGE_COUNT; i++) {
    bool active = (i == page);
    gfx->fillRect(i * width, TABS_Y, width, SCREEN_H - TABS_Y, active ? COLOR_ACCENT : COLOR_PANEL);
    if (i > 0) gfx->fillRect(i * width, TABS_Y, 1, SCREEN_H - TABS_Y, COLOR_LINE);
    const char* label = (i == PAGE_ART) ? STYLES[style].label : PAGE_NAMES[i];
    drawCentered(label, i * width + width / 2, TABS_Y + 16, 2, active ? COLOR_TEXT : COLOR_DIM);
  }
}

void drawTypeBadge(const String& type, int x, int y, int width) {
  NamedColor t = lookUp(TYPES, type);
  gfx->fillRoundRect(x, y, width, 26, 5, t.color);
  drawCentered(t.label, x + width / 2, y + 6, 2, COLOR_BLACK);
}

// ===================== PAGES =====================

void drawArtPage() {
  const int center = SCREEN_W / 2;
  if (imageOk) {
    gfx->draw16bitRGBBitmap((SCREEN_W - IMAGE_SIZE) / 2, 50, image, IMAGE_SIZE, IMAGE_SIZE);
  } else {
    drawCentered("No picture", center, 160, 2, COLOR_DIM);
  }
  gfx->fillRoundRect(SHINY_X, SHINY_Y, SHINY_W, SHINY_H, 5, shiny ? COLOR_GOLD : COLOR_PANEL);
  drawCentered("SHINY", SHINY_X + SHINY_W / 2, SHINY_Y + 11, 1, shiny ? COLOR_BLACK : COLOR_DIM);

  drawCentered(pokemon.name, center, 302, 3, shiny ? COLOR_GOLD : COLOR_TEXT);
  drawCentered(pokemon.genus, center, 336, 2, COLOR_DIM);

  const int width = 112, gap = 12;
  int count = pokemon.types.size();
  int x = (SCREEN_W - count * width - (count - 1) * gap) / 2;
  for (const String& type : pokemon.types) {
    drawTypeBadge(type, x, 374, width);
    x += width + gap;
  }
}

void drawDexPage() {
  // Top: small picture on the left, details on the right
  if (imageOk) gfx->draw16bitRGBBitmap(14, 56, thumb, THUMB_SIZE, THUMB_SIZE);
  const int x = 150;
  drawText(pokemon.name, x, 62, 2, COLOR_TEXT);
  drawText(pokemon.genus, x, 86, 1, COLOR_DIM);
  int y = 106;
  for (const String& type : pokemon.types) {
    drawTypeBadge(type, x, y, 112);
    y += 32;
  }

  // Bottom: the entry
  const int panelH = TABS_Y - ENTRY_Y - 8;
  gfx->fillRoundRect(8, ENTRY_Y, SCREEN_W - 16, panelH, 6, COLOR_PANEL);
  if (pokemon.entries.empty()) {
    drawCentered("No entries", SCREEN_W / 2, ENTRY_Y + 90, 2, COLOR_DIM);
    return;
  }
  const DexEntry& entry = pokemon.entries[entryIndex];
  gfx->fillRect(18, ENTRY_Y + 10, 6, 34, lookUp(GAMES, entry.firstGame).color);
  drawParagraph(entry.games, 32, ENTRY_Y + 10, SCREEN_W - 50, 36, COLOR_TEXT);
  drawParagraph(entry.text, 20, ENTRY_Y + 54, SCREEN_W - 38, panelH - 84, COLOR_TEXT);

  String position = String(entryIndex + 1) + " of " + String((int)pokemon.entries.size());
  int footerY = ENTRY_Y + panelH - 24;
  drawText("<", 20, footerY, 2, COLOR_ACCENT);
  drawCentered(position, SCREEN_W / 2, footerY, 2, COLOR_DIM);
  drawRight(">", SCREEN_W - 20, footerY, 2, COLOR_ACCENT);
}

void drawStatsPage() {
  uint16_t barColor = pokemon.types.empty() ? COLOR_ACCENT : lookUp(TYPES, pokemon.types[0]).color;
  const int barX = 110, barW = 196;
  int total = 0;
  int y = 64;
  for (int i = 0; i < 6; i++) {
    total += pokemon.stats[i];
    drawText(STAT_LABELS[i], 14, y, 2, COLOR_DIM);
    drawRight(String(pokemon.stats[i]), 98, y, 2, COLOR_TEXT);
    gfx->fillRect(barX, y, barW, 16, COLOR_PANEL);
    gfx->fillRect(barX, y, barW * min(pokemon.stats[i], 255) / 255, 16, barColor);   // 255 = highest possible
    y += 32;
  }
  drawText("TOTAL", 14, y + 4, 2, COLOR_ACCENT);
  drawText(String(total), barX, y + 4, 2, COLOR_TEXT);

  gfx->fillRect(14, 296, SCREEN_W - 28, 1, COLOR_LINE);
  drawText("Height", 14, 314, 2, COLOR_DIM);
  drawText(String(pokemon.heightM, 1) + " m", barX, 314, 2, COLOR_TEXT);
  drawText("Weight", 14, 346, 2, COLOR_DIM);
  drawText(String(pokemon.weightKg, 1) + " kg", barX, 346, 2, COLOR_TEXT);
  drawText("Ability", 14, 378, 2, COLOR_DIM);
  drawText(pokemon.ability, barX, 378, 2, COLOR_TEXT);
}

// Where is this dex number in our list? Returns -1 if it isn't on the card.
int findInDex(int id) {
  for (int i = 0; i < (int)dex.size(); i++) {
    if (dex[i].id == id) return i;
  }
  return -1;
}

int evoRowHeight() {
  int rows = max(1, (int)pokemon.evolutions.size());
  return min(64, (TABS_Y - HEADER_H - 16) / rows);
}

void drawEvoPage() {
  int rowH = evoRowHeight();
  int y = HEADER_H + 8;
  for (const Evolution& e : pokemon.evolutions) {
    bool isCurrent = (e.id == pokemon.id);
    bool onCard = findInDex(e.id) >= 0;
    gfx->fillRoundRect(8, y, SCREEN_W - 16, rowH - 6, 5, isCurrent ? COLOR_ACCENT : COLOR_PANEL);
    int textY = y + (rowH - 6 - 26) / 2;
    drawText(e.name, 20, textY, 2, (isCurrent || onCard) ? COLOR_TEXT : COLOR_DIM);
    String detail = (e.from == 0) ? "First stage" : e.how;
    if (!onCard) detail += "  (not on this card)";
    drawText(detail, 20, textY + 18, 1, isCurrent ? COLOR_TEXT : COLOR_DIM);
    y += rowH;
  }
  if (pokemon.evolutions.size() == 1) {
    drawCentered("Does not evolve", SCREEN_W / 2, y + 24, 2, COLOR_DIM);
  }
}

void drawPage() {
  unsigned long started = millis();
  gfx->fillScreen(COLOR_BG);
  drawHeader();
  if (page == PAGE_ART) drawArtPage();
  else if (page == PAGE_DEX) drawDexPage();
  else if (page == PAGE_STATS) drawStatsPage();
  else drawEvoPage();
  drawTabs();
  unsigned long drawn = millis();
  showScreen();
  Serial.printf("#%04d %s, %s page: drew in %lu ms, sent in %lu ms\n", dex[current].id,
                dex[current].name.c_str(), PAGE_NAMES[page], drawn - started, millis() - drawn);
}

// ===================== ACTIONS =====================

// Loads the current Pokemon's picture in the chosen style
void loadPicture() {
  const char* folder = shiny ? STYLES[style].shinyFolder : STYLES[style].folder;
  imageOk = loadImage(folder, dex[current].id);
  if (imageOk) makeThumb();
}

void goToPokemon(int position) {
  int count = dex.size();
  current = (position + count) % count;     // wraps around at both ends
  entryIndex = 0;
  if (!loadPokemon(dex[current].id, pokemon)) {
    pokemon = Pokemon();                    // show at least the name
    pokemon.id = dex[current].id;
    pokemon.name = dex[current].name;
  }
  loadPicture();
  drawPage();
}

void changeEntry(int direction) {
  int count = pokemon.entries.size();
  if (count < 2) return;
  entryIndex = (entryIndex + direction + count) % count;
  drawPage();
}

void handleTap(int x, int y) {
  int direction = (x < SCREEN_W / 2) ? -1 : 1;

  if (y >= TABS_Y) {                        // tabs
    int tapped = constrain(x * PAGE_COUNT / SCREEN_W, 0, PAGE_COUNT - 1);
    if (tapped != page) {
      page = tapped;
      drawPage();
    } else if (page == PAGE_ART) {          // already there: next picture style
      style = (style + 1) % STYLE_COUNT;
      loadPicture();
      drawPage();
    }
  } else if (y < HEADER_H + 6) {            // < and > at the top
    goToPokemon(current + direction);
  } else if (page == PAGE_ART && x >= SHINY_X - 8 && y < SHINY_Y + SHINY_H + 10) {
    shiny = !shiny;
    loadPicture();
    drawPage();
  } else if (page == PAGE_ART) {
    goToPokemon(current + direction);
  } else if (page == PAGE_DEX && y >= ENTRY_Y) {
    changeEntry(direction);
  } else if (page == PAGE_EVO) {
    int row = (y - HEADER_H - 8) / evoRowHeight();
    if (row >= 0 && row < (int)pokemon.evolutions.size()) {
      int position = findInDex(pokemon.evolutions[row].id);
      if (position >= 0 && position != current) goToPokemon(position);
    }
  }
}

// ===================== SLEEPING AND TURNING OFF =====================

void changeBrightness(int level) {
  brightness = level;
  setBrightness(level);
}

void wakeUp() {
  lastActivity = millis();
  lockedByButton = false;
  if (brightness != BRIGHT) changeBrightness(BRIGHT);
}

// Remembers where you were. Only writes what has changed, so the memory doesn't wear out.
void savePlace() {
  if (saved.getInt("id", 0) != dex[current].id) saved.putInt("id", dex[current].id);
  if (saved.getInt("style", 0) != style) saved.putInt("style", style);
  if (saved.getBool("shiny", false) != shiny) saved.putBool("shiny", shiny);
}

void loadPlace() {
  style = constrain(saved.getInt("style", 0), 0, STYLE_COUNT - 1);
  shiny = saved.getBool("shiny", false);
  current = max(0, findInDex(saved.getInt("id", 0)));     // the first one if it isn't on the card
}

void turnOff(bool buttonHeld) {
  savePlace();
  changeBrightness(BRIGHT);
  showMessage("Goodbye!", "Press PWR to turn back on");
  if (buttonHeld) waitForPowerButtonRelease();
  else delay(1500);
  setBrightness(0);
  power.shutdown();

  // Still here? Then the power didn't go off, so just keep the screen dark.
  delay(1500);
  Serial.println("Couldn't turn off. Screen off instead.");
  power.clearIrqStatus();
  drawPage();
  changeBrightness(0);
  lockedByButton = true;
  lastActivity = millis();
}

void checkPower() {
  PowerButton press = readPowerButton();
  if (press == PRESS_LONG) {
    turnOff(true);
    return;
  }
  if (press == PRESS_SHORT) {
    if (brightness == 0) {
      wakeUp();
    } else {
      savePlace();
      changeBrightness(0);
      lockedByButton = true;
      lastActivity = millis();
    }
  }

  // Check the battery every 10 seconds, and redraw only the header if it changed
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000) {
    lastCheck = millis();
    if (readBattery()) {
      drawHeader();
      showRows(0, HEADER_H);
    }
  }

  unsigned long idle = millis() - lastActivity;
  if (idle > OFF_AFTER && !onUsb) {
    turnOff(false);
  } else if (idle > OFF_AFTER && brightness != 0) {
    changeBrightness(0);
  } else if (idle > DIM_AFTER && brightness == BRIGHT) {
    savePlace();
    changeBrightness(DIM);
  }
}

// ===================== INPUT =====================

// A press counts once, when it starts, so holding your finger down won't repeat it
void checkInput() {
  int16_t x[2], y[2];                       // room for two fingers
  bool button = (digitalRead(BOOT_BUTTON) == LOW);
  bool finger = !button && touchWorks && touch.getPoint(x, y, 2) > 0;
  bool isPressed = button || finger;
  bool justPressed = isPressed && !wasPressed;
  wasPressed = isPressed;
  if (!justPressed) return;

  // If the screen was dim or off, the first press only wakes it up
  if (lockedByButton && !button) return;
  bool wasAsleep = (brightness != BRIGHT);
  wakeUp();
  if (wasAsleep && !button) return;

  if (button) {
    wakeScreen();
    goToPokemon(current + 1);
  } else {
    if (SCREEN_FLIPPED) handleTap(SCREEN_W - 1 - x[0], SCREEN_H - 1 - y[0]);
    else handleTap(x[0], y[0]);
  }
}

// ===================== SETUP AND LOOP =====================

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON, INPUT_PULLUP);

  image = (uint16_t*)ps_malloc(IMAGE_BYTES);
  thumb = (uint16_t*)ps_malloc(THUMB_SIZE * THUMB_SIZE * 2);
  if (!startScreen() || !image || !thumb) {
    Serial.println("Not enough memory. Set Tools > PSRAM to OPI PSRAM");
    return;
  }

  startPower();

  // This panel sometimes needs waking more than once
  wakeScreen();
  showMessage("POKEDEX", "Loading...");
  wakeScreen();
  showScreen();

  touchWorks = touch.begin(Wire, FT6X36_SLAVE_ADDRESS);
  if (!touchWorks) Serial.println("Touch not found. Use the BOOT button instead.");

  // "true" means 1-bit mode: this board connects only one SD data pin
  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) {
    showMessage("Can't read SD card", "Check the card, then press RESET");
    return;
  }
  if (!loadIndex(dex)) {
    showMessage("No Pokedex files", "The card needs /pokedex/index.csv");
    return;
  }
  Serial.printf("Found %u Pokemon\n", (unsigned)dex.size());

  wakeScreen();
  saved.begin("pokedex");
  loadPlace();
  goToPokemon(current);
  lastActivity = millis();
  ready = true;
}

void loop() {
  if (ready) {
    checkInput();
    checkPower();
  }

  // Report every 5 seconds, so the Serial Monitor always shows what's going on
  static unsigned long lastReport = 0;
  if (millis() - lastReport > 5000) {
    lastReport = millis();
    if (ready) Serial.printf("Running. %s, %s page. Touch %s. Battery %d%%%s%s\n", dex[current].name.c_str(),
                             PAGE_NAMES[page], touchWorks ? "OK" : "not found", batteryPercent,
                             charging ? ", charging" : "", onUsb ? ", USB" : "");
    else Serial.println("Stopped because of an error. Press RESET to see it.");
  }
  delay(20);
}
