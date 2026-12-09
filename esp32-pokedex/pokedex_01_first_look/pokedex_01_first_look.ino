/*
  Pokedex, sketch 1: first look
  Board: Waveshare ESP32-S3-Touch-LCD-3.5

  Reads the "pokedex" folder from the microSD card and shows one Pokemon at a time.

    Tap the right half of the screen ... next Pokemon
    Tap the left half .................. previous Pokemon
    BOOT button ........................ next Pokemon, and wakes the screen up again

  Arduino IDE > Tools:
    Board ................ ESP32S3 Dev Module
    USB CDC On Boot ...... Enabled
    Flash Size ........... 16MB
    Partition Scheme ..... 16M Flash (3MB APP/9.9MB FATFS)
    PSRAM ................ OPI PSRAM
*/

#include <vector>
#include <Wire.h>
#include <SD_MMC.h>
#include <Arduino_GFX_Library.h>
#include "TouchDrvFT6X36.hpp"

// ===================== PINS (from Waveshare's examples) =====================

const int LCD_MOSI = 1;
const int LCD_SCLK = 5;
const int LCD_DC = 3;
const int LCD_BACKLIGHT = 6;

const int I2C_SDA = 8;  // shared by the touch chip and the TCA9554
const int I2C_SCL = 7;

const int SD_CLK = 11;
const int SD_CMD = 10;
const int SD_D0 = 9;

const int RESET_CHIP = 0x20;  // I2C address of the TCA9554; its pin 1 resets the screen

const int BOOT_BUTTON = 0;  // reads LOW while pressed

// ===================== DATA TYPES =====================
// These sit above every function because the Arduino IDE needs to see them first.

// One line of index.csv
struct DexItem {
  int id;
  String name;
  String type1;
  String type2;  // empty if it only has one type
};

struct TypeColor {
  const char* name;
  uint16_t color;
};

// ===================== LAYOUT AND COLORS =====================

const int SCREEN_W = 320;
const int SCREEN_H = 480;

const int IMAGE_SIZE = 240;                              // set by build_dex.py
const size_t IMAGE_BYTES = IMAGE_SIZE * IMAGE_SIZE * 2;  // 2 bytes per pixel
const int IMAGE_X = (SCREEN_W - IMAGE_SIZE) / 2;
const int IMAGE_Y = 52;

// The screen wants 16-bit colors: 5 bits red, 6 bits green, 5 bits blue.
// This turns a normal web color like 0xC0392B into one.
#define COLOR(rgb) \
  (uint16_t)((((rgb) >> 8) & 0xF800) | (((rgb) >> 5) & 0x07E0) | (((rgb) >> 3) & 0x001F))

// Same colors as Poke-A-Day
const uint16_t COLOR_BG = COLOR(0x0D0D0D);
const uint16_t COLOR_HEADER = COLOR(0x1A1A1A);
const uint16_t COLOR_ACCENT = COLOR(0xC0392B);
const uint16_t COLOR_TEXT = COLOR(0xEEEEEE);
const uint16_t COLOR_DIM = COLOR(0x888888);
const uint16_t COLOR_BADGE_TEXT = COLOR(0x111111);

const TypeColor TYPE_COLORS[] = {
  { "normal", COLOR(0xA8A77A) },
  { "fire", COLOR(0xEE8130) },
  { "water", COLOR(0x6390F0) },
  { "electric", COLOR(0xF7D02C) },
  { "grass", COLOR(0x7AC74C) },
  { "ice", COLOR(0x96D9D6) },
  { "fighting", COLOR(0xC22E28) },
  { "poison", COLOR(0xA33EA1) },
  { "ground", COLOR(0xE2BF65) },
  { "flying", COLOR(0xA98FF3) },
  { "psychic", COLOR(0xF95587) },
  { "bug", COLOR(0xA6B91A) },
  { "rock", COLOR(0xB6A136) },
  { "ghost", COLOR(0x735797) },
  { "dragon", COLOR(0x6F35FC) },
  { "dark", COLOR(0x705746) },
  { "steel", COLOR(0xB7B7CE) },
  { "fairy", COLOR(0xD685AD) },
};

