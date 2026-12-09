/*
  Pokedex, sketch 3: the Poke-A-Day look, forms, sizes, trainers and the anime
  Board: Waveshare ESP32-S3-Touch-LCD-3.5

  Tap the name at the top for a list of every Pokemon. < and > go to the previous or next one.

  Tabs at the bottom:
    ART ....... the picture. Tap its left or right half for the previous or next Pokemon.
                The small tabs switch between official art, moving pixel sprite, 3D-style and shiny.
    DEX ....... Pokedex entries. Tap the lower panel's left or right half to change game
    STATS ..... base stats, height, weight and abilities
    EVO ....... evolutions. Tap one to jump to it
    FORMS ..... Megas, regional forms and so on. Tap one to switch the whole Pokedex to it
    MORE ...... how big it is, notable trainers, and when it was first in the anime

  The BOOT button also goes to the next Pokemon, and wakes the screen if it goes blank.

  PWR button:
    Press briefly ....... turns the screen off or on
    Hold 2 seconds ...... turns everything off (let go when it says Goodbye)
  Left alone, the screen dims after 1 minute. After 5 it turns itself off, or only the screen
  if it's plugged in. It remembers which Pokemon you were looking at.

  Arduino IDE > Tools:
    Board ................ ESP32S3 Dev Module
    USB CDC On Boot ...... Enabled
    Flash Size ........... 16MB
    Partition Scheme ..... 16M Flash (3MB APP/9.9MB FATFS)
    PSRAM ................ OPI PSRAM

  The other tabs in the Arduino IDE:
    Pages.h .... what every page looks like
    Draw.h ..... boxes, circles, text and pictures
    Assets.h ... the letters and icons (made by make_assets.py)
    DexData.h .. reads Pokemon from the SD card
    Screen.h ... starts the screen and sends pictures to it
    Power.h .... battery, PWR button and brightness
*/

#include "Screen.h"
#include "Draw.h"
#include "DexData.h"
#include "Power.h"
#include "Pages.h"
#include <Preferences.h>
#include "TouchDrvFT6X36.hpp"

// ===================== SETTINGS =====================

const int SD_CLK = 11;
const int SD_CMD = 10;
const int SD_D0 = 9;
const int BOOT_BUTTON = 0;          // reads LOW while pressed

const unsigned long DIM_AFTER = 60 * 1000UL;        // 1 minute, in milliseconds
const unsigned long OFF_AFTER = 5 * 60 * 1000UL;    // 5 minutes
const int BRIGHT = 255, DIM = 40;                   // brightness, 0 to 255

const int IMAGE_SIZE = 240;         // both set by build_dex.py
const int MINI_SIZE = 72;

// ===================== GLOBALS =====================
// What's on the screen is in Pages.h

TouchDrvFT6X36 touch;

bool ready = false;                 // true once setup() has finished without an error
bool touchWorks = false;
bool fingerDown = false;
bool buttonDown = false;
bool tapWaiting = false;            // there was a tap that hasn't been handled yet...
int tapX = 0, tapY = 0;             // ...here

unsigned long lastActivity = 0;     // when something was last pressed
int brightness = BRIGHT;            // BRIGHT, DIM or 0 (off)
bool lockedByButton = false;        // PWR turned the screen off, so only PWR turns it on
Preferences saved;                  // small memory that survives being switched off

// ===================== ACTIONS =====================

// Loads the current form's picture in the chosen style. If it moves, "picture" is how it starts.
void loadCurrentPicture() {
  const char* folder = shiny ? STYLES[style].shinyAnimation : STYLES[style].animation;
  animation.close();
  if (folder && animation.open(folder, currentForm().key)) {
    copyToPicture(animation, picture);
    return;
  }
  animation.ok = false;
  loadPicture(picture, shiny ? STYLES[style].shinyFolder : STYLES[style].folder, currentForm().key);
}

void goToPokemon(int position) {
  int count = dex.size();
  current = (position % count + count) % count;       // wraps around at both ends
  formIndex = entryIndex = formsPage = animePage = 0;
  listOpen = false;
  if (!loadPokemon(dex[current].id, pokemon)) {
    pokemon = Pokemon();                    // show at least the name
    pokemon.id = dex[current].id;
    pokemon.name = dex[current].name;
  }
  loadCurrentPicture();
  drawPage();
}

void chooseForm(int index) {
  formIndex = index;
  page = PAGE_ART;                          // show it off
  loadCurrentPicture();
  drawPage();
}

// Goes to the next or previous of "count" things, around in a circle
void turn(int& value, int direction, int count) {
  if (count < 2) return;
  value = (value + direction + count) % count;
  drawPage();
}

void openList() {
  listOpen = true;
  setListTop(current - LIST_ROWS / 2);
  drawPage();
}

// ===================== TAPS =====================

