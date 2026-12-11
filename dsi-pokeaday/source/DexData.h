/*
  DexData.h - everything about reading Pokemon from the SD card, and picking today's.

  The files are made by build_dsi.py, which also explains what's in them.
*/
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Draw.h"

// ===================== WHAT WE KNOW ABOUT A POKEMON =====================
// All the text stays in one block of memory, and these just point into it.

// One line of index.csv: just enough to list every Pokemon quickly
struct DexItem {
  int id;
  const char* name;
  const char* types[2];       // the second one is empty if it has only one
};

struct DexEntry {
  const char* games;          // every game with this exact text, like "red,blue"
  const char* text;
};

struct Evolution {
  int id;
  int from;                   // the id it evolves from, or 0 for the first stage
  const char* name;
  const char* how;            // "Lv. 16", "Trade"...
};

// What can be different between forms, like Charizard and Mega Charizard X
struct Form {
  int key;                    // the number of its pictures
  const char* label;          // "Mega X"
  const char* types[2];
  int height, weight;         // in tenths: 17 is 1.7 m. Weight 0 means nobody knows
  int stats[6];               // same order as STAT_LABELS
  const char* abilities;      // separated by commas
};

// An appearance in the anime
struct Debut {
  const char* form;           // which form, or empty for the Pokemon itself
  const char* where;          // "Original series, episode 1"
  const char* title;
};

struct Trainer {
  const char* name;
  const char* role;
  const char* region;         // "Kanto", or empty if it isn't one region
  const char* source;         // "Game" or "Anime" (empty on an old card)
};

// Its body, family and how it grows: the ANATOMY page
struct Anatomy {
  const char* shape;          // "Quadruped"
  const char* color;          // "Yellow"
  const char* eggGroups;      // separated by commas, like "Field,Fairy"
  int eggCycles;
  int female;                 // how many in 8 are female: 4 is half. -1 means no gender
  const char* growth;         // "Medium Fast"
  int catchRate;              // 3 (hard) to 255 (easy)
  bool baby;
  bool known;                 // false on an old card that doesn't have it
};

// A form that lives somewhere other than its Pokemon, like Alolan Vulpix in the snow
struct FormBiomes {
  int key;
  const char* biomes;         // biome ids separated by commas
};

// A list with a fixed amount of room. If it's full, the rest is left out.
template <typename T, int ROOM>
struct List {
  T items[ROOM];
  int count = 0;
  void add(const T& item) { if (count < ROOM) items[count++] = item; }
  const T& operator[](int i) const { return items[i]; }
};

struct Pokemon {
  int id;
  const char* name;
  const char* genus;          // "Mouse Pokemon"
  const char* rank;           // "Legendary", "Mythical" or empty
  List<DexEntry, 48> entries;
  List<Evolution, 12> evolutions;
  List<Form, 96> forms;       // the first one is the normal one
  List<Debut, 96> debuts;
  List<Trainer, 48> trainers;
  Anatomy anatomy;
  const char* livesIn;        // biome ids separated by commas, or empty
  List<FormBiomes, 8> formBiomes;
};

const char* const STAT_LABELS[6] = { "HP", "ATK", "DEF", "SPA", "SPD", "SPE" };

// ===================== NAMES AND COLORS (from Poke-A-Day) =====================

struct NamedColor {
  const char* key;
  const char* label;
  uint16_t color;
};

const NamedColor TYPES[] = {
  { "normal", "NORMAL", COLOR(0xA8A77A) },     { "fire", "FIRE", COLOR(0xEE8130) },
  { "water", "WATER", COLOR(0x6390F0) },       { "electric", "ELECTRIC", COLOR(0xF7D02C) },
  { "grass", "GRASS", COLOR(0x7AC74C) },       { "ice", "ICE", COLOR(0x96D9D6) },
  { "fighting", "FIGHTING", COLOR(0xC22E28) }, { "poison", "POISON", COLOR(0xA33EA1) },
  { "ground", "GROUND", COLOR(0xE2BF65) },     { "flying", "FLYING", COLOR(0xA98FF3) },
  { "psychic", "PSYCHIC", COLOR(0xF95587) },   { "bug", "BUG", COLOR(0xA6B91A) },
  { "rock", "ROCK", COLOR(0xB6A136) },         { "ghost", "GHOST", COLOR(0x735797) },
  { "dragon", "DRAGON", COLOR(0x6F35FC) },     { "dark", "DARK", COLOR(0x705746) },
  { "steel", "STEEL", COLOR(0xB7B7CE) },       { "fairy", "FAIRY", COLOR(0xD685AD) },
};

