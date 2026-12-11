/*
  render.cpp - draws both screens on a PC and saves them as PNG files, to look at pages without a DSi.

    out/render <pokeaday folder> <out folder> <dex number> [what to do...]

  What to do, in order:  page=N  sub=N  more=N  form=N  style=N  shiny  region=N  habitat=id  pick  cursor=N  time=ms
  Example:  out/render data/pokeaday out 25 page=1      (Pikachu's STATS)
*/
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "App.h"

extern uint32_t fakeFrames;            // host_hardware.cpp: what frameCount() says

// Writes a canvas as a PNG: a few small blocks, each with a length, a name and a checksum
static void writeBlock(FILE* file, const char* name, const unsigned char* data, uint32_t size) {
  unsigned char length[4] = { (unsigned char)(size >> 24), (unsigned char)(size >> 16), (unsigned char)(size >> 8), (unsigned char)size };
  fwrite(length, 1, 4, file);
  fwrite(name, 1, 4, file);
  if (size) fwrite(data, 1, size, file);
  uLong crc = crc32(0, (const Bytef*)name, 4);
  if (size) crc = crc32(crc, data, size);
  unsigned char sum[4] = { (unsigned char)(crc >> 24), (unsigned char)(crc >> 16), (unsigned char)(crc >> 8), (unsigned char)crc };
  fwrite(sum, 1, 4, file);
}

void savePng(const uint16_t* pixels, const char* path) {
  static unsigned char rows[SCREEN_H * (1 + SCREEN_W * 3)];
  unsigned char* out = rows;
  for (int y = 0; y < SCREEN_H; y++) {
    *out++ = 0;                           // no filter on this row
    for (int x = 0; x < SCREEN_W; x++) {
      uint16_t c = pixels[y * SCREEN_W + x];
      *out++ = (unsigned char)redOf(c);
      *out++ = (unsigned char)greenOf(c);
      *out++ = (unsigned char)blueOf(c);
    }
  }
  static unsigned char packed[sizeof(rows) + 1024];
  uLongf packedSize = sizeof(packed);
  compress2(packed, &packedSize, rows, sizeof(rows), 6);

  FILE* file = fopen(path, "wb");
  if (!file) return;
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, file);
  unsigned char header[13] = { 0, 0, SCREEN_W >> 8, SCREEN_W & 0xFF, 0, 0, SCREEN_H >> 8, SCREEN_H & 0xFF, 8, 2, 0, 0, 0 };
  writeBlock(file, "IHDR", header, 13);
  writeBlock(file, "IDAT", packed, (uint32_t)packedSize);
  writeBlock(file, "IEND", nullptr, 0);
  fclose(file);
}

int main(int argc, char** argv) {
  if (argc < 4) {
    printf("out/render <pokeaday folder> <out folder> <dex number> [page=N sub=N more=N form=N style=N shiny]\n");
    return 2;
  }
  FOLDER = argv[1];
  if (!loadIndex()) {
    printf("No index.csv in %s\n", FOLDER);
    return 1;
  }
  loadSeen();
  loadSettings();
  loadHabitats();
  updateClock({ 2026, 12, 11 }, 12, 0, 0);
  int position = findInDex(atoi(argv[3]));
  if (position < 0) {
    printf("#%s isn't in %s\n", argv[3], FOLDER);
    return 1;
  }
  openPokemon(position);
  for (int i = 4; i < argc; i++) {
    const char* a = argv[i];
    if (!strncmp(a, "page=", 5)) openPage(atoi(a + 5));
    else if (!strncmp(a, "sub=", 4)) subPage = atoi(a + 4);
    else if (!strncmp(a, "more=", 5)) openMoreView(atoi(a + 5));
    else if (!strncmp(a, "form=", 5)) chooseForm(atoi(a + 5));
    else if (!strncmp(a, "style=", 6)) chooseStyle(atoi(a + 6));
    else if (!strcmp(a, "shiny")) toggleShiny();
    else if (!strncmp(a, "region=", 7)) settings.region = atoi(a + 7);
    else if (!strncmp(a, "habitat=", 8)) openHabitat(findBiome(a + 8));
    else if (!strncmp(a, "time=", 5)) fakeFrames = (uint32_t)atoi(a + 5) * 3 / 50;      // in milliseconds
    else if (!strcmp(a, "pick")) pickingBiome = true;
    else if (!strncmp(a, "cursor=", 7)) moveHabitatCursor(atoi(a + 7), 0);
    else printf("Don't know \"%s\"\n", a);
  }
  drawTopScreen();
  drawBottomScreen();
  char path[512];
  snprintf(path, sizeof(path), "%s/top.png", argv[2]);
  savePng(topCanvas, path);
  snprintf(path, sizeof(path), "%s/bottom.png", argv[2]);
  savePng(bottomCanvas, path);
  return 0;
}