// ===================== GLOBALS =====================

TouchDrvFT6X36 touch;

// Everything is drawn into this picture in memory first. showScreen() then sends the
// finished picture to the real screen.
Arduino_Canvas* gfx = new Arduino_Canvas(SCREEN_W, SCREEN_H, nullptr);

std::vector<DexItem> dex;  // every Pokemon on the card
int current = 0;           // which one is on screen (a position in dex, not a dex number)
uint16_t* imageBuffer = nullptr;

bool ready = false;  // becomes true once setup() has finished without an error
bool touchWorks = false;
bool wasPressed = false;  // was something pressed last time through loop()?

// ===================== THE SCREEN ITSELF =====================
// This is the same code as screen_test_2, which is known to work on this board.

void sendByte(uint8_t value) {
  for (int bit = 7; bit >= 0; bit--) {
    digitalWrite(LCD_MOSI, (value >> bit) & 1);
    digitalWrite(LCD_SCLK, HIGH);  // the screen reads the bit here
    digitalWrite(LCD_SCLK, LOW);
  }
}

void sendCommand(uint8_t command) {
  digitalWrite(LCD_DC, LOW);   // LOW = this byte is a command
  sendByte(command);
  digitalWrite(LCD_DC, HIGH);  // HIGH = the bytes after it are data
}

void writeResetChip(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(RESET_CHIP);
  Wire.write(reg);
  Wire.write(value);
  if (Wire.endTransmission() != 0) Serial.println("Reset chip didn't answer");
}

// Sends the picture in memory to the screen
void showScreen() {
  const uint16_t* pixels = gfx->getFramebuffer();
  sendCommand(0x2A);  // columns 0 to 319
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0x3F);
  sendCommand(0x2B);  // rows 0 to 479
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0xDF);
  sendCommand(0x2C);  // pixels follow
  for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
    sendByte(pixels[i] >> 8);
    sendByte(pixels[i] & 0xFF);
  }
}

// Resets the screen and starts it from scratch. This panel doesn't always wake up on the
// first try (Waveshare's own demos work around it too), so we call this more than once.
void wakeScreen() {
  writeResetChip(1, 0xFF);  // outputs high
  writeResetChip(3, 0xFD);  // only pin 1 is an output
  delay(20);
  writeResetChip(1, 0xFD);  // pin 1 low: hold in reset
  delay(50);
  writeResetChip(1, 0xFF);  // pin 1 high: run
  delay(150);

  sendCommand(0x01);  // software reset
  delay(150);
  sendCommand(0x11);  // wake up
  delay(150);
  sendCommand(0x3A); sendByte(0x55);  // 16-bit color
  sendCommand(0x36); sendByte(0x48);  // portrait. If text looks backwards, use 0x08
  sendCommand(0x21);  // this panel uses inverted colors
  sendCommand(0x29);  // display on
  delay(50);
}

// ===================== DRAWING =====================

// The built-in font is 6 x 8 pixels per letter, multiplied by the text size
void drawCentered(const String& text, int y, int size, uint16_t textColor) {
  int width = text.length() * 6 * size;
  gfx->setTextSize(size);
  gfx->setTextColor(textColor);
  gfx->setCursor((SCREEN_W - width) / 2, y);
  gfx->print(text);
}

void showError(const String& title, const String& hint) {
  Serial.println("ERROR: " + title + " - " + hint);
  gfx->fillScreen(COLOR_BG);
  drawCentered(title, 200, 2, COLOR_ACCENT);
  drawCentered(hint, 235, 1, COLOR_TEXT);
  drawCentered("Fix it, then press RESET", 255, 1, COLOR_DIM);
  showScreen();
}

