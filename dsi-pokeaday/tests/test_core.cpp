// test_core.cpp - tests of the app's own code, run on a PC: make -C tests test
#include <initializer_list>
#include <utility>
#include "check.h"
#include "App.h"

TEST(pagesCompileOnHost) {
  CHECK(PAGE_COUNT > 0);
}

// Most tests read the few Pokemon that "make data" puts in tests/data
static Pokemon& load(int id) {
  static Pokemon p;
  FOLDER = "data/pokeaday";
  CHECK(loadPokemon(id, p));
  return p;
}

static bool hasKantoGame(const char* games) {
  char game[32];
  for (int i = 0; itemOf(games, i, game, sizeof(game)); i++) {
    for (const char* kanto : { "red", "blue", "yellow", "firered", "leafgreen", "lets-go-pikachu", "lets-go-eevee" }) {
      if (!strcmp(game, kanto)) return true;
    }
  }
  return false;
}

TEST(anatomyRead) {
  Pokemon& p = load(25);
  CHECK(p.anatomy.known);
  CHECK_STR(p.anatomy.shape, "Quadruped");
  CHECK_STR(p.anatomy.color, "Yellow");
  CHECK_STR(p.anatomy.eggGroups, "Field,Fairy");
  CHECK_EQ(p.anatomy.eggCycles, 10);
  CHECK_EQ(p.anatomy.female, 4);
  CHECK_STR(p.anatomy.growth, "Medium Fast");
  CHECK_EQ(p.anatomy.catchRate, 190);
  CHECK(!p.anatomy.baby);
  CHECK(load(172).anatomy.baby);
  CHECK_EQ(load(81).anatomy.female, -1);
}

TEST(trainerTags) {
  Pokemon& p = load(25);
  bool ash = false, red = false;
  for (int i = 0; i < p.trainers.count; i++) {
    const Trainer& t = p.trainers[i];
    if (!strcmp(t.name, "Ash")) ash = !strcmp(t.source, "Anime") && !t.region[0];
    if (!strcmp(t.name, "Red")) red = !strcmp(t.source, "Game") && !strcmp(t.region, "Kanto");
  }
  CHECK(ash);
  CHECK(red);
}

TEST(kantoEntries) {
  Pokemon& p = load(1);
  int found[48];
  bool fellBack = true;
  int count = entriesFor(p, 1, found, 48, &fellBack);
  CHECK_STR(REGION_NAMES[1], "Kanto");
  CHECK(count > 0);
  CHECK(count < p.entries.count);
  CHECK(!fellBack);
  for (int i = 0; i < count; i++) CHECK(hasKantoGame(p.entries[found[i]].games));
  CHECK_EQ(entriesFor(p, 0, found, 48, &fellBack), p.entries.count);      // All
}

TEST(regionFallback) {
  Pokemon& p = load(984);
  int found[48];
  bool fellBack = false;
  CHECK_EQ(entriesFor(p, 1, found, 48, &fellBack), p.entries.count);
  CHECK(fellBack);
}

TEST(habitatsLoaded) {
  FOLDER = "data/pokeaday";
  CHECK(loadHabitats());
  CHECK_EQ(biomeCount, 17);
  int zero = findBiome("area-zero");
  CHECK(zero >= 0);
  if (zero >= 0) CHECK_EQ(biomes[zero].count, 20);
  CHECK_EQ(findBiome("unknown"), 16);
  CHECK_EQ(findBiome("narnia"), -1);
  CHECK_STR(biomes[0].name, "Grassland");
  CHECK_STR(load(984).livesIn, "area-zero");
}

TEST(formHabitat) {
  Pokemon& p = load(37);
  CHECK(biomesOf(p, 37)[0] != 0);
  CHECK(biomesOf(p, 10103)[0] != 0);
  CHECK(strcmp(biomesOf(p, 10103), biomesOf(p, 37)) != 0);
  CHECK_STR(biomesOf(p, 99999), biomesOf(p, 37));          // a form without its own: the Pokemon's
  bool member = false;
  for (int b = 0; b < biomeCount; b++)
    for (int i = 0; i < biomes[b].count; i++)
      if (biomes[b].members[i].id == 37 && biomes[b].members[i].key == 10103) member = true;
  CHECK(member);
}

