// HardwareDS.cpp - the DSi's side of Hardware.h
#include <nds.h>
#include "Hardware.h"

static volatile uint32_t frames = 0;
static int channel = -1;                  // the sound playing, or -1

static void countFrame() {
  frames++;
}

void startHardware() {
  irqSet(IRQ_VBLANK, countFrame);         // called 60 times a second, between two frames
  irqEnable(IRQ_VBLANK);
  soundEnable();
}

uint32_t frameCount() {
  return frames;
}

void playSound(const int8_t* data, uint32_t bytes, int rate, int volumePercent) {
  stopSound();
  DC_FlushRange(data, bytes);             // the sound chip reads memory, not what's still in the cache
  int volume = volumePercent * 127 / 100;
  channel = soundPlaySample(data, SoundFormat_8Bit, bytes, rate, volume, 64, false, 0);
}

void stopSound() {
  if (channel >= 0) soundKill(channel);
  channel = -1;
}