uint16_t typeColor(const String& type) {
  for (const TypeColor& t : TYPE_COLORS) {
    if (type == t.name) return t.color;
  }
  return COLOR_DIM;
}

void drawTypeBadge(const String& type, int x, int y, int width) {
  String label = type;
  label.toUpperCase();
  gfx->fillRoundRect(x, y, width, 26, 5, typeColor(type));
  gfx->setTextSize(2);
  gfx->setTextColor(COLOR_BADGE_TEXT);
  gfx->setCursor(x + (width - (int)label.length() * 12) / 2, y + 6);
  gfx->print(label);
}

void drawTypes(const DexItem& p) {
  const int width = 112, gap = 12, y = 350;
  if (p.type2.length() == 0) {
    drawTypeBadge(p.type1, (SCREEN_W - width) / 2, y, width);
  } else {
    int left = (SCREEN_W - width * 2 - gap) / 2;
    drawTypeBadge(p.type1, left, y, width);
    drawTypeBadge(p.type2, left + width + gap, y, width);
  }
}

// The .bin files are already in the screen's own format, so there's nothing to
// decode: read the whole file into memory, then send it to the screen.
bool drawImage(const char* folder, int id) {
  char path[48];
  snprintf(path, sizeof(path), "/pokedex/%s/%04d.bin", folder, id);

  File file = SD_MMC.open(path);
  if (!file) {
    Serial.printf("Can't open %s\n", path);
    return false;
  }
  size_t bytesRead = file.read((uint8_t*)imageBuffer, IMAGE_BYTES);
  file.close();

  if (bytesRead != IMAGE_BYTES) {
    Serial.printf("%s is the wrong size (%u bytes)\n", path, (unsigned)bytesRead);
    return false;
  }
  gfx->draw16bitRGBBitmap(IMAGE_X, IMAGE_Y, imageBuffer, IMAGE_SIZE, IMAGE_SIZE);
  return true;
}

void showPokemon(int position) {
  const DexItem& p = dex[position];
  Serial.printf("Showing #%04d %s\n", p.id, p.name.c_str());

  // Header: title on the left, dex number on the right
  char number[8];
  snprintf(number, sizeof(number), "#%04d", p.id);
  gfx->fillRect(0, 0, SCREEN_W, 40, COLOR_HEADER);
  gfx->setTextSize(2);
  gfx->setTextColor(COLOR_ACCENT);
  gfx->setCursor(12, 12);
  gfx->print("POKEDEX");
  gfx->setTextColor(COLOR_DIM);
  gfx->setCursor(SCREEN_W - 12 - 5 * 12, 12);
  gfx->print(number);

  // Picture. Change "art" to "pixel" or "home", or add _s for shiny: "art_s"
  if (!drawImage("art", p.id)) {
    gfx->fillRect(IMAGE_X, IMAGE_Y, IMAGE_SIZE, IMAGE_SIZE, COLOR_BG);
    drawCentered("No picture", IMAGE_Y + 112, 2, COLOR_DIM);
  }

  // Clear the old name and types, then draw the new ones
  gfx->fillRect(0, IMAGE_Y + IMAGE_SIZE, SCREEN_W, SCREEN_H - IMAGE_Y - IMAGE_SIZE, COLOR_BG);
  drawCentered(p.name, 308, 3, COLOR_TEXT);
  drawTypes(p);
  drawCentered("< tap left      tap right >", 445, 1, COLOR_DIM);

  unsigned long started = millis();
  showScreen();
  Serial.printf("Sent to the screen in %lu ms\n", millis() - started);
}

// ===================== SD CARD =====================

