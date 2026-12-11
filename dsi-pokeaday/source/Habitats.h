/*
  Habitats.h - the biomes and who lives in each, from habitats.txt on the card.

  Each line is "B", the biome's id, its name, then who lives there: a dex number, or number:form key
  for a form that lives there on its own (37:10103 is Alolan Vulpix).
*/
#pragma once
#include "DexData.h"

struct Member {
  int id;                     // dex number
  int key;                    // which form: the same as id for the normal one
};

struct Biome {
  char id[16];                // "area-zero"
  char name[16];              // "Area Zero"
  Member* members;
  int count;
};

const int MAX_BIOMES = 24;
Biome biomes[MAX_BIOMES];
int biomeCount = 0;

// Reads habitats.txt. If it isn't there (an old card), there are no biomes and it returns false.
bool loadHabitats() {
  static Member* memory = nullptr;              // every biome's members, one after another
  free(memory);
  memory = nullptr;
  biomeCount = 0;

  char path[160];
  snprintf(path, sizeof(path), "%s/habitats.txt", FOLDER);
  FILE* file = fopen(path, "rb");
  if (!file) return false;
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);
  char* text = size > 0 ? (char*)malloc(size + 1) : nullptr;
  if (!text) {
    fclose(file);
    return false;
  }
  text[fread(text, 1, size, file)] = '\0';
  fclose(file);

  int room = 1;                                 // a member per comma, plus one per line, is enough
  for (char* c = text; *c; c++) room += (*c == ',' || *c == '\n');
  memory = (Member*)malloc(room * sizeof(Member));
  int used = 0;

  char* rest = text;
  while (*rest && memory && biomeCount < MAX_BIOMES) {
    char* line = nextPiece(rest, '\n');
    if (nextPiece(line, '\t')[0] != 'B') continue;
    Biome& b = biomes[biomeCount++];
    snprintf(b.id, sizeof(b.id), "%s", nextPiece(line, '\t'));
    snprintf(b.name, sizeof(b.name), "%s", nextPiece(line, '\t'));
    b.members = memory + used;
    b.count = 0;
    char* list = nextPiece(line, '\t');
    while (*list && used < room) {
      char* item = nextPiece(list, ',');
      char* id = nextPiece(item, ':');
      Member m;
      m.id = atoi(id);
      m.key = *item ? atoi(item) : m.id;
      if (m.id > 0) {
        b.members[b.count++] = m;
        used++;
      }
    }
  }
  free(text);                                   // the names were copied, so the text isn't needed
  return biomeCount > 0;
}

// Where is this biome in the list? -1 if it isn't there.
int findBiome(const char* id) {
  for (int i = 0; i < biomeCount; i++) {
    if (!strcmp(biomes[i].id, id)) return i;
  }
  return -1;
}

// The biomes a Pokemon lives in, in this form: the form's own, or else the Pokemon's
const char* biomesOf(const Pokemon& p, int formKey) {
  for (int i = 0; i < p.formBiomes.count; i++) {
    if (p.formBiomes[i].key == formKey) return p.formBiomes[i].biomes;
  }
  return p.livesIn ? p.livesIn : "";
}