void tapOnList(int x, int y) {
  if (y >= TABS_Y - 2) {                    // buttons at the bottom
    if (x < 82) setListTop(listTop - LIST_ROWS);
    else if (x < 160) return goToPokemon(random(dex.size()));
    else if (x < 238) listOpen = false;
    else setListTop(listTop + LIST_ROWS);
  } else if (y >= LIST_Y) {
    int position = listTop + (y - LIST_Y) / LIST_ROW_H;
    if (position < (int)dex.size()) return goToPokemon(position);
  } else if (y >= HEADER_H) {               // generations
    int target = GEN_STARTS[constrain((x - 41) / 31, 0, GEN_COUNT - 1)];
    int position = 0;
    while (position < (int)dex.size() && dex[position].id < target) position++;
    setListTop(position);
  } else {
    listOpen = false;
  }
  drawPage();
}

void tapOnArt(int x, int y, int direction) {
  if (y >= PAGE_Y + SUBTABS_H + 4) {        // the picture
    goToPokemon(current + direction);
    return;
  }
  if (x >= 220) shiny = !shiny;
  else style = constrain(x * STYLE_COUNT / 220, 0, STYLE_COUNT - 1);
  loadCurrentPicture();
  drawPage();
}

void tapOnEvo(int x, int y) {
  for (int i = 0; i < (int)pokemon.evolutions.size(); i++) {
    if (!evoBox(i).contains(x, y)) continue;
    int position = findInDex(pokemon.evolutions[i].id);
    if (position >= 0 && position != current) goToPokemon(position);
    return;
  }
}

void tapOnForms(int x, int y, int direction) {
  if (formsPageCount() > 1 && y >= TABS_Y - 36) {
    turn(formsPage, direction, formsPageCount());
    return;
  }
  for (int slot = 0; slot < FORMS_PER_PAGE; slot++) {
    int i = formsPage * FORMS_PER_PAGE + slot;
    if (i < (int)pokemon.forms.size() && formBox(slot).contains(x, y)) {
      if (pokemon.forms.size() > 1) chooseForm(i);
      return;
    }
  }
}

void tapOnMore(int x, int y, int direction) {
  if (y < PAGE_Y + SUBTABS_H + 4) {
    moreView = constrain(x * MORE_COUNT / SCREEN_W, 0, MORE_COUNT - 1);
    drawPage();
  } else if (moreView == MORE_ANIME) {
    turn(animePage, direction, (int)animePages().size() - 1);
  }
}

void handleTap(int x, int y) {
  if (listOpen) return tapOnList(x, y);

  int direction = (x < SCREEN_W / 2) ? -1 : 1;
  if (y >= TABS_Y) {
    int tapped = constrain(x * PAGE_COUNT / SCREEN_W, 0, PAGE_COUNT - 1);
    if (tapped != page) {
      page = tapped;
      drawPage();
    }
  } else if (y < PAGE_Y) {                  // < name >
    if (x >= 56 && x < SCREEN_W - 56) openList();
    else if (y >= HEADER_H - 8) goToPokemon(current + direction);
  } else if (page == PAGE_ART) {
    tapOnArt(x, y, direction);
  } else if (page == PAGE_DEX && y >= ENTRY_Y) {
    turn(entryIndex, direction, pokemon.entries.size());
  } else if (page == PAGE_EVO) {
    tapOnEvo(x, y);
  } else if (page == PAGE_FORMS) {
    tapOnForms(x, y, direction);
  } else if (page == PAGE_MORE) {
    tapOnMore(x, y, direction);
  }
}

// ===================== SLEEPING AND TURNING OFF =====================

void changeBrightness(int level) {
  brightness = level;
  setBrightness(level);
}

void wakeUp() {
  lastActivity = millis();
  lockedByButton = false;
  if (brightness != BRIGHT) changeBrightness(BRIGHT);
}

// Remembers where you were. Only writes what has changed, so the memory doesn't wear out.
void savePlace() {
  if (saved.getInt("id", 0) != dex[current].id) saved.putInt("id", dex[current].id);
  if (saved.getInt("style", 0) != style) saved.putInt("style", style);
  if (saved.getBool("shiny", false) != shiny) saved.putBool("shiny", shiny);
}

void loadPlace() {
  style = constrain(saved.getInt("style", 0), 0, STYLE_COUNT - 1);
  shiny = saved.getBool("shiny", false);
  current = max(0, findInDex(saved.getInt("id", 0)));     // the first one if it isn't on the card
}

void turnOff(bool buttonHeld) {
  savePlace();
  changeBrightness(BRIGHT);
  showMessage("GOODBYE!", "Press PWR to turn back on");
  if (buttonHeld) waitForPowerButtonRelease();
  else delay(1500);
  setBrightness(0);
  power.shutdown();

  // Still here? Then the power didn't go off, so just keep the screen dark.
  delay(1500);
  Serial.println("Couldn't turn off. Screen off instead.");
  power.clearIrqStatus();
  drawPage();
  changeBrightness(0);
  lockedByButton = true;
  lastActivity = millis();
}

