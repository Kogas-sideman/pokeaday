/*
  Power.h - the battery, the PWR button and the screen's brightness.

  The board's power chip is an AXP2101. This file never changes its charging settings.
*/
#pragma once

#include <Arduino.h>
#include <Wire.h>
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"
#include "Screen.h"

XPowersPMU power;
bool powerWorks = false;

int batteryPercent = -1;        // -1 means there's no battery
bool charging = false;
bool onUsb = true;              // if we can't tell, act as if it's plugged in

enum PowerButton { PRESS_NONE, PRESS_SHORT, PRESS_LONG };

// Brightness goes from 0 (off) to 255 (full)
void setBrightness(int level) {
  ledcWrite(LCD_BACKLIGHT, level);
}

// Reads the battery. Returns true if something worth redrawing has changed.
bool readBattery() {
  if (!powerWorks) return false;
  int oldPercent = batteryPercent;
  bool oldCharging = charging;
  onUsb = power.isVbusIn();
  charging = power.isCharging();
  batteryPercent = power.isBatteryConnect() ? constrain(power.getBatteryPercent(), 0, 100) : -1;
  return batteryPercent != oldPercent || charging != oldCharging;
}

void startPower() {
  ledcAttach(LCD_BACKLIGHT, 5000, 8);   // flickers the backlight 5000 times a second to dim it
  setBrightness(255);

  powerWorks = power.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA, I2C_SCL);
  if (!powerWorks) {
    Serial.println("Power chip not found. No battery level or auto-off.");
    return;
  }
  // The library's begin() switches off the charger's temperature check. Switch it back on:
  // it stops the battery charging if the board gets too hot.
  power.enableTSPinMeasure();

  power.setIrqLevelTime(XPOWERS_AXP2101_IRQ_TIME_2S);      // a "long" press is 2 seconds
  power.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);      // emergency off if the sketch is stuck
  power.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  power.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ | XPOWERS_AXP2101_PKEY_LONG_IRQ
                  | XPOWERS_AXP2101_PKEY_POSITIVE_IRQ);
  power.clearIrqStatus();               // forget the press that turned us on
  readBattery();
}

// Was PWR pressed since the last time we asked?
PowerButton readPowerButton() {
  if (!powerWorks) return PRESS_NONE;
  power.getIrqStatus();
  PowerButton result = PRESS_NONE;
  if (power.isPekeyLongPressIrq()) result = PRESS_LONG;
  else if (power.isPekeyShortPressIrq()) result = PRESS_SHORT;
  if (result != PRESS_NONE || power.isPekeyPositiveIrq()) power.clearIrqStatus();
  return result;
}

// If the power went off while PWR was still held down, it would come straight back on
void waitForPowerButtonRelease() {
  for (int i = 0; i < 400; i++) {       // 8 seconds at most
    power.getIrqStatus();
    if (power.isPekeyPositiveIrq()) return;
    delay(20);
  }
}
