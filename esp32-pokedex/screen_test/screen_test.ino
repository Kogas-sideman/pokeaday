/*
  Screen test for the Waveshare ESP32-S3-Touch-LCD-3.5

  Finds out why the screen is lit but blank. Uses the same Tools settings as the Pokedex.

  Part 1 talks to the screen directly, one bit at a time, with no graphics library:
         asks for its ID, then fills it RED, then GREEN.
  Part 2 uses the graphics library, like the Pokedex does:
         cycles BLUE, WHITE, BLACK with the color's name written on it.

  Results repeat in the Serial Monitor (115200) every few seconds.
*/

#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "TCA9554.h"

const int LCD_MISO = 2;
const int LCD_MOSI = 1;
const int LCD_SCLK = 5;
const int LCD_DC = 3;
const int LCD_BACKLIGHT = 6;
const int I2C_SDA = 8;
const int I2C_SCL = 7;

TCA9554 expander(0x20);
Arduino_DataBus* lcdBus = new Arduino_ESP32SPI(LCD_DC, -1, LCD_SCLK, LCD_MOSI, LCD_MISO);
Arduino_GFX* gfx = new Arduino_ST7796(lcdBus, -1, 0, true, 320, 480);

String report;   // everything we find out, printed again and again in loop()

void note(const String& line) {
  Serial.println(line);
  report += line + "\n";
}

// ===================== TALKING TO THE SCREEN BY HAND =====================

void sendByte(uint8_t value) {
  for (int bit = 7; bit >= 0; bit--) {
    digitalWrite(LCD_SCLK, LOW);
    digitalWrite(LCD_MOSI, (value >> bit) & 1);
    digitalWrite(LCD_SCLK, HIGH);      // the screen reads the bit here
  }
  digitalWrite(LCD_SCLK, LOW);
}

void sendCommand(uint8_t command) {
  digitalWrite(LCD_DC, LOW);           // LOW = this byte is a command
  sendByte(command);
  digitalWrite(LCD_DC, HIGH);          // HIGH = bytes after this are data
}

// Sends a command, then reads back 4 bytes as text like "00 00 77 96"
String readScreen(uint8_t command, int pullMode) {
  pinMode(LCD_MISO, pullMode);
  sendCommand(command);
  String text;
  for (int i = 0; i < 4; i++) {
    uint8_t value = 0;
    for (int bit = 0; bit < 8; bit++) {
      delayMicroseconds(2);
      value = (value << 1) | digitalRead(LCD_MISO);
      digitalWrite(LCD_SCLK, HIGH);
      delayMicroseconds(2);
      digitalWrite(LCD_SCLK, LOW);
    }
    char hex[4];
    snprintf(hex, sizeof(hex), "%02X ", value);
    text += hex;
  }
  return text;
}

void fillByHand(uint16_t color) {
  sendCommand(0x2A);                   // columns 0 to 319
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0x3F);
  sendCommand(0x2B);                   // rows 0 to 479
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0xDF);
  sendCommand(0x2C);                   // now send pixels
  for (long i = 0; i < 320L * 480L; i++) {
    sendByte(color >> 8);
    sendByte(color & 0xFF);
  }
}

// ===================== TEST STEPS =====================

void checkI2C() {
  String found = "I2C devices:";
  for (int address = 8; address < 120; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) found += " 0x" + String(address, HEX);
  }
  note(found + "   (0x20 = reset chip, 0x38 = touch, 0x34 = power)");
}

void resetScreen() {
  bool started = expander.begin();
  bool asOutput = expander.pinMode1(1, OUTPUT);
  expander.write1(1, HIGH);
  delay(20);
  expander.write1(1, LOW);
  delay(50);
  int low = expander.read1(1);
  expander.write1(1, HIGH);
  delay(200);
  int high = expander.read1(1);
  note("Reset chip: started=" + String(started) + " output=" + String(asOutput)
       + " low reads " + String(low) + ", high reads " + String(high) + "   (want 1 1 0 1)");
}

void testByHand() {
  pinMode(LCD_SCLK, OUTPUT);
  pinMode(LCD_MOSI, OUTPUT);
  pinMode(LCD_DC, OUTPUT);
  digitalWrite(LCD_SCLK, LOW);

  note("Screen ID (pull-up):   " + readScreen(0xD3, INPUT_PULLUP) + "  (want 77 96 in here)");
  note("Screen ID (pull-down): " + readScreen(0xD3, INPUT_PULLDOWN) + "  (should match the line above)");

  sendCommand(0x11);                   // wake up
  delay(150);
  sendCommand(0x3A); sendByte(0x55);   // 16-bit color
  sendCommand(0x36); sendByte(0x48);   // portrait
  sendCommand(0x21);                   // this panel needs inverted colors
  sendCommand(0x29);                   // display on
  delay(50);
  note("Screen status after waking: " + readScreen(0x0A, INPUT_PULLDOWN));

  note("Part 1: RED now");
  fillByHand(0xF800);
  delay(3000);
  note("Part 1: GREEN now");
  fillByHand(0x07E0);
  delay(3000);
}

// ===================== SETUP AND LOOP =====================

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);

  Wire.begin(I2C_SDA, I2C_SCL);
  checkI2C();
  resetScreen();
  testByHand();

  resetScreen();
  note("Part 2: library begin() returned " + String(gfx->begin()));
}

void showColor(const char* name, uint16_t background, uint16_t textColor) {
  gfx->fillScreen(background);
  gfx->setTextSize(5);
  gfx->setTextColor(textColor);
  gfx->setCursor(40, 200);
  gfx->print(name);
  delay(2000);
}

void loop() {
  showColor("BLUE", 0x001F, 0xFFFF);
  showColor("WHITE", 0xFFFF, 0x0000);
  showColor("BLACK", 0x0000, 0xFFFF);
  Serial.println("\n===== RESULTS =====");
  Serial.print(report);
}
