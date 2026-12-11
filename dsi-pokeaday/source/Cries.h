/*
  Cries.h - the Pokemon's cries, from the "cries" and "cries_old" (Game Boy) packs on the card.

  Like the Windows version: the form's own cry if there is one, or else the Pokemon's. With Game Boy
  cries chosen in the settings, those come first, and the new one plays when there's no Game Boy one.
*/
#pragma once
#include "Hardware.h"

const int CRY_RATE = 16364;               // samples a second (build_dsi.py makes them like that)

int8_t* cry = nullptr;                    // the one playing, kept until the next one

// Plays this Pokemon's cry, in this form. Returns false if the card has none.
bool playCry(int speciesId, int formKey) {
  struct Choice { const char* kind; int key; };
  Choice choices[4];
  int count = 0;
  const int keys[2] = { formKey, speciesId };
  for (int key : keys) {
    if (key <= 0 || (count > 0 && key == formKey && key == speciesId)) continue;
    if (settings.oldCries) choices[count++] = { "cries_old", key };
    choices[count++] = { "cries", key };
  }
  for (int i = 0; i < count; i++) {
    void* buffer = nullptr;
    uint32_t size = loadFromPack(choices[i].kind, speciesId, choices[i].key, buffer, 0);
    if (!size) {
      free(buffer);
      continue;
    }
    stopSound();                          // before the old one's memory goes
    free(cry);
    cry = (int8_t*)buffer;
    playSound(cry, size, CRY_RATE, settings.volume);
    return true;
  }
  return false;
}

// The bar's speaker: the cry of the Pokemon on screen
void playCurrentCry() {
  playCry(pokemon.id, currentForm().key);
}

// When a Pokemon or form opens: its cry, if cries are on
void cryOnOpen() {
  if (settings.cries) playCurrentCry();
}
