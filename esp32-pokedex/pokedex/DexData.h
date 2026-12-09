/*
  DexData.h - everything about reading Pokemon data from the SD card.

  The card has one small JSON file per Pokemon, made by build_dex.py.
*/
#pragma once

#include <Arduino.h>
#include <SD_MMC.h>
#include <vector>
#include "Draw.h"

// ===================== WHAT WE KNOW ABOUT A POKEMON =====================

// One line of index.csv: just enough to list every Pokemon quickly
struct DexItem {
  int id;
  String name;
  String types[2];            // the second one is empty if it has only one
};

struct DexEntry {
  String text;
  std::vector<String> games;  // every game with this exact text, like "red"
};

struct Evolution {
  int id = 0;
  String name;
  int from = 0;               // the id it evolves from, or 0 for the first stage
  String how;                 // "Lv. 16", "Trade"...
};

// What can be different between forms, like Charizard and Mega Charizard X
struct Form {
  int key = 0;                // the number in its pictures' file names
  String label;               // "Mega X"
  std::vector<String> types, abilities;
  float heightM = 0, weightKg = 0;        // weight 0 means nobody knows
  int stats[6] = { 0, 0, 0, 0, 0, 0 };    // same order as STAT_KEYS
};

// An appearance in the anime
struct Debut {
  String form;                // which form, or empty for the Pokemon itself
  String where;               // "Original series, episode 1"
  String title;
};

struct Trainer {
  String name, role;
};

struct Pokemon {
  int version = 0;            // which build_dex.py made the file
  int id = 0;
  String name, genus;
  String rank;                // "Legendary", "Mythical" or empty
  std::vector<DexEntry> entries;
  std::vector<Evolution> evolutions;
  std::vector<Form> forms;    // the first one is the normal one
  std::vector<Debut> debuts;
  std::vector<Trainer> trainers;
};

const int CARD_VERSION = 3;   // the files this sketch can read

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

// ===================== LETTERS =====================

// The files use UTF-8, where letters like an accented e take 2 or 3 bytes. Our font puts them
// at codes 128 and up, so that one letter is always one byte.
String fixLetters(String text) {
  text.replace("\xC3\xA9", "\x80");       // e with an accent
  text.replace("\xC3\x89", "\x81");       // capital E with an accent
  text.replace("\xE2\x99\x80", "\x82");   // female sign
  text.replace("\xE2\x99\x82", "\x83");   // male sign
  text.replace("\xC2\xB0", "\x84");       // degrees
  return text;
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
    return fixLetters(result);
  }

  float number() {
    char* end;
    float value = strtof(p, &end);
    if (end == p) ok = false;
    p = end;
    return value;
  }

  // Jumps over a value we don't need, whatever it is
  void skip() {
    if (*p == '"') text();
    else if (*p == '{') { if (open('{', '}')) do { key(); skip(); } while (more('}')); }
    else if (*p == '[') { if (open('[', ']')) do skip(); while (more(']')); }
    else if (isalpha(*p)) while (isalpha(*p)) p++;      // true, false or null
    else number();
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

// Adds a dex entry. If an earlier entry has the same text, just adds the game to it.
void addEntry(Pokemon& p, const String& game, const String& text) {
  for (DexEntry& e : p.entries) {
    if (e.text == text) {
      e.games.push_back(game);
      return;
    }
  }
  DexEntry e;
  e.text = text;
  e.games.push_back(game);
  p.entries.push_back(e);
}

void readTexts(JsonReader& json, std::vector<String>& list) {
  if (json.open('[', ']')) do list.push_back(json.text()); while (json.more(']'));
}

Form readForm(JsonReader& json) {
  Form f;
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "key") f.key = (int)json.number();
    else if (key == "label") f.label = json.text();
    else if (key == "types") readTexts(json, f.types);
    else if (key == "abilities") readTexts(json, f.abilities);
    else if (key == "height_m") f.heightM = json.number();
    else if (key == "weight_kg") f.weightKg = json.number();
    else if (key == "stats" && json.open('{', '}')) do {
      String stat = json.key();
      int value = (int)json.number();
      for (int i = 0; i < 6; i++) if (stat == STAT_KEYS[i]) f.stats[i] = value;
    } while (json.more('}'));
    else json.skip();
  } while (json.more('}'));
  return f;
}

