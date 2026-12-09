/*
  DexData.h - everything about reading Pokemon data from the SD card.

  The card has one small JSON file per Pokemon, made by build_dex.py.
*/
#pragma once

#include <Arduino.h>
#include <SD_MMC.h>
#include <vector>

// Turns a web color like 0xC0392B into the screen's 16-bit format
#define COLOR(rgb) \
  (uint16_t)((((rgb) >> 8) & 0xF800) | (((rgb) >> 5) & 0x07E0) | (((rgb) >> 3) & 0x001F))

// ===================== WHAT WE KNOW ABOUT A POKEMON =====================

// One line of index.csv: just enough to list every Pokemon quickly
struct DexItem {
  int id;
  String name;
};

struct DexEntry {
  String text;
  String firstGame;   // used to pick the color
  String games;       // every game with this exact text, like "Red / Blue"
};

struct Evolution {
  int id;
  String name;
  int from;           // the id it evolves from, or 0 for the first stage
  String how;         // "Lv.16", "Trade"...
};

struct Pokemon {
  int id = 0;
  String name, genus, ability;
  std::vector<String> types;
  float heightM = 0, weightKg = 0;
  int stats[6] = { 0, 0, 0, 0, 0, 0 };   // same order as STAT_KEYS
  std::vector<DexEntry> entries;
  std::vector<Evolution> evolutions;
};

const char* const STAT_KEYS[6] = { "hp", "atk", "def", "spa", "spd", "spe" };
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
NamedColor lookUp(const NamedColor (&table)[N], const String& key) {
  for (const NamedColor& row : table) {
    if (key == row.key) return row;
  }
  return { key.c_str(), key.c_str(), COLOR(0x888888) };
}

// ===================== JSON =====================
// A tiny JSON reader. It walks through the text once, from start to end. If anything looks
// wrong, "ok" turns false and every loop below stops.

class JsonReader {
public:
  bool ok = true;

  explicit JsonReader(const char* text) : p(text) {}

  // Use these two to loop over an object {...} or a list [...]:
  //   if (json.open('[', ']')) do { ...read one item... } while (json.more(']'));
  bool open(char opening, char closing) {
    need(opening);
    return ok && !take(closing);          // false if it's empty
  }
  bool more(char closing) {
    if (take(',')) return ok;
    need(closing);
    return false;
  }

  // Reads "key":
  String key() {
    String k = text();
    need(':');
    return k;
  }

  // Reads "some text"
  String text() {
    String result;
    need('"');
    while (ok && *p != '"') {
      if (*p == '\0') { ok = false; break; }
      if (*p == '\\' && p[1] != '\0') p++;   // \" means a quote inside the text
      result += *p++;
    }
    if (ok) p++;                          // skip the closing quote
    return result;
  }

  float number() {
    char* end;
    float value = strtof(p, &end);
    if (end == p) ok = false;
    p = end;
    return value;
  }

private:
  const char* p;                          // where we are in the text

  bool take(char c) {
    if (*p != c) return false;
    p++;
    return true;
  }
  void need(char c) {
    if (!take(c)) ok = false;
  }
};

// ===================== LOADING =====================

// Adds a dex entry. If an earlier entry has the same text, just adds the game's name to it.
void addEntry(Pokemon& p, const String& game, const String& text) {
  String label = lookUp(GAMES, game).label;
  for (DexEntry& e : p.entries) {
    if (e.text == text) {
      e.games += " / " + label;
      return;
    }
  }
  DexEntry e;
  e.text = text;
  e.firstGame = game;
  e.games = label;
  p.entries.push_back(e);
}

bool parsePokemon(const char* jsonText, Pokemon& p) {
  JsonReader json(jsonText);

  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "id") p.id = (int)json.number();
    else if (key == "name") p.name = json.text();
    else if (key == "genus") p.genus = json.text();
    else if (key == "ability") p.ability = json.text();
    else if (key == "height_m") p.heightM = json.number();
    else if (key == "weight_kg") p.weightKg = json.number();
    else if (key == "types") {
      if (json.open('[', ']')) do p.types.push_back(json.text()); while (json.more(']'));
    }
    else if (key == "stats") {
      if (json.open('{', '}')) do {
        String stat = json.key();
        int value = (int)json.number();
        for (int i = 0; i < 6; i++) if (stat == STAT_KEYS[i]) p.stats[i] = value;
      } while (json.more('}'));
    }
    else if (key == "entries") {
      if (json.open('[', ']')) do {
        String game, text;
        if (json.open('{', '}')) do {
          String field = json.key();
          if (field == "game") game = json.text();
          else text = json.text();
        } while (json.more('}'));
        if (json.ok) addEntry(p, game, text);
      } while (json.more(']'));
    }
    else if (key == "evolutions") {
      if (json.open('[', ']')) do {
        Evolution e = { 0, "", 0, "" };
        if (json.open('{', '}')) do {
          String field = json.key();
          if (field == "id") e.id = (int)json.number();
          else if (field == "from") e.from = (int)json.number();
          else if (field == "name") e.name = json.text();
          else e.how = json.text();
        } while (json.more('}'));
        if (json.ok) p.evolutions.push_back(e);
      } while (json.more(']'));
    }
    else json.ok = false;                 // something build_dex.py doesn't write
  } while (json.more('}'));

  return json.ok;
}

bool loadPokemon(int id, Pokemon& p) {
  char path[40];
  snprintf(path, sizeof(path), "/pokedex/data/%04d.json", id);
  File file = SD_MMC.open(path);
  if (!file) {
    Serial.printf("Can't open %s\n", path);
    return false;
  }
  std::vector<char> text(file.size() + 1, '\0');   // +1 so the text always ends with a 0
  file.read((uint8_t*)text.data(), text.size() - 1);
  file.close();

  p = Pokemon();                          // start empty
  bool ok = parsePokemon(text.data(), p);
  if (!ok) Serial.printf("%s is damaged\n", path);
  return ok;
}

// index.csv has one Pokemon per line, like: 1,Bulbasaur,grass,poison
bool loadIndex(std::vector<DexItem>& dex) {
  File file = SD_MMC.open("/pokedex/index.csv");
  if (!file) return false;
  while (file.available()) {
    String line = file.readStringUntil('\n');
    int comma1 = line.indexOf(',');
    int comma2 = line.indexOf(',', comma1 + 1);
    if (comma1 < 0 || comma2 < 0) continue;         // skip blank or broken lines
    DexItem item;
    item.id = line.substring(0, comma1).toInt();
    item.name = line.substring(comma1 + 1, comma2);
    dex.push_back(item);
  }
  file.close();
  return !dex.empty();
}
