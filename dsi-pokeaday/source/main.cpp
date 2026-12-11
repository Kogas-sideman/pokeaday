/*
  Poke-A-Day for the Nintendo DSi (and a 3DS, in its DSi mode)

  A new Pokemon every day, plus everything the Windows version knows about every Pokemon.
  The card needs the "pokeaday" folder that build_dsi.py makes.

  Touch:
    Bar at the top ........ previous, settings, shiny, cry, list, next
    Tabs at the bottom .... DEX, STATS, EVO, FORMS, ANATOMY, MORE (trainers, anime)
    LIVES IN (on DEX) ..... opens a habitat: everyone who lives in that biome

  Buttons:
    Left, Right ... previous or next Pokemon       X ........ shiny
    Up, Down ...... previous or next screenful     Y ........ picture style
    L, R .......... previous or next tab           A ........ next screenful, or next MORE tab
    START ......... today's Pokemon                B ........ back to DEX
    SELECT ........ a random one                   L + R + START ... quit
  In a habitat: the + pad moves, A opens, L and R change biome, B closes.

  The other files:
    App.h ....... what happens when you tap or press something
    Pages.h ..... what every page looks like (with AnatomyPage.h, HabitatPage.h, SettingsPage.h)
    DexData.h ... reads Pokemon from the SD card, picks today's
    Draw.h ...... boxes, circles, text and pictures
    Assets.h .... the letters and icons (made by make_assets_dsi.py)
    Hardware.h .. time and sound; HardwareDS.cpp is the DSi's side, the only other file using the DSi
*/

#include <nds.h>
#include <fat.h>
#include <stdlib.h>
#include <time.h>

#include "App.h"
#include "Hardware.h"

uint16_t* topScreen;                      // the real screens' memory
uint16_t* bottomScreen;

// ===================== SCREENS =====================

void startScreens() {
  // Both screens show one big picture with 16 bits per pixel
  videoSetMode(MODE_5_2D);
  videoSetModeSub(MODE_5_2D);
  vramSetBankA(VRAM_A_MAIN_BG);
  vramSetBankC(VRAM_C_SUB_BG);
  topScreen = bgGetGfxPtr(bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
  bottomScreen = bgGetGfxPtr(bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
  lcdMainOnTop();
}

// Copies the first "rows" rows of a canvas to the real screen
// Copies "rows" rows, starting at "first", from a canvas to the real screen
void show(const uint16_t* from, uint16_t* screen, int rows = SCREEN_H, int first = 0) {
  uint32_t bytes = rows * SCREEN_W * 2;
  from += first * SCREEN_W;
  DC_FlushRange(from, bytes);             // make sure what we drew is really in memory, not just in the cache
  dmaCopy(from, screen + first * SCREEN_W, bytes);
}

void showBoth() {
  swiWaitForVBlank();                     // between two frames, so you don't see it change
  show(topCanvas, topScreen);
  show(bottomCanvas, bottomScreen);
}

// Shows a message and waits for START
void stopWith(const char* title, const char* line1, const char* line2) {
  drawMessage(title, line1, line2);
  showBoth();
  while (true) {
    swiWaitForVBlank();
    scanKeys();
    if (keysDown() & KEY_START) break;
  }
  exit(0);
}

// ===================== TIME =====================

Day today;

void readClock() {
  time_t now = time(NULL);
  const tm* t = localtime(&now);
  today = { t->tm_year + 1900, t->tm_mon + 1, t->tm_mday };
  updateClock(today, t->tm_hour, t->tm_min, t->tm_sec);
}

// ===================== INPUT =====================

void checkInput() {
  static const struct { uint32_t key; Button button; } BUTTONS[] = {
    { KEY_LEFT, PRESS_LEFT }, { KEY_RIGHT, PRESS_RIGHT }, { KEY_UP, PRESS_UP }, { KEY_DOWN, PRESS_DOWN },
    { KEY_L, PRESS_L }, { KEY_R, PRESS_R }, { KEY_A, PRESS_A }, { KEY_B, PRESS_B },
    { KEY_X, PRESS_X }, { KEY_Y, PRESS_Y }, { KEY_START, PRESS_START }, { KEY_SELECT, PRESS_SELECT },
  };
  const uint32_t QUIT = KEY_L | KEY_R | KEY_START;

  scanKeys();
  if ((keysHeld() & QUIT) == QUIT) exit(0);

  // Holding the + pad repeats. The other buttons count once.
  uint32_t pressed = keysDown() | (keysDownRepeat() & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN));
  bool shinyDay = isShinyDay(today);
  if (pressed & KEY_TOUCH) {
    touchPosition touch;
    touchRead(&touch);
    handleTap(touch.px, touch.py, shinyDay);
    return;
  }
  for (const auto& b : BUTTONS) {
    if (pressed & b.key) {
      handleButton(b.button, shinyDay);
      return;                             // one at a time
    }
  }
}

// ===================== START =====================

int main() {
  startScreens();
  startHardware();
  if (isDSiMode()) setCpuClock(true);     // the DSi's processor can go twice as fast as a DS's
  drawMessage("POKE-A-DAY", "Loading...");
  showBoth();

  if (!fatInitDefault()) stopWith("NO SD CARD", "Can't read the SD card.", "Press START to quit");
  if (!loadIndex()) stopWith("NO POKEDEX FILES", "The card needs the pokeaday folder", "Press START to quit");
  loadSeen();
  loadSettings();
  loadHabitats();                         // an old card has none, and that's fine
  srand(time(NULL));
  keysSetRepeat(25, 8);                   // hold for 25 frames, then repeat every 8

  while (true) {
    int lastSeconds = secondsLeft;
    readClock();                          // the first time, this also opens today's Pokemon
    checkInput();
    animationTick();

    if (topChanged) drawTopScreen();
    else if (artChanged) drawArt();       // a moving sprite's next picture: only the picture area
    if (bottomChanged) drawBottomScreen();
    swiWaitForVBlank();
    if (topChanged) {
      show(topCanvas, topScreen);
    } else {
      if (artChanged) show(topCanvas, topScreen, ART_H, ART_Y);
      if (secondsLeft != lastSeconds) show(topCanvas, topScreen, HEADER_H);
    }
    if (bottomChanged) show(bottomCanvas, bottomScreen);
    topChanged = bottomChanged = artChanged = false;
  }
}
