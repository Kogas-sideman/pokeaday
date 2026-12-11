// host_hardware.cpp - Hardware.h for the tests on a PC. Nothing makes a sound; it just remembers.
#include "Hardware.h"

uint32_t fakeFrames = 0;                  // tests move time on by changing this
uint32_t lastSoundBytes = 0;
int lastSoundRate = 0;
int lastSoundVolume = 0;
const int8_t* lastSound = nullptr;

void startHardware() {}
uint32_t frameCount() { return fakeFrames; }

void playSound(const int8_t* data, uint32_t bytes, int rate, int volumePercent) {
  lastSound = data;
  lastSoundBytes = bytes;
  lastSoundRate = rate;
  lastSoundVolume = volumePercent;
}

void stopSound() {
  lastSound = nullptr;
  lastSoundBytes = 0;
}