Evolution readEvolution(JsonReader& json) {
  Evolution e;
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "id") e.id = (int)json.number();
    else if (key == "from") e.from = (int)json.number();
    else if (key == "name") e.name = json.text();
    else if (key == "how") e.how = json.text();
    else json.skip();
  } while (json.more('}'));
  return e;
}

Debut readDebut(JsonReader& json) {
  Debut d;
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "form") d.form = json.text();
    else if (key == "where") d.where = json.text();
    else if (key == "title") d.title = json.text();
    else json.skip();
  } while (json.more('}'));
  return d;
}

Trainer readTrainer(JsonReader& json) {
  Trainer t;
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "name") t.name = json.text();
    else if (key == "role") t.role = json.text();
    else json.skip();
  } while (json.more('}'));
  return t;
}

void readEntry(JsonReader& json, Pokemon& p) {
  String game, text;
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "game") game = json.text();
    else if (key == "text") text = json.text();
    else json.skip();
  } while (json.more('}'));
  if (json.ok) addEntry(p, game, text);
}

bool parsePokemon(const char* jsonText, Pokemon& p) {
  JsonReader json(jsonText);
  if (json.open('{', '}')) do {
    String key = json.key();
    if (key == "version") p.version = (int)json.number();
    else if (key == "id") p.id = (int)json.number();
    else if (key == "name") p.name = json.text();
    else if (key == "genus") p.genus = json.text();
    else if (key == "rank") p.rank = json.text();
    else if (key == "entries") {
      if (json.open('[', ']')) do readEntry(json, p); while (json.more(']'));
    } else if (key == "evolutions") {
      if (json.open('[', ']')) do p.evolutions.push_back(readEvolution(json)); while (json.more(']'));
    } else if (key == "debuts") {
      if (json.open('[', ']')) do p.debuts.push_back(readDebut(json)); while (json.more(']'));
    } else if (key == "trainers") {
      if (json.open('[', ']')) do p.trainers.push_back(readTrainer(json)); while (json.more(']'));
    } else if (key == "forms") {
      if (json.open('[', ']')) do p.forms.push_back(readForm(json)); while (json.more(']'));
    } else json.skip();
  } while (json.more('}'));
  return json.ok && !p.forms.empty();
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
    line.trim();
    int comma1 = line.indexOf(',');
    int comma2 = line.indexOf(',', comma1 + 1);
    int comma3 = line.indexOf(',', comma2 + 1);
    if (comma1 < 0 || comma2 < 0 || comma3 < 0) continue;       // skip blank or broken lines
    DexItem item;
    item.id = line.substring(0, comma1).toInt();
    item.name = fixLetters(line.substring(comma1 + 1, comma2));
    item.types[0] = line.substring(comma2 + 1, comma3);
    item.types[1] = line.substring(comma3 + 1);
    dex.push_back(item);
  }
  file.close();
  return !dex.empty();
}

// Pictures are already in the screen's format, so there's nothing to decode
bool loadPicture(Picture& picture, const char* folder, int key) {
  char path[40];
  snprintf(path, sizeof(path), "/pokedex/%s/%04d.bin", folder, key);
  picture.ok = false;
  File file = SD_MMC.open(path);
  if (!file) {
    Serial.printf("Can't open %s\n", path);
    return false;
  }
  picture.ok = file.size() == picture.bytes()
               && file.read((uint8_t*)picture.color, picture.bytes()) == picture.bytes();
  file.close();
  if (picture.ok) picture.findEdges();
  return picture.ok;
}

// ===================== ANIMATIONS =====================

// A moving sprite. The file stays open, and each picture is read when it's needed.
// build_dex.py explains what's in the file.
class Animation {
public:
  bool ok = false;                // is there one to play?
  int w = 0, h = 0, scale = 1;    // every pixel is drawn scale x scale big