const NamedColor GAMES[] = {
  { "red", "Red", COLOR(0xFF1111) },           { "blue", "Blue", COLOR(0x1111FF) },
  { "yellow", "Yellow", COLOR(0xFFD733) },     { "gold", "Gold", COLOR(0xDAA520) },
  { "silver", "Silver", COLOR(0xC0C0C0) },     { "crystal", "Crystal", COLOR(0x4FD5D6) },
  { "ruby", "Ruby", COLOR(0xA00000) },         { "sapphire", "Sapphire", COLOR(0x0000A0) },
  { "emerald", "Emerald", COLOR(0x00A000) },   { "firered", "FireRed", COLOR(0xFF7327) },
  { "leafgreen", "LeafGreen", COLOR(0x00DD00) }, { "diamond", "Diamond", COLOR(0xAAAAFF) },
  { "pearl", "Pearl", COLOR(0xFFAAAA) },       { "platinum", "Platinum", COLOR(0x999999) },
  { "heartgold", "HeartGold", COLOR(0xB69E00) }, { "soulsilver", "SoulSilver", COLOR(0xC0C0C0) },
  { "black", "Black", COLOR(0x888888) },       { "white", "White", COLOR(0xE0E0E0) },
  { "black-2", "Black 2", COLOR(0x888888) },   { "white-2", "White 2", COLOR(0xE0E0E0) },
  { "x", "X", COLOR(0x025DA6) },               { "y", "Y", COLOR(0xEA1A3E) },
  { "omega-ruby", "Omega Ruby", COLOR(0xCF3025) },
  { "alpha-sapphire", "Alpha Sapphire", COLOR(0x26649C) },
  { "sun", "Sun", COLOR(0xF1912B) },           { "moon", "Moon", COLOR(0x5599CA) },
  { "ultra-sun", "Ultra Sun", COLOR(0xE95B2B) }, { "ultra-moon", "Ultra Moon", COLOR(0x2A6BBF) },
  { "lets-go-pikachu", "Let's Go Pikachu", COLOR(0xF5DA00) },
  { "lets-go-eevee", "Let's Go Eevee", COLOR(0xC88B51) },
  { "sword", "Sword", COLOR(0x00A1E9) },       { "shield", "Shield", COLOR(0xBF004F) },
  { "brilliant-diamond", "Brilliant Diamond", COLOR(0x44BAE5) },
  { "shining-pearl", "Shining Pearl", COLOR(0xDA7D99) },
  { "legends-arceus", "Legends: Arceus", COLOR(0x36597B) },
  { "scarlet", "Scarlet", COLOR(0xF34024) },   { "violet", "Violet", COLOR(0x7B2D8B) },
  { "legends-za", "Legends: Z-A", COLOR(0x3FA66B) },
};

// Looks a key up in TYPES or GAMES. Unknown keys come back as themselves, in gray.
template <size_t N>
NamedColor lookUp(const NamedColor (&table)[N], const char* key) {
  for (const NamedColor& row : table) {
    if (strcmp(key, row.key) == 0) return row;
  }
  return { key, key, COLOR(0x888888) };
}

// ===================== CUTTING TEXT INTO PIECES =====================

// Returns the piece of text up to the next "separator" and moves "text" past it.
// It puts a 0 where the separator was, because in C a 0 means "the text ends here".
char* nextPiece(char*& text, char separator) {
  char* start = text;
  while (*text && *text != separator) text++;
  if (*text) *text++ = '\0';
  return start;
}

int nextNumber(char*& text, char separator) {
  return atoi(nextPiece(text, separator));
}

// Copies item number "index" of a list like "red,blue". Returns false if there aren't that many.
bool itemOf(const char* list, int index, char* result, int size) {
  for (; index > 0; index--) {
    list = strchr(list, ',');
    if (!list) return false;
    list++;
  }
  if (!*list) return false;
  int i = 0;
  for (; list[i] && list[i] != ',' && i < size - 1; i++) result[i] = list[i];
  result[i] = '\0';
  return true;
}

// ===================== PACKS =====================
// 100 Pokemon share one file. It starts with a table of where everything is.

const char* FOLDER = "/pokeaday";             // where the files are (the tests on a PC change it)

struct PackRow {
  uint32_t key, start, size;
};

// Reads one thing out of a pack into "buffer". Returns its size, or 0 if something's wrong.
// If buffer is nullptr, it makes a new one (with a 0 at the end, for text) and puts it there.
uint32_t loadFromPack(const char* kind, int pokemonId, uint32_t key, void*& buffer, uint32_t room) {
  char path[48];
  snprintf(path, sizeof(path), "%s/%s/%02d.pak", FOLDER, kind, pokemonId / 100);
  FILE* file = fopen(path, "rb");
  if (!file) return 0;

  uint32_t result = 0;
  char mark[4];
  uint32_t count = 0;
  if (fread(mark, 1, 4, file) == 4 && memcmp(mark, "PAD1", 4) == 0 && fread(&count, 4, 1, file) == 1) {
    static PackRow table[512];                    // the biggest pack has about 200
    if (count > 512) count = 512;
    count = fread(table, sizeof(PackRow), count, file);
    for (uint32_t i = 0; i < count; i++) {
      if (table[i].key != key) continue;
      uint32_t size = table[i].size;
      if (!buffer) {
        buffer = malloc(size + 1);
        room = buffer ? size : 0;
        if (buffer) ((char*)buffer)[size] = '\0';
      }
      if (size <= room && fseek(file, table[i].start, SEEK_SET) == 0 && fread(buffer, 1, size, file) == size) {
        result = size;
      }
      break;
    }
  }
  fclose(file);
  return result;
}