// index.csv has one Pokemon per line, like: 1,Bulbasaur,grass,poison
bool loadIndex() {
  File file = SD_MMC.open("/pokedex/index.csv");
  if (!file) return false;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    int comma1 = line.indexOf(',');
    int comma2 = line.indexOf(',', comma1 + 1);
    int comma3 = line.indexOf(',', comma2 + 1);
    if (comma1 < 0 || comma2 < 0 || comma3 < 0) continue;  // skip blank or broken lines

    DexItem item;
    item.id = line.substring(0, comma1).toInt();
    item.name = line.substring(comma1 + 1, comma2);
    item.type1 = line.substring(comma2 + 1, comma3);
    item.type2 = line.substring(comma3 + 1);
    dex.push_back(item);
  }
  file.close();
  return !dex.empty();
}

// ===================== INPUT =====================

// Returns 1 for next, -1 for previous, 0 for nothing.
// A press counts once, when it starts, so holding your finger down won't skip ahead.
int readInput() {
  int direction = 0;

  if (digitalRead(BOOT_BUTTON) == LOW) {
    direction = 1;
  } else if (touchWorks) {
    int16_t x[2], y[2];  // the touch chip can report two fingers, so leave room for both
    if (touch.getPoint(x, y, 2) > 0) {
      direction = (x[0] >= SCREEN_W / 2) ? 1 : -1;
    }
  }

  bool isPressed = (direction != 0);
  bool justPressed = isPressed && !wasPressed;
  wasPressed = isPressed;
  return justPressed ? direction : 0;
}

// ===================== SETUP AND LOOP =====================

bool startScreen() {
  pinMode(LCD_SCLK, OUTPUT);
  pinMode(LCD_MOSI, OUTPUT);
  pinMode(LCD_DC, OUTPUT);
  digitalWrite(LCD_SCLK, LOW);
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);

  if (!gfx->begin(GFX_SKIP_OUTPUT_BEGIN)) {
    Serial.println("Not enough memory for the screen. Set Tools > PSRAM to OPI PSRAM");
    return false;
  }
  gfx->setTextWrap(false);

  // Screen check: plain RED, then "Loading..."
  wakeScreen();
  gfx->fillScreen(COLOR(0xFF0000));
  showScreen();
  delay(500);

  wakeScreen();
  gfx->fillScreen(COLOR_BG);
  drawCentered("Loading...", 230, 2, COLOR_DIM);
  showScreen();
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON, INPUT_PULLUP);
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!startScreen()) return;

  touchWorks = touch.begin(Wire, FT6X36_SLAVE_ADDRESS);
  if (!touchWorks) Serial.println("Touch not found. Use the BOOT button instead.");

  // Pictures are 115 KB, so use the big PSRAM chip if it's switched on
  imageBuffer = (uint16_t*)ps_malloc(IMAGE_BYTES);
  if (!imageBuffer) imageBuffer = (uint16_t*)malloc(IMAGE_BYTES);
  if (!imageBuffer) {
    showError("Not enough memory", "Set Tools > PSRAM to OPI PSRAM");
    return;
  }

  // "true" means 1-bit mode: this board connects only one SD data pin
  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) {
    showError("Can't read SD card", "Is it in all the way, and FAT32?");
    return;
  }

  if (!loadIndex()) {
    showError("No Pokedex files", "Card needs /pokedex/index.csv");
    return;
  }

  Serial.printf("Found %u Pokemon\n", (unsigned)dex.size());
  wakeScreen();
  gfx->fillScreen(COLOR_BG);
  showPokemon(current);
  ready = true;
}

void loop() {
  if (ready) {
    int direction = readInput();
    if (direction != 0) {
      int count = dex.size();
      current = (current + direction + count) % count;  // wraps around at both ends
      if (digitalRead(BOOT_BUTTON) == LOW) wakeScreen();
      showPokemon(current);
    }
  }

  // Say hello every 5 seconds, so the Serial Monitor always shows what's going on
  static unsigned long lastReport = 0;
  if (millis() - lastReport > 5000) {
    lastReport = millis();
    if (ready) Serial.printf("Running. On screen: %s. Touch %s\n", dex[current].name.c_str(),
                             touchWorks ? "OK" : "not found");
    else Serial.println("Stopped because of an error. Press RESET to see it.");
  }
  delay(20);
}