// An old card: the text has no A, L or H lines, and there's no habitats.txt
TEST(oldCardStillWorks) {
  system("mkdir -p out/oldcard/pokeaday/text");
  const char text[] = "N\tBulbasaur\tSeed Pokemon\t\nF\t1\tStandard\tgrass,poison\t7\t69\t45\t49\t49\t65\t65\t45\tOvergrow\nR\tAsh\tAnime hero\n";
  uint32_t size = sizeof(text) - 1;
  uint32_t header[5] = { 1, 1, 20, size, 0 };
  FILE* f = fopen("out/oldcard/pokeaday/text/00.pak", "wb");
  fwrite("PAD1", 1, 4, f);
  fwrite(header, 4, 4, f);
  fwrite(text, 1, size, f);
  fclose(f);
  FOLDER = "out/oldcard/pokeaday";
  Pokemon p;
  CHECK(loadPokemon(1, p));
  CHECK(!p.anatomy.known);
  CHECK_STR(p.livesIn, "");
  CHECK_STR(p.trainers[0].region, "");
  CHECK_STR(p.trainers[0].source, "");
  CHECK(!loadHabitats());
  CHECK_EQ(biomeCount, 0);
  FOLDER = "data/pokeaday";
  loadHabitats();
}

// ===================== SETTINGS =====================

static void useSettingsFolder(const char* contents) {
  system("mkdir -p out/settings && rm -f out/settings/settings.txt");
  if (contents) {
    FILE* f = fopen("out/settings/settings.txt", "wb");
    fputs(contents, f);
    fclose(f);
  }
  FOLDER = "out/settings";
}

TEST(settingsDefaults) {
  useSettingsFolder(nullptr);
  settings.region = 5;
  loadSettings();
  CHECK_EQ(settings.region, 0);
  CHECK_EQ(settings.style, 0);
  CHECK(settings.moving);
  CHECK(settings.cries);
  CHECK_EQ(settings.volume, 60);
  CHECK(!settings.oldCries);
  FOLDER = "data/pokeaday";
}

TEST(settingsRoundTrip) {
  useSettingsFolder(nullptr);
  settings = Settings();
  settings.region = 10;
  settings.style = 2;
  settings.moving = false;
  settings.cries = false;
  settings.volume = 30;
  settings.oldCries = true;
  saveSettings();
  settings = Settings();
  loadSettings();
  CHECK_EQ(settings.region, 10);
  CHECK_EQ(settings.style, 2);
  CHECK(!settings.moving);
  CHECK(!settings.cries);
  CHECK_EQ(settings.volume, 30);
  CHECK(settings.oldCries);
  FILE* f = fopen("out/settings/settings.txt", "rb");
  char text[256] = { 0 };
  if (f) {
    fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
  }
  CHECK(strstr(text, "region=Paldea\n") != nullptr);
  CHECK(strstr(text, "cryKind=gameboy\n") != nullptr);
  FOLDER = "data/pokeaday";
}

TEST(settingsDamaged) {
  useSettingsFolder("region=Narnia\nvolume=999\nstyle=\nwho=me\ncries=maybe\nsprites=still");
  loadSettings();
  CHECK_EQ(settings.region, 0);
  CHECK_EQ(settings.volume, 60);
  CHECK_EQ(settings.style, 0);
  CHECK(settings.cries);
  CHECK(!settings.moving);           // the last line has no newline, and still counts
  FOLDER = "data/pokeaday";
}

TEST(regionSettingFiltersDex) {
  settings = Settings();
  FOLDER = "data/pokeaday";
  loadIndex();
  openPokemon(findInDex(1));
  int all = subPageCount();
  settings.region = 1;               // Kanto
  int kanto = subPageCount();
  CHECK(kanto > 0);
  CHECK(kanto < all);
  settings = Settings();
}

TEST(tabsAreWindowsTabs) {
  CHECK_EQ(TAB_COUNT, 6);
  CHECK_STR(PAGE_NAMES[PAGE_ANATOMY], "ANATOMY");
  CHECK_EQ(PAGE_ANATOMY, 4);
  CHECK_EQ(PAGE_MORE, 5);
  openPage(PAGE_MORE);
  openTab(page + 1);                 // R on the last tab goes round to DEX
  CHECK_EQ(page, PAGE_DEX);
}

// ===================== ANATOMY =====================
// The DSi's letters: \x82 is the female sign, \x83 the male sign, \x85 the middle dot, \x80 is e-acute.

static Fact facts[6];

static void factsFor(int id) {
  Pokemon& p = load(id);
  anatomyLines(p, p.forms[0], facts);
}