// After this, picture.size is 0 if it couldn't be loaded
bool loadPicture(Picture& picture, const char* kind, int pokemonId, int key) {
  void* buffer = &picture;
  uint32_t size = loadFromPack(kind, pokemonId, key, buffer, sizeof(Picture));
  uint32_t expected = 16 + 512 + (uint32_t)picture.size * picture.size * 3 / 2;
  if (size == 0 || picture.size > Picture::MAX_SIZE || size != expected) picture.size = 0;
  return picture.size > 0;
}

// ===================== LOADING A POKEMON =====================

bool loadPokemon(int id, Pokemon& p) {
  static char* memory = nullptr;                  // the text of the Pokemon on screen
  void* buffer = nullptr;
  uint32_t size = loadFromPack("text", id, id, buffer, 0);
  free(memory);                                   // the last one's text isn't needed any more
  memory = (char*)buffer;

  p.id = id;
  p.name = p.genus = p.rank = p.livesIn = "";
  p.entries.count = p.evolutions.count = p.forms.count = p.debuts.count = p.trainers.count = 0;
  p.formBiomes.count = 0;
  p.anatomy = { "", "", "", 0, 0, "", 0, false, false };
  if (size == 0) return false;

  char* text = memory;
  while (*text) {
    char* line = nextPiece(text, '\n');
    char kind = nextPiece(line, '\t')[0];         // the first letter says what's on the line
    if (kind == 'N') {
      p.name = nextPiece(line, '\t');
      p.genus = nextPiece(line, '\t');
      p.rank = nextPiece(line, '\t');
    } else if (kind == 'E') {
      DexEntry e;
      e.games = nextPiece(line, '\t');
      e.text = nextPiece(line, '\t');
      p.entries.add(e);
    } else if (kind == 'V') {
      Evolution e;
      e.id = nextNumber(line, '\t');
      e.from = nextNumber(line, '\t');
      e.name = nextPiece(line, '\t');
      e.how = nextPiece(line, '\t');
      p.evolutions.add(e);
    } else if (kind == 'F') {
      Form f;
      f.key = nextNumber(line, '\t');
      f.label = nextPiece(line, '\t');
      char* types = nextPiece(line, '\t');
      f.types[0] = nextPiece(types, ',');
      f.types[1] = nextPiece(types, ',');
      f.height = nextNumber(line, '\t');
      f.weight = nextNumber(line, '\t');
      for (int& stat : f.stats) stat = nextNumber(line, '\t');
      f.abilities = nextPiece(line, '\t');
      p.forms.add(f);
    } else if (kind == 'D') {
      Debut d;
      d.form = nextPiece(line, '\t');
      d.where = nextPiece(line, '\t');
      d.title = nextPiece(line, '\t');
      p.debuts.add(d);
    } else if (kind == 'R') {
      Trainer t;
      t.name = nextPiece(line, '\t');
      t.role = nextPiece(line, '\t');
      t.region = nextPiece(line, '\t');
      t.source = nextPiece(line, '\t');
      p.trainers.add(t);
    } else if (kind == 'A') {
      Anatomy& a = p.anatomy;
      a.shape = nextPiece(line, '\t');
      a.color = nextPiece(line, '\t');
      a.eggGroups = nextPiece(line, '\t');
      a.eggCycles = nextNumber(line, '\t');
      a.female = nextNumber(line, '\t');
      a.growth = nextPiece(line, '\t');
      a.catchRate = nextNumber(line, '\t');
      a.baby = nextNumber(line, '\t') == 1;
      a.known = true;
    } else if (kind == 'L') {
      p.livesIn = nextPiece(line, '\t');
    } else if (kind == 'H') {
      FormBiomes f;
      f.key = nextNumber(line, '\t');
      f.biomes = nextPiece(line, '\t');
      p.formBiomes.add(f);
    }
  }
  return p.forms.count > 0;
}

// ===================== THE LIST OF ALL POKEMON =====================

const int TOTAL = 1025;
List<DexItem, TOTAL> dex;

