/*
  App.h - what happens when you tap or press something, and when a new day starts.

  Nothing here talks to the DSi itself (main.cpp does that), so it can also be tested on a PC.
*/
#pragma once

#include "Pages.h"

// Set these when something changes, and main.cpp redraws that screen
bool topChanged = true, bottomChanged = true;

// The buttons we use. main.cpp turns the DSi's own button numbers into these.
enum Button {
  PRESS_LEFT, PRESS_RIGHT, PRESS_UP, PRESS_DOWN,    // the + pad
  PRESS_L, PRESS_R,                                 // the shoulder buttons
  PRESS_A, PRESS_B, PRESS_X, PRESS_Y, PRESS_START, PRESS_SELECT
};

// ===================== ACTIONS =====================

// Loads the current form's picture in the chosen style
void loadCurrentPicture() {
  const ArtStyle& s = STYLES[style];
  loadPicture(picture, shiny ? s.shinyFolder : s.folder, pokemon.id, currentForm().key);
  topChanged = true;
  bottomChanged = true;                   // the buttons and the size chart change too
}

void goToPokemon(int position) {
  current = (position % dex.count + dex.count) % dex.count;       // wraps around at both ends
  formIndex = subPage = 0;
  if (!loadPokemon(dex[current].id, pokemon)) pokemon.name = dex[current].name;      // at least show the name
  if (page == PAGE_LIST && (current < listTop || current >= listTop + listPageSize())) setListTop(current);
  loadCurrentPicture();
}

// From the list: go there and show its entry
void openPokemon(int position) {
  page = PAGE_DEX;
  goToPokemon(position);
}

void goToToday(bool isShiny) {
  int position = findInDex(todaysId);
  if (position < 0) position = 0;         // not on the card
  else markSeen(todaysId);
  shiny = isShiny;
  openPokemon(position);
}

void goToRandom() {
  openPokemon(rand() % dex.count);
}

void openPage(int newPage) {
  page = (newPage + PAGE_COUNT) % PAGE_COUNT;
  subPage = 0;
  if (page == PAGE_LIST) setListTop(current - (trackerOpen ? current % TRACKER_COLUMNS : 1));
  bottomChanged = true;
}

void openMoreView(int view) {
  moreView = view;
  subPage = 0;
  bottomChanged = true;
}

void chooseForm(int index) {
  formIndex = index;
  loadCurrentPicture();
}

void chooseStyle(int newStyle) {
  style = newStyle % STYLE_COUNT;
  loadCurrentPicture();
}

void toggleShiny() {
  shiny = !shiny;
  loadCurrentPicture();
}

void toggleTracker() {
  trackerOpen = !trackerOpen;
  setListTop(listTop);                    // the tracker shows more at once, so it may have to move up
  bottomChanged = true;
}

// Goes to the next or previous screenful, around in a circle. The list stops at the ends instead.
void turnPage(int direction) {
  if (page == PAGE_LIST) {
    setListTop(listTop + direction * listPageSize());
  } else {
    int count = subPageCount();
    if (count < 2) return;
    subPage = (subPage + direction + count) % count;
  }
  bottomChanged = true;
}

// ===================== THE CLOCK =====================

// Call this about once a second with the current time
void updateClock(const Day& day, int hour, int minute, int second) {
  static int lastDay = 0;
  int left = 24 * 3600 - (hour * 3600 + minute * 60 + second);
  if (left != secondsLeft) {
    secondsLeft = left;
    canvas = topCanvas;
    drawHeader();                         // only the header, so it's quick
  }
  if (day.day == lastDay) return;
  bool wasOnToday = (lastDay == 0 || pokemon.id == todaysId);
  lastDay = day.day;
  todaysId = pokemonOfTheDay(day);
  if (wasOnToday) goToToday(isShinyDay(day));       // a new day: show the new one
  else topChanged = bottomChanged = true;
}

// ===================== TAPS =====================