  bool makeRoom(int size) {
    maxSize = size;
    pixels = (uint8_t*)ps_malloc(size * size);
    return pixels != nullptr;
  }

  bool open(const char* folder, int key) {
    close();
    char path[40];
    snprintf(path, sizeof(path), "/pokedex/%s/%04d.bin", folder, key);
    file = SD_MMC.open(path);
    if (!file) return false;

    uint8_t head[12];
    if (file.read(head, sizeof(head)) != sizeof(head) || memcmp(head, "ANI1", 4) != 0) return false;
    w = head[4];
    h = head[5];
    scale = head[6];
    int stepCount = head[8] | head[9] << 8;
    int pictureCount = head[10] | head[11] << 8;
    picturesAt = sizeof(head) + sizeof(palette) + stepCount * sizeof(Step);
    if (w < 1 || h < 1 || scale < 1 || w * scale > maxSize || h * scale > maxSize || stepCount < 1) return false;
    if (file.size() != picturesAt + (size_t)pictureCount * w * h) return false;

    steps.resize(stepCount);
    size_t stepBytes = stepCount * sizeof(Step);
    if (file.read((uint8_t*)palette, sizeof(palette)) != sizeof(palette)) return false;
    if (file.read((uint8_t*)steps.data(), stepBytes) != stepBytes) return false;
    for (const Step& s : steps) if (s.picture >= pictureCount) return false;
    ok = true;
    restart();
    ok = loadStep();
    return ok;
  }

  void close() {
    if (file) file.close();
    ok = false;
    loaded = -1;
  }

  void restart() {
    step = 0;
    nextAt = 0;
  }

  // Moves on if it's time to. Returns true if there's a new picture to draw.
  bool advance(unsigned long now) {
    if (!ok) return false;
    if (nextAt == 0) nextAt = now + steps[step].ms;                 // only just started
    if ((long)(now - nextAt) < 0) return false;
    // If the screen can't keep up, skip some pictures instead of slowing down
    for (size_t i = 0; i < steps.size() && (long)(now - nextAt) >= 0; i++) {
      step = (step + 1) % steps.size();
      nextAt += steps[step].ms;
    }
    if ((long)(now - nextAt) >= 0) nextAt = now + steps[step].ms;   // it had been paused for long
    if (steps[step].picture == loaded) return false;
    ok = loadStep();
    return ok;
  }

  // The color of a pixel, if it isn't see-through
  bool colorAt(int x, int y, uint16_t& color) const {
    uint8_t index = pixels[y * w + x];
    color = palette[index];
    return index != 0;
  }

private:
  struct Step {
    uint16_t picture, ms;
  };
  File file;
  int maxSize = 0;
  uint8_t* pixels = nullptr;      // the picture we're at, as numbers in the palette
  uint16_t palette[256];
  std::vector<Step> steps;
  size_t picturesAt = 0;          // where the pictures start in the file
  int step = 0;
  int loaded = -1;                // which picture is in "pixels"
  unsigned long nextAt = 0;       // when it's time for the next step

  bool loadStep() {
    if (steps[step].picture == loaded) return true;
    size_t size = w * h;
    if (!file.seek(picturesAt + steps[step].picture * size) || file.read(pixels, size) != size) return false;
    loaded = steps[step].picture;
    return true;
  }
};

// Turns the picture an animation is at into a normal one, so every page can use it
void copyToPicture(const Animation& animation, Picture& picture) {
  memset(picture.color, 0, picture.bytes());
  int left = (picture.size - animation.w * animation.scale) / 2;
  int top = (picture.size - animation.h * animation.scale) / 2;
  for (int y = 0; y < animation.h * animation.scale; y++) {
    for (int x = 0; x < animation.w * animation.scale; x++) {
      uint16_t color;
      if (!animation.colorAt(x / animation.scale, y / animation.scale, color)) continue;
      int i = (top + y) * picture.size + left + x;
      picture.color[i] = color;
      picture.solid[i / 2] |= 15 << (i % 2 * 4);
    }
  }
  picture.ok = true;
  picture.findEdges();
}
