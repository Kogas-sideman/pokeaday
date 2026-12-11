/*
  Hardware.h - the few things the app needs from the console itself.

  On the DSi they're in HardwareDS.cpp. Everything else in source/ is plain C++, so it also runs on a
  PC (that's how the tests in tests/ work) and could run on a 3DS later with its own version of these.
*/
#pragma once
#include <stdint.h>

void startHardware();                     // once, at the start
uint32_t frameCount();                    // goes up by 60 every second

// Plays a sound: signed 8-bit samples, "rate" samples a second, volume 0 to 100.
// The sound has to stay in memory until it's finished or stopped.
void playSound(const int8_t* data, uint32_t bytes, int rate, int volumePercent);
void stopSound();