// index.csv has one Pokemon per line, like: 1,Bulbasaur,grass,poison
bool loadIndex() {
  char path[48];
  snprintf(path, sizeof(path), "%s/index.csv", FOLDER);
  FILE* file = fopen(path, "rb");
  if (!file) return false;
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);
  char* text = size > 0 ? (char*)malloc(size + 1) : nullptr;      // kept forever: the names point into it
  if (text) {
    text[fread(text, 1, size, file)] = '\0';
    while (*text) {
      char* line = nextPiece(text, '\n');
      DexItem item;
      item.id = nextNumber(line, ',');
      item.name = nextPiece(line, ',');
      item.types[0] = nextPiece(line, ',');
      item.types[1] = nextPiece(line, ',');
      if (item.id > 0) dex.add(item);
    }
  }
  fclose(file);
  return dex.count > 0;
}

// Where is this dex number in our list? Returns -1 if it isn't on the card.
int findInDex(int id) {
  for (int i = 0; i < dex.count; i++) {
    if (dex[i].id == id) return i;
  }
  return -1;
}

// ===================== THE POKEMON OF THE DAY =====================

struct Day {
  int year, month, day;
};

// The same sum as pokemonOfTheDayId() in the Windows version, so both show the same one
int pokemonOfTheDay(const Day& d) {
  return (d.year * 10000 + d.month * 100 + d.day) % TOTAL + 1;
}

// MD5 scrambles a text into 16 bytes that look random but are always the same for that text.
// This gives only the first byte, and only works for texts up to 55 letters.
uint8_t firstByteOfMd5(const char* text) {
  static const uint8_t SHIFTS[4][4] = { { 7, 12, 17, 22 }, { 5, 9, 14, 20 }, { 4, 11, 16, 23 }, { 6, 10, 15, 21 } };
  const uint32_t START_A = 0x67452301;
  uint8_t block[64] = { 0 };
  uint32_t words[16];
  uint32_t length = strlen(text);
  memcpy(block, text, length);
  block[length] = 0x80;
  for (int i = 0; i < 16; i++) {
    words[i] = block[i * 4] | block[i * 4 + 1] << 8 | block[i * 4 + 2] << 16 | (uint32_t)block[i * 4 + 3] << 24;
  }
  words[14] = length * 8;
  uint32_t a = START_A, b = 0xEFCDAB89, c = 0x98BADCFE, d = 0x10325476;
  for (int i = 0; i < 64; i++) {
    uint32_t f;
    int word;
    if (i < 16)      { f = (b & c) | (~b & d); word = i; }
    else if (i < 32) { f = (d & b) | (~d & c); word = (5 * i + 1) % 16; }
    else if (i < 48) { f = b ^ c ^ d;          word = (3 * i + 5) % 16; }
    else             { f = c ^ (b | ~d);       word = (7 * i) % 16; }
    uint32_t constant = (uint32_t)(int64_t)(fabs(sin(i + 1.0)) * 4294967296.0);
    uint32_t sum = a + f + constant + words[word];
    int shift = SHIFTS[i / 16][i % 4];
    a = d;
    d = c;
    c = b;
    b += sum << shift | sum >> (32 - shift);
  }
  return (uint8_t)(a + START_A);
}

// About 1 day in 20 is a shiny day, the same ones as on Windows
bool isShinyDay(const Day& d) {
  char text[32];
  snprintf(text, sizeof(text), "%04d%02d%02d_shiny_salt", d.year, d.month, d.day);
  return firstByteOfMd5(text) < 13;
}

// ===================== DEX TRACKER =====================
// Remembers which daily Pokemon you've seen: one letter for each, in seen.txt.

char seen[TOTAL + 1];                     // '1' or '0' for dex numbers 1 to 1025, at places 0 to 1024
int seenCount = 0;

void loadSeen() {
  memset(seen, '0', TOTAL);
  seen[TOTAL] = '\0';
  char path[48];
  snprintf(path, sizeof(path), "%s/seen.txt", FOLDER);
  FILE* file = fopen(path, "rb");
  if (file) {
    fread(seen, 1, TOTAL, file);
    fclose(file);
  }
  seenCount = 0;
  for (int i = 0; i < TOTAL; i++) {
    if (seen[i] != '1') seen[i] = '0';            // in case the file is damaged
    else seenCount++;
  }
}

bool wasSeen(int id) {
  return id >= 1 && id <= TOTAL && seen[id - 1] == '1';
}

void markSeen(int id) {
  if (id < 1 || id > TOTAL || wasSeen(id)) return;       // only writes to the card when something's new
  seen[id - 1] = '1';
  seenCount++;
  char path[48];
  snprintf(path, sizeof(path), "%s/seen.txt", FOLDER);
  FILE* file = fopen(path, "wb");
  if (file) {
    fwrite(seen, 1, TOTAL, file);
    fclose(file);
  }
}