TEST(anatomyBulbasaur) {
  factsFor(1);
  CHECK_STR(facts[0].title, "BODY");
  CHECK_STR(facts[0].big, "Quadruped");
  CHECK_STR(facts[0].small, "Green");
  CHECK_STR(facts[1].title, "GENDER");
  CHECK_STR(facts[1].big, "");
  CHECK_STR(facts[1].small, "87.5% \x83 \x85 12.5% \x82");
  CHECK_STR(facts[2].title, "EGG GROUPS");
  CHECK_STR(facts[2].big, "Monster");
  CHECK_STR(facts[2].small, "Grass");
  CHECK_STR(facts[3].title, "HATCHING");
  CHECK_STR(facts[3].big, "20 egg cycles");
  CHECK_STR(facts[3].small, "about 5,140 steps");
  CHECK_STR(facts[4].title, "GROWTH");
  CHECK_STR(facts[4].big, "Medium Slow");
  CHECK_STR(facts[4].small, "Lv. 100: 1,059,860 exp");
  CHECK_STR(facts[5].title, "CATCH RATE");
  CHECK_STR(facts[5].big, "45 / 255");
  CHECK_STR(facts[5].small, "Hard to catch");
}

TEST(anatomyGenderless) {
  factsFor(81);
  CHECK_STR(facts[1].big, "No gender");
  CHECK_STR(facts[1].small, "");
  factsFor(128);
  CHECK_STR(facts[1].small, "100% \x83");
}

TEST(anatomyUndiscovered) {
  factsFor(150);
  CHECK_STR(facts[3].big, "Can't breed");
  CHECK_STR(facts[3].small, "");
  factsFor(172);
  CHECK_STR(facts[3].big, "Can't breed");
  CHECK_STR(facts[3].small, "2,570 steps to hatch");
  factsFor(793);
  CHECK_STR(facts[3].small, "");             // can't breed, and isn't a baby
}

TEST(anatomyDitto) {
  factsFor(132);
  CHECK_STR(facts[3].big, "Any partner");
  CHECK_STR(facts[3].small, "almost every Pok\x80mon");
}

TEST(averageText) {
  Pokemon& p = load(25);
  char text[64];
  averageLine(p.forms[0], text, sizeof(text));
  CHECK_STR(text, "AVERAGE  0.4 m (1'4\") \x85 6.0 kg (13.2 lb)");
  load(1);
  averageLine(load(1).forms[0], text, sizeof(text));
  CHECK_STR(text, "AVERAGE  0.7 m (2'4\") \x85 6.9 kg (15.2 lb)");
}

TEST(trainerRole) {
  Trainer red = { "Red", "Kanto Champion", "Kanto", "Game" };
  Trainer brock = { "Brock", "Pewter Gym Leader", "Kanto", "Game" };
  Trainer ash = { "Ash", "Anime hero", "", "Anime" };
  char text[64];
  CHECK_STR(trainerRole(red, text, sizeof(text)), "Kanto Champion");
  CHECK_STR(trainerRole(brock, text, sizeof(text)), "Kanto \x85 Pewter Gym Leader");
  CHECK_STR(trainerRole(ash, text, sizeof(text)), "Anime hero");
}

TEST(moreHasTwoTabs) {
  CHECK_EQ(MORE_COUNT, 2);
  CHECK_STR(MORE_NAMES[0], "TRAINERS");
  CHECK_STR(MORE_NAMES[1], "ANIME");
  openPokemon(findInDex(1));
  openPage(PAGE_ANATOMY);
  CHECK_EQ(subPageCount(), 3);              // the size chart, then three facts at a time
}

// ===================== HABITATS =====================

static void openOnCard(int id) {
  FOLDER = "data/pokeaday";
  loadIndex();
  loadHabitats();
  openPokemon(findInDex(id));
}

TEST(habitatCounts) {
  openOnCard(1);
  int zero = findBiome("area-zero");
  openHabitat(zero);
  CHECK_EQ(habitat, zero);
  int seenHere = 0;
  for (int i = 0; i < biomes[zero].count; i++) seenHere += wasSeen(biomes[zero].members[i].id);
  CHECK_EQ(habitatSeen(zero), seenHere);
  CHECK_EQ(biomes[zero].count, 20);
  closeHabitat();
  CHECK_EQ(habitat, -1);
}

TEST(habitatPaging) {
  openOnCard(1);
  int grass = findBiome("grassland");
  openHabitat(grass);
  int screens = (biomes[grass].count + HABITAT_PER_SCREEN - 1) / HABITAT_PER_SCREEN;
  CHECK(screens > 10);
  CHECK_EQ(subPageCount(), screens);
  turnPage(-1);                              // from the first screenful back to the last
  CHECK_EQ(habitatScreen, screens - 1);
  turnPage(1);
  CHECK_EQ(habitatScreen, 0);
  closeHabitat();
}

