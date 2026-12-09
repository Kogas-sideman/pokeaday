/*
  Screen.h - starts the screen and sends pictures to it.

  Pins are switched by writing straight to the ESP32's registers, because digitalWrite() is
  about 8 times slower. Only the parts of the picture that changed are sent.
*/
#pragma once

#include <Arduino.h>
#include <Wire.h>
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

const size_t SCREEN_BYTES = SCREEN_W * SCREEN_H * 2;

// Everything is drawn into this picture in memory. showScreen() sends it to the screen.
uint16_t* canvas = nullptr;
uint16_t* onScreen = nullptr;   // a copy of what the screen is showing now
bool screenKnown = false;       // false if we can't be sure what it's showing

// Sending a whole screen takes almost half a second. If this is set to a function, it gets
// called during that time, so the sketch can keep an eye on other things.
void (*whileSending)() = nullptr;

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

// Sends one rectangle of the picture. "right" and "bottom" are the last column and row in it.
void sendArea(int left, int top, int right, int bottom) {
  sendCommand(0x2A);            // which columns
  sendByte(left >> 8); sendByte(left & 0xFF); sendByte(right >> 8); sendByte(right & 0xFF);
  sendCommand(0x2B);            // which rows
  sendByte(top >> 8); sendByte(top & 0xFF); sendByte(bottom >> 8); sendByte(bottom & 0xFF);
  sendCommand(0x2C);            // pixels follow
  for (int y = top; y <= bottom; y++) {
    const uint16_t* row = canvas + y * SCREEN_W;
    for (int x = left; x <= right; x++) {
      sendByte(row[x] >> 8);
      sendByte(row[x] & 0xFF);
    }
    if (whileSending) whileSending();
  }
}

// Sends whatever is different from what's on the screen. If you know that only some rows
// changed, saying which ones saves time.
void showScreen(int firstRow = 0, int lastRow = SCREEN_H - 1) {
  if (!screenKnown) {
    firstRow = 0;
    lastRow = SCREEN_H - 1;
    sendArea(0, 0, SCREEN_W - 1, SCREEN_H - 1);
  } else {
    const int MAX_GAP = 4;      // if changes are closer together than this, send them as one
    int top = -1, bottom = 0, left = 0, right = 0;        // the rectangle we're building
    for (int y = firstRow; y <= lastRow + 1; y++) {
      if (y <= lastRow) {
        const uint16_t* now = canvas + y * SCREEN_W;
        const uint16_t* before = onScreen + y * SCREEN_W;
        if (memcmp(now, before, SCREEN_W * 2) != 0) {
          int first = 0, last = SCREEN_W - 1;
          while (now[first] == before[first]) first++;
          while (now[last] == before[last]) last--;
          if (top < 0) {
            top = y;
            left = first;
            right = last;
          }
          left = min(left, first);
          right = max(right, last);
          bottom = y;
        }
      }
      if (top >= 0 && (y > lastRow || y - bottom > MAX_GAP)) {
        sendArea(left, top, right, bottom);
        top = -1;
      }
    }
  }
  memcpy(onScreen + firstRow * SCREEN_W, canvas + firstRow * SCREEN_W, (lastRow - firstRow + 1) * SCREEN_W * 2);
  screenKnown = true;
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
  screenKnown = false;          // the reset may have wiped it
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

  canvas = (uint16_t*)ps_calloc(SCREEN_BYTES, 1);
  onScreen = (uint16_t*)ps_calloc(SCREEN_BYTES, 1);
  return canvas && onScreen;
}