void tapOnList(int x, int y, bool shinyDay) {
  if (y >= PAGER_Y - 2) {
    if (LIST_PREVIOUS.contains(x, y)) turnPage(-1);
    else if (LIST_NEXT.contains(x, y)) turnPage(1);
    else if (LIST_TODAY.contains(x, y)) goToToday(shinyDay);
    else if (LIST_RANDOM.contains(x, y)) goToRandom();
    else if (LIST_TRACKER.contains(x, y)) toggleTracker();
  } else if (y < LIST_Y) {                // generations
    for (int g = 0; g < GEN_COUNT; g++) {
      if (!genBox(g).contains(x, y)) continue;
      int position = 0;
      while (position < dex.count && dex[position].id < GEN_STARTS[g]) position++;
      setListTop(position);
      bottomChanged = true;
    }
  } else {
    int position = trackerOpen ? listTop + (y - LIST_Y) / TRACKER_CELL * TRACKER_COLUMNS + x / TRACKER_CELL
                               : listTop + (y - LIST_Y) / LIST_ROW_H;
    if (position < dex.count) openPokemon(position);
  }
}

void tapOnEvo(int x, int y) {
  for (int slot = 0; slot < EVOS_PER_PAGE; slot++) {
    int i = subPage * EVOS_PER_PAGE + slot;
    if (i >= pokemon.evolutions.count || !evoBox(slot).contains(x, y)) continue;
    int position = findInDex(pokemon.evolutions[i].id);
    if (position >= 0 && position != current) goToPokemon(position);
    return;
  }
}

void tapOnForms(int x, int y) {
  for (int slot = 0; slot < FORMS_PER_PAGE; slot++) {
    int i = subPage * FORMS_PER_PAGE + slot;
    if (i < pokemon.forms.count && formBox(slot).contains(x, y)) {
      if (pokemon.forms.count > 1) chooseForm(i);
      return;
    }
  }
}

void handleTap(int x, int y, bool shinyDay) {
  if (y >= TABS_Y) {
    int tapped = limit(x * PAGE_COUNT / SCREEN_W, 0, PAGE_COUNT - 1);
    if (tapped != page) openPage(tapped);
  } else if (y <= BAR_H) {
    if (BAR_PREVIOUS.contains(x, y)) goToPokemon(current - 1);
    else if (BAR_NEXT.contains(x, y)) goToPokemon(current + 1);
    else if (BAR_SHINY.contains(x, y)) toggleShiny();
    for (int i = 0; i < STYLE_COUNT; i++) if (styleBox(i).contains(x, y)) chooseStyle(i);
  } else if (page == PAGE_LIST) {
    tapOnList(x, y, shinyDay);
  } else if (page == PAGE_MORE && y < PAGE_Y + SUBTABS_H) {
    openMoreView(limit(x * MORE_COUNT / SCREEN_W, 0, MORE_COUNT - 1));
  } else if (subPageCount() > 1 && y >= PAGER_Y - 2) {
    turnPage(x < SCREEN_W / 2 ? -1 : 1);
  } else if (page == PAGE_DEX) {
    turnPage(x < SCREEN_W / 2 ? -1 : 1);              // anywhere on the entry works
  } else if (page == PAGE_EVO) {
    tapOnEvo(x, y);
  } else if (page == PAGE_FORMS) {
    tapOnForms(x, y);
  }
}

// ===================== BUTTONS =====================

void handleButton(Button button, bool shinyDay) {
  switch (button) {
    case PRESS_LEFT:   goToPokemon(current - 1); break;
    case PRESS_RIGHT:  goToPokemon(current + 1); break;
    case PRESS_UP:     turnPage(-1); break;
    case PRESS_DOWN:   turnPage(1); break;
    case PRESS_L:      openPage(page - 1); break;
    case PRESS_R:      openPage(page + 1); break;
    case PRESS_A:      if (page == PAGE_MORE) openMoreView((moreView + 1) % MORE_COUNT); else turnPage(1); break;
    case PRESS_B:      if (page != PAGE_DEX) openPage(PAGE_DEX); break;
    case PRESS_X:      toggleShiny(); break;
    case PRESS_Y:      chooseStyle(style + 1); break;
    case PRESS_START:  goToToday(shinyDay); break;
    case PRESS_SELECT: goToRandom(); break;
  }
}