TEST(habitatCursorMoves) {
  openOnCard(1);
  openHabitat(findBiome("grassland"));
  CHECK_EQ(habitatCursor, 0);
  moveHabitatCursor(1, 0);
  CHECK_EQ(habitatCursor, 1);
  moveHabitatCursor(0, 1);                   // down a row: 5 along
  CHECK_EQ(habitatCursor, 6);
  moveHabitatCursor(0, 1);                   // off the bottom: the next screenful
  CHECK_EQ(habitatScreen, 1);
  CHECK_EQ(habitatCursor, HABITAT_PER_SCREEN + 1);
  closeHabitat();
}

TEST(habitatOpensForm) {
  openOnCard(1);
  int found = -1, member = -1;
  for (int b = 0; b < biomeCount && found < 0; b++)
    for (int i = 0; i < biomes[b].count; i++)
      if (biomes[b].members[i].key == 10103) { found = b; member = i; break; }
  CHECK(found >= 0);
  openHabitat(found);
  chooseMember(member);
  CHECK_EQ(habitat, -1);
  CHECK_EQ(pokemon.id, 37);
  CHECK_EQ(currentForm().key, 10103);
}

TEST(memberNotOnCardDoesNothing) {
  openOnCard(1);
  int grass = findBiome("grassland");
  openHabitat(grass);
  int missing = -1;
  for (int i = 0; i < biomes[grass].count; i++)
    if (findInDex(biomes[grass].members[i].id) < 0) { missing = i; break; }
  CHECK(missing >= 0);                       // the test card has only a few Pokemon
  chooseMember(missing);
  CHECK_EQ(habitat, grass);                  // still open
  closeHabitat();
}

TEST(livesInChips) {
  openOnCard(984);
  int found[2];
  CHECK_EQ(livesInBiomes(found), 1);
  CHECK_STR(biomes[found[0]].name, "Area Zero");
  openOnCard(1);
  CHECK_EQ(livesInBiomes(found), 2);         // Bulbasaur: grassland and forest
}

TEST(noHabitatsFile) {
  openOnCard(984);
  biomeCount = 0;                            // like an old card
  int found[2];
  CHECK_EQ(livesInBiomes(found), 0);
  openHabitat(0);
  CHECK_EQ(habitat, -1);                     // nothing to open
  loadHabitats();
}

// ===================== CRIES =====================

extern uint32_t lastSoundBytes;
extern uint32_t fakeFrames;
extern int lastSoundRate, lastSoundVolume;

// Writes a pack with one sound for each key, "bytes" long
static void writeCryPack(const char* path, std::initializer_list<std::pair<uint32_t, uint32_t>> items) {
  FILE* f = fopen(path, "wb");
  uint32_t count = items.size(), start = 8 + 12 * count;
  fwrite("PAD1", 1, 4, f);
  fwrite(&count, 4, 1, f);
  for (auto& item : items) {
    uint32_t row[3] = { item.first, start, item.second };
    fwrite(row, 4, 3, f);
    start += item.second;
  }
  for (auto& item : items) for (uint32_t i = 0; i < item.second; i++) fputc(i & 0x7F, f);
  fclose(f);
}

// A card with Vulpix's cry (100 bytes) but none for Alolan Vulpix, and a Game Boy cry only for #1
static void useCryCard(bool withOld) {
  system("rm -rf out/crycard && mkdir -p out/crycard/pokeaday/cries out/crycard/pokeaday/cries_old");
  writeCryPack("out/crycard/pokeaday/cries/00.pak", { { 1, 80 }, { 37, 100 } });
  if (withOld) writeCryPack("out/crycard/pokeaday/cries_old/00.pak", { { 1, 60 } });
  FOLDER = "out/crycard/pokeaday";
  settings = Settings();
  stopSound();
}

TEST(cryFallsBack) {
  useCryCard(true);
  CHECK(playCry(37, 10103));                 // no cry for the form: the Pokemon's
  CHECK_EQ(lastSoundBytes, 100);
  CHECK_EQ(lastSoundRate, CRY_RATE);
  CHECK(!playCry(50, 50));                   // none at all
}

TEST(oldCries) {
  useCryCard(true);
  settings.oldCries = true;
  CHECK(playCry(1, 1));
  CHECK_EQ(lastSoundBytes, 60);              // the Game Boy one
  CHECK(playCry(37, 37));
  CHECK_EQ(lastSoundBytes, 100);             // no Game Boy one: the new one
  useCryCard(false);
  settings.oldCries = true;
  CHECK(playCry(1, 1));
  CHECK_EQ(lastSoundBytes, 80);              // no Game Boy cries on the card at all
}

