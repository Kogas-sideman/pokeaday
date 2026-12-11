// HardwareDS.cpp - the DSi's side of Hardware.h
#include <nds.h>
#include "Hardware.h"

static volatile uint32_t frames = 0;

static void countFrame() {
  frames++;
}

void startHardware() {
  irqSet(IRQ_VBLANK, countFrame);         // called 60 times a second, between two frames
  irqEnable(IRQ_VBLANK);
}

uint32_t frameCount() {
  return frames;
}

void playSound(const int8_t*, uint32_t, int, int) {}
void stopSound() {}
