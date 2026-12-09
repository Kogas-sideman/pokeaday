/*
  Screen.h - starts the screen and sends pictures to it.

  Version 1 used digitalWrite(), which is safe but slow (about 4 seconds per picture).
  This does exactly the same thing by writing straight to the ESP32's pin registers,
  which is many times faster.
*/
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "soc/soc.h"
#include "soc/gpio_reg.h"

// Pins, from Waveshare's examples
const int LCD_MOSI = 1;
const int LCD_DC = 3;
const int LCD_SCLK = 5;
const int LCD_BACKLIGHT = 6;
const int I2C_SDA = 8;          // shared by the touch chip and the reset chip
const int I2C_SCL = 7;
const int RESET_CHIP = 0x20;    // I2C address of the TCA9554; its pin 1 resets the screen

// Which way up is the picture? Touch turns around with it.
//   true  = USB-C at the top (how it sits in the case)
//   false = USB-C at the bottom
const bool SCREEN_FLIPPED = true;

const int SCREEN_W = 320;
const int SCREEN_H = 480;

// Everything is drawn into this picture in memory. showScreen() sends it to the screen.
Arduino_Canvas* gfx = new Arduino_Canvas(SCREEN_W, SCREEN_H, nullptr);

// One register controls many pins at once. Each pin is one bit in it.
const uint32_t MOSI_BIT = 1UL << LCD_MOSI;
const uint32_t SCLK_BIT = 1UL << LCD_SCLK;

inline void pinsHigh(uint32_t bits) { REG_WRITE(GPIO_OUT_W1TS_REG, bits); }
inline void pinsLow(uint32_t bits) { REG_WRITE(GPIO_OUT_W1TC_REG, bits); }

inline void sendByte(uint8_t value) {
  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    if (value & mask) pinsHigh(MOSI_BIT);
    else pinsLow(MOSI_BIT);
    pinsHigh(SCLK_BIT);         // the screen reads the bit here
    pinsLow(SCLK_BIT);
  }
}

void sendCommand(uint8_t command) {
  digitalWrite(LCD_DC, LOW);    // LOW = this byte is a command
  sendByte(command);
  digitalWrite(LCD_DC, HIGH);   // HIGH = the bytes after it are data
}

// Sends some rows of the picture in memory to the screen, from firstRow up to (not including) endRow
void showRows(int firstRow, int endRow) {
  int lastRow = endRow - 1;
  const uint16_t* pixels = gfx->getFramebuffer();
  sendCommand(0x2A);            // columns 0 to 319
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0x3F);
  sendCommand(0x2B);            // which rows
  sendByte(firstRow >> 8); sendByte(firstRow & 0xFF); sendByte(lastRow >> 8); sendByte(lastRow & 0xFF);
  sendCommand(0x2C);            // pixels follow
  for (int i = SCREEN_W * firstRow; i < SCREEN_W * endRow; i++) {
    sendByte(pixels[i] >> 8);
    sendByte(pixels[i] & 0xFF);
  }
}

// Sends the whole picture
void showScreen() {
  showRows(0, SCREEN_H);
}

void writeResetChip(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(RESET_CHIP);
  Wire.write(reg);
  Wire.write(value);
  if (Wire.endTransmission() != 0) Serial.println("Reset chip didn't answer");
}

// Resets the screen and starts it from scratch. This panel doesn't always wake up on the
// first try, so the sketch calls this more than once.
void wakeScreen() {
  writeResetChip(1, 0xFF);      // outputs high
  writeResetChip(3, 0xFD);      // only pin 1 is an output
  delay(20);
  writeResetChip(1, 0xFD);      // pin 1 low: hold in reset
  delay(50);
  writeResetChip(1, 0xFF);      // pin 1 high: run
  delay(150);

  sendCommand(0x01);            // software reset
  delay(150);
  sendCommand(0x11);            // wake up
  delay(150);
  sendCommand(0x3A); sendByte(0x55);   // 16-bit color
  sendCommand(0x36); sendByte(SCREEN_FLIPPED ? 0x88 : 0x48);   // which way up
  sendCommand(0x21);            // this panel uses inverted colors
  sendCommand(0x29);            // display on
  delay(50);
}

// Sets up the pins and the picture in memory. Returns false if there's no room for it.
bool startScreen() {
  Wire.begin(I2C_SDA, I2C_SCL);
  pinMode(LCD_SCLK, OUTPUT);
  pinMode(LCD_MOSI, OUTPUT);
  pinMode(LCD_DC, OUTPUT);
  digitalWrite(LCD_SCLK, LOW);
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);

  if (!gfx->begin(GFX_SKIP_OUTPUT_BEGIN)) return false;
  gfx->setTextWrap(false);
  return true;
}