void checkPower() {
  PowerButton press = readPowerButton();
  if (press == PRESS_LONG) {
    turnOff(true);
    return;
  }
  if (press == PRESS_SHORT) {
    if (brightness == 0) {
      wakeUp();
    } else {
      savePlace();
      changeBrightness(0);
      lockedByButton = true;
      lastActivity = millis();
    }
  }

  // Check the battery every 10 seconds, and redraw only the header if it changed
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000) {
    lastCheck = millis();
    if (readBattery()) {
      drawHeader();
      showScreen();
    }
  }

  unsigned long idle = millis() - lastActivity;
  if (idle > OFF_AFTER && !onUsb) {
    turnOff(false);
  } else if (idle > OFF_AFTER && brightness != 0) {
    changeBrightness(0);
  } else if (idle > DIM_AFTER && brightness == BRIGHT) {
    savePlace();
    changeBrightness(DIM);
  }
}

// ===================== INPUT =====================

// Notices taps and remembers the last one until checkInput() handles it. This also runs while
// a picture is being sent, so quick taps aren't missed.
// A tap counts once, when it starts, so holding your finger down won't repeat it.
void watchFinger() {
  static unsigned long lastLook = 0;
  if (!touchWorks || millis() - lastLook < 15) return;
  lastLook = millis();
  int16_t x[2], y[2];                       // room for two fingers
  bool down = touch.getPoint(x, y, 2) > 0;
  if (down && !fingerDown) {
    tapWaiting = true;
    tapX = SCREEN_FLIPPED ? SCREEN_W - 1 - x[0] : x[0];
    tapY = SCREEN_FLIPPED ? SCREEN_H - 1 - y[0] : y[0];
  }
  fingerDown = down;
}

void checkInput() {
  watchFinger();
  bool held = (digitalRead(BOOT_BUTTON) == LOW);
  bool button = held && !buttonDown;
  buttonDown = held;
  bool tapped = tapWaiting;
  tapWaiting = false;
  if (!button && !tapped) return;

  // If the screen was dim or off, the first press only wakes it up
  if (lockedByButton && !button) return;
  bool wasAsleep = (brightness != BRIGHT);
  wakeUp();
  if (wasAsleep && !button) return;

  if (button) {
    wakeScreen();
    goToPokemon(current + 1);
  } else {
    handleTap(tapX, tapY);
  }
}

bool isAnimating() {
  return animation.ok && page == PAGE_ART && !listOpen && brightness > 0;
}

// ===================== SETUP AND LOOP =====================

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON, INPUT_PULLUP);

  backdrop = (uint16_t*)ps_malloc(IMAGE_SIZE * IMAGE_SIZE * 2);
  if (!startScreen() || !picture.makeRoom(IMAGE_SIZE) || !mini.makeRoom(MINI_SIZE)
      || !animation.makeRoom(IMAGE_SIZE) || !backdrop) {
    Serial.println("Not enough memory. Set Tools > PSRAM to OPI PSRAM");
    return;
  }

  startPower();

  // This panel sometimes needs waking more than once
  wakeScreen();
  showMessage(TITLE, "Loading...");
  wakeScreen();
  showScreen();

  touchWorks = touch.begin(Wire, FT6X36_SLAVE_ADDRESS);
  if (!touchWorks) Serial.println("Touch not found. Use the BOOT button instead.");

  // "true" means 1-bit mode: this board connects only one SD data pin
  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) {
    showMessage("NO SD CARD", "Check the card, then press RESET");
    return;
  }
  if (!loadIndex(dex)) {
    showMessage("NO POKEDEX FILES", "The card needs the pokedex folder");
    return;
  }
  Serial.printf("Found %u Pokemon\n", (unsigned)dex.size());
  loadPokemon(dex[0].id, pokemon);
  if (pokemon.version != CARD_VERSION) {
    showMessage("OLD CARD FILES", "Copy the new pokedex folder over");
    return;
  }

  wakeScreen();
  saved.begin("pokedex");
  loadPlace();
  goToPokemon(current);
  lastActivity = millis();
  whileSending = watchFinger;
  ready = true;
}

void loop() {
  if (ready) {
    checkInput();
    checkPower();
    if (isAnimating() && animation.advance(millis())) drawAnimation();
  }

  // Report every 5 seconds, so the Serial Monitor always shows what's going on
  static unsigned long lastReport = 0;
  if (millis() - lastReport > 5000) {
    lastReport = millis();
    if (ready) Serial.printf("Running. %s, %s page. Touch %s. Battery %d%%%s%s\n", dex[current].name.c_str(),
                             PAGE_NAMES[page], touchWorks ? "OK" : "not found", batteryPercent,
                             charging ? ", charging" : "", onUsb ? ", USB" : "");
    else Serial.println("Stopped because of an error. Press RESET to see it.");
  }
  delay(ready && isAnimating() ? 4 : 20);
}
