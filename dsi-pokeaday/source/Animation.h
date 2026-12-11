/*
  Animation.h - moving pixel sprites, from the "anim" and "anim_s" (shiny) packs. Only the ones up to
  about #649 move; the rest show the still pixel picture. build_dsi.py explains the format ("ANI2").
*/
#pragma once
#include "DexData.h"
#include "Draw.h"

struct Animation {
  uint8_t* data = nullptr;                // the whole thing, as read from the card
  int frames = 0;                         // how many different pictures
  int steps = 0;                          // how many steps in one round (a picture can come back)
  int side = 0;                           // pictures are this many pixels square
  const uint16_t* palette = nullptr;      // 256 colors; color 0 is "nothing"
  const uint16_t* sequence = nullptr;     // for each step: which picture, for how many milliseconds
  const uint32_t* offsets = nullptr;      // where each picture starts in data
  uint32_t totalMs = 0;                   // one round
};

Animation animation;                      // the one on screen, if it's moving

void freeAnimation(Animation& a) {
  free(a.data);
  a = Animation();
}

// Reads one. Returns false (and an empty animation) if the card doesn't have it.
bool loadAnimation(Animation& a, int speciesId, int key, bool shiny) {
  freeAnimation(a);
  void* buffer = nullptr;
  uint32_t size = loadFromPack(shiny ? "anim_s" : "anim", speciesId, key, buffer, 0);
  uint8_t* data = (uint8_t*)buffer;
  if (size < 12 + 512 || memcmp(data, "ANI2", 4) != 0) {
    free(buffer);
    return false;
  }
  const uint16_t* head = (const uint16_t*)(data + 4);
  int frames = head[0], steps = head[1], side = head[2];
  uint32_t tableEnd = 12 + 512 + steps * 4 + frames * 4;
  if (frames < 1 || steps < 1 || side < 1 || side > 96 || tableEnd > size) {
    free(buffer);
    return false;
  }
  a.data = data;
  a.frames = frames;
  a.steps = steps;
  a.side = side;
  a.palette = (const uint16_t*)(data + 12);
  a.sequence = (const uint16_t*)(data + 12 + 512);
  a.offsets = (const uint32_t*)(data + 12 + 512 + steps * 4);
  for (int i = 0; i < steps; i++) a.totalMs += a.sequence[i * 2 + 1];
  return true;
}

// Which picture shows "ms" milliseconds after it started, going round and round
int frameAt(const Animation& a, uint32_t ms) {
  if (a.steps < 1 || a.totalMs == 0) return 0;
  ms %= a.totalMs;
  for (int i = 0; i < a.steps; i++) {
    uint32_t length = a.sequence[i * 2 + 1];
    if (ms < length) return a.sequence[i * 2];
    ms -= length;
  }
  return a.sequence[0];
}

// Unpacks one picture into "out": side x side color numbers. Returns false if it's damaged.
bool decodeFrame(const Animation& a, int frame, uint8_t* out) {
  if (!a.data || frame < 0 || frame >= a.frames) return false;
  memset(out, 0, a.side * a.side);
  const uint8_t* p = a.data + a.offsets[frame];
  for (int y = 0; y < a.side; y++) {
    int pieces = *p++;
    int x = 0;
    for (int i = 0; i < pieces; i++) {
      int skip = *p++, count = *p++;
      x += skip;
      if (x + count > a.side) return false;
      memcpy(out + y * a.side + x, p, count);
      p += count;
      x += count;
    }
  }
  return true;
}

// Draws one picture at (x, y), "size" pixels square, keeping the pixels sharp
void drawAnimation(const Animation& a, int frame, int x, int y, int size) {
  static uint8_t pixels[96 * 96];
  static uint8_t from[160];               // which picture column each screen column shows
  if (size < 1 || size > 160 || !decodeFrame(a, frame, pixels)) return;
  for (int column = 0; column < size; column++) from[column] = column * a.side / size;
  for (int row = 0; row < size; row++) {
    const uint8_t* line = pixels + row * a.side / size * a.side;
    for (int column = 0; column < size; column++) {
      uint8_t n = line[from[column]];
      if (n) drawPixel(x + column, y + row, a.palette[n]);
    }
  }
}
