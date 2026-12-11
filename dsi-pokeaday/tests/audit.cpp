/*
  audit.cpp - checks that no text runs off the screen, for every Pokemon and form on the card.

    make -C tests audit          (it makes a text-only card of all of them first)

  It measures the lines the pages draw against the room they have, and lists anything too wide.
*/
#include "App.h"

static int problems = 0;

static void tooWide(const char* what, int id, const char* text, int width, int room) {
  printf("#%d %s: \"%s\" is %d pixels, room for %d\n", id, what, text, width, room);
  problems++;
}

static void check(const char* what, int id, const char* text, const Font& font, int room) {
  int width = textWidth(text, font);
  if (width > room) tooWide(what, id, text, width, room);
}

int main(int argc, char** argv) {
  FOLDER = argc > 1 ? argv[1] : "fulldata/pokeaday";
  if (!loadIndex()) {
    printf("No index.csv in %s\n", FOLDER);
    return 1;
  }
  int forms = 0;
  loadHabitats();
  for (int i = 0; i < dex.count; i++) {
    int id = dex[i].id;
    if (!loadPokemon(id, pokemon)) {
      printf("#%d can't be read\n", id);
      problems++;
      continue;
    }
    for (int f = 0; f < pokemon.forms.count; f++, forms++) {
      const Form& form = pokemon.forms[f];
      // ANATOMY: the facts start at x 84 and the boxes end 10 from the edge
      Fact facts[6];
      anatomyLines(pokemon, form, facts);
      for (const Fact& fact : facts) {
        check(fact.title, id, fact.title, FONT_TINY, 84 - 10 - 4);
        if (fact.big[0]) {
          check(fact.title, id, fact.big, FONT_BODY, SCREEN_W - 10 - 84);
          check(fact.title, id, fact.small, FONT_TINY, SCREEN_W - 10 - 84);
        } else {
          check(fact.title, id, fact.small, FONT_BODY, SCREEN_W - 10 - 84);
        }
      }
      char first[64], second[64];
      averageLines(form, first, second, sizeof(first));
      check("AVERAGE", id, first, FONT_TINY, SCREEN_W - 4);
      check("AVERAGE", id, second, FONT_TINY, SCREEN_W - 4);

      // The size chart's two labels share the line under the floor
      char feet[16], meters[16], name[24], label[64];
      capitals(pokemon.name, name, sizeof(name));
      snprintf(label, sizeof(label), "%s %s/%sm", name, feetAndInches(form.height, feet, sizeof(feet)),
               tenths(form.height, meters, sizeof(meters)));
      int both = textWidth("PERSON 5'7\"", FONT_TINY) + 10 + textWidth(label, FONT_TINY);
      if (both > SCREEN_W - 12) tooWide("size chart labels", id, label, both, SCREEN_W - 12);
    }
    // DEX: every entry, in the box that's left with LIVES IN and the pager under it
    int found[2];
    bool livesIn = pokemon.forms.count > 0 && livesInBiomes(found) > 0;
    for (int e = 0; e < pokemon.entries.count; e++) {
      const DexEntry& entry = pokemon.entries[e];
      int bottom = dexEntryBottom(pokemon.entries.count, livesIn);
      int gamesEnd = PAGE_Y + 17 + 2 + countGameLines(entry.games, SCREEN_W - 20) * GAME_LINE_H;
      EntryLook look;
      if (!fitEntry(entry.text, gamesEnd + 1, bottom - 4, &look)) {
        printf("#%d entry %d (%s) doesn't fit, even in the smallest letters\n", id, e, entry.games);
        problems++;
      }
    }

    // MORE > TRAINERS: the name, then at least a little of the role, then the tag
    for (int t = 0; t < pokemon.trainers.count; t++) {
      const Trainer& tr = pokemon.trainers[t];
      int tag = tr.source[0] ? textWidth(!strcmp(tr.source, "Anime") ? "ANIME" : "GAME", FONT_TINY) + 10 : 0;
      int width = 29 + textWidth(tr.name, FONT_BODY) + 5 + 4 * FONT_TINY.w + tag;
      if (width > SCREEN_W - 7) tooWide("trainer", id, tr.name, width, SCREEN_W - 7);
    }
  }
  printf("Checked %d Pokemon, %d forms: %d too wide\n", dex.count, forms, problems);
  return problems ? 1 : 0;
}