TEST(criesOffMeansQuietOnOpen) {
  useCryCard(true);
  pokemon.id = 37;
  pokemon.forms.count = 0;
  settings.cries = false;
  cryOnOpen();
  CHECK_EQ(lastSoundBytes, 0);
  settings.cries = true;
  cryOnOpen();
  CHECK_EQ(lastSoundBytes, 100);
}

TEST(volumeUsed) {
  useCryCard(true);
  settings.volume = 30;
  playCry(37, 37);
  CHECK_EQ(lastSoundVolume, 30);
  settings = Settings();
  FOLDER = "data/pokeaday";
}

// ===================== MOVING SPRITES =====================

TEST(frameTiming) {
  static const uint16_t steps[] = { 0, 100, 1, 100, 2, 200 };
  Animation a;
  a.steps = 3;
  a.sequence = steps;
  a.totalMs = 400;
  CHECK_EQ(frameAt(a, 0), 0);
  CHECK_EQ(frameAt(a, 150), 1);
  CHECK_EQ(frameAt(a, 250), 2);
  CHECK_EQ(frameAt(a, 450), 0);              // round again
}

// make data adds a red, green, blue 8 x 10 animation for #1 (see make_fixtures.py)
TEST(animationDecodes) {
  FOLDER = "data/pokeaday";
  Animation a;
  CHECK(loadAnimation(a, 1, 1, false));
  CHECK_EQ(a.frames, 3);
  CHECK_EQ(a.steps, 3);
  CHECK_EQ(a.side, 10);
  CHECK_EQ(a.totalMs, 400);
  static uint8_t pixels[96 * 96];
  CHECK(decodeFrame(a, 1, pixels));
  int drawn = 0;
  for (int i = 0; i < a.side * a.side; i++) drawn += pixels[i] != 0;
  CHECK_EQ(drawn, 80);                        // the whole 8 x 10
  CHECK_EQ(a.palette[pixels[10 * 9 + 5]], COLOR(0x00FF00));      // frame 1 is green
  CHECK(!loadAnimation(a, 1, 1, true));       // no shiny one
  CHECK_EQ(a.frames, 0);
  freeAnimation(a);
}

TEST(noAnimFallsBack) {
  openOnCard(1025);
  settings.style = 1;                         // PIXEL
  settings.moving = true;
  loadCurrentPicture();
  CHECK_EQ(animation.frames, 0);              // nothing moving for #1025: the still one
  openOnCard(1);
  loadCurrentPicture();
  CHECK_EQ(animation.frames, 3);
  settings.moving = false;
  loadCurrentPicture();
  CHECK_EQ(animation.frames, 0);
  settings = Settings();
}

TEST(bigSpriteStaysInArt) {
  for (int side : { 10, 60, 90, 91, 96 }) {
    int x, y, size;
    animationBox(side, &x, &y, &size);
    CHECK(y >= ART_Y);                        // not in the header
    CHECK(y + size <= ART_Y + ART_H);         // not in the name bar
    CHECK(x >= 0 && x + size <= SCREEN_W);
  }
}

// A new frame of a moving sprite redraws only the picture area, the same as a full redraw would
TEST(animationRedrawsOnlyArt) {
  openOnCard(1);
  settings.style = 1;
  settings.moving = true;
  loadCurrentPicture();
  CHECK_EQ(animation.frames, 3);
  fakeFrames = 0;
  drawTopScreen();
  topChanged = artChanged = false;
  topCanvas[5 * SCREEN_W + 100] = 0x8123;                 // marks in the header and the name bar
  topCanvas[(NAME_Y + 10) * SCREEN_W + 100] = 0x8456;
  fakeFrames = 9;                                          // 150 ms: the next picture
  animationTick();
  CHECK(artChanged);
  CHECK(!topChanged);
  drawArt();
  CHECK_EQ(topCanvas[5 * SCREEN_W + 100], 0x8123);
  CHECK_EQ(topCanvas[(NAME_Y + 10) * SCREEN_W + 100], 0x8456);
  static uint16_t art[SCREEN_W * ART_H];
  memcpy(art, topCanvas + ART_Y * SCREEN_W, sizeof(art));
  drawTopScreen();                                         // a full redraw of the same moment
  CHECK(memcmp(art, topCanvas + ART_Y * SCREEN_W, sizeof(art)) == 0);
  settings = Settings();
  fakeFrames = 0;
}

int main() {
  return runAll();
}
