// test_core.cpp - tests of the app's own code, run on a PC: make -C tests test
#include <initializer_list>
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

int main() {
  return runAll();
}
