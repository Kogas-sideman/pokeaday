/*
  Draw.h - boxes, circles, text and pictures, all with smooth edges.

  This is the ESP32 version's Draw.h, changed for the DSi:
    - There are two screens, so everything is drawn on "canvas", which points at one of them.
    - DSi colors have 5 bits each of red, green and blue, with red in the lowest bits.
    - Text is plain C text (const char*) instead of Arduino's String.
*/
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "Assets.h"

const int SCREEN_W = 256;
const int SCREEN_H = 192;

// We draw here first, in normal memory, then main.cpp copies it to the real screens.
// That way you never see a half-finished page. (The copying needs them to start at a multiple of 32.)
alignas(32) uint16_t topCanvas[SCREEN_W * SCREEN_H];
alignas(32) uint16_t bottomCanvas[SCREEN_W * SCREEN_H];
uint16_t* canvas = topCanvas;             // where drawing goes right now

// Turns a web color like 0xC0392B into the DSi's format. The top bit means "show this pixel".
#define COLOR(rgb) \
  (uint16_t)(0x8000 | (((rgb) >> 19) & 0x1F) | ((((rgb) >> 11) & 0x1F) << 5) | ((((rgb) >> 3) & 0x1F) << 10))
const uint16_t COLOR_WHITE = 0xFFFF;

inline int smaller(int a, int b) { return a < b ? a : b; }
inline int larger(int a, int b) { return a > b ? a : b; }
inline int limit(int value, int low, int high) { return value < low ? low : value > high ? high : value; }

// ===================== COLORS =====================

// Mixes two colors. amount goes from 0 (all "under") to 32 (all "over").
// Spreading the bits out lets one multiplication do red, green and blue together.
inline uint16_t mix(uint16_t under, uint16_t over, int amount) {
  const uint32_t MASK = 0x03E07C1F;
  uint32_t u = (under | (uint32_t)under << 16) & MASK;
  uint32_t o = (over | (uint32_t)over << 16) & MASK;
  uint32_t mixed = ((((o - u) * (uint32_t)amount) >> 5) + u) & MASK;
  return (uint16_t)(0x8000 | mixed | mixed >> 16);
}

inline int redOf(uint16_t c) { return (c & 0x1F) * 255 / 31; }
inline int greenOf(uint16_t c) { return ((c >> 5) & 0x1F) * 255 / 31; }
inline int blueOf(uint16_t c) { return ((c >> 10) & 0x1F) * 255 / 31; }

inline uint16_t fromRgb(int red, int green, int blue) {
  return (uint16_t)(0x8000 | red >> 3 | (green >> 3) << 5 | (blue >> 3) << 10);
}

// The screen can't show very small steps between colors, so a smooth shade would have stripes.
// Nudging neighbouring pixels up by different amounts hides them.
inline uint16_t smoothColor(int red, int green, int blue, int x, int y) {
  static const uint8_t NUDGE[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } };
  int n = NUDGE[y & 3][x & 3];
  return fromRgb(smaller(255, red + n), smaller(255, green + n), smaller(255, blue + n));
}

// Makes a color light enough to read on a dark background
uint16_t readable(uint16_t color) {
  for (int i = 0; i < 8; i++) {
    if (redOf(color) * 3 + greenOf(color) * 6 + blueOf(color) >= 1150) break;
    color = mix(color, COLOR_WHITE, 6);
  }
  return color;
}

// hue: 0 is red, 60 yellow, 120 green
uint16_t fromHue(int hue, int brightness) {
  int low = brightness * 3 / 10;
  int range = brightness - low;
  int red = hue <= 60 ? brightness : low + range * (120 - hue) / 60;
  int green = hue >= 60 ? brightness : low + range * hue / 60;
  return fromRgb(red, green, low);
}

// ===================== SHAPES =====================

// Draws one pixel. solid goes from 0 (see-through) to 32.
inline void drawPixel(int x, int y, uint16_t color, int solid = 32) {
  if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H || solid <= 0) return;
  uint16_t& pixel = canvas[y * SCREEN_W + x];
  pixel = solid >= 32 ? color : mix(pixel, color, solid);
}

void fillRect(int x, int y, int w, int h, uint16_t color, int solid = 32) {
  int right = smaller(SCREEN_W, x + w), bottom = smaller(SCREEN_H, y + h);
  for (int row = larger(0, y); row < bottom; row++) {
    uint16_t* line = canvas + row * SCREEN_W;
    for (int column = larger(0, x); column < right; column++) {
      line[column] = solid >= 32 ? color : mix(line[column], color, solid);
    }
  }
}

// How solid a pixel at this distance from a circle's middle is, from 0 to "solid"
inline int edge(float dx, float dy, float radius, int solid) {
  float inside = radius + 0.5f - sqrtf(dx * dx + dy * dy);
  if (inside <= 0) return 0;
  return inside >= 1 ? solid : (int)(inside * solid);
}

// A circle with a smooth edge. Takes decimals, so it can sit exactly between two pixels.
void fillCircle(float centerX, float centerY, float radius, uint16_t color, int solid = 32) {
  for (int y = (int)(centerY - radius); y <= (int)(centerY + radius) + 1; y++) {
    for (int x = (int)(centerX - radius); x <= (int)(centerX + radius) + 1; x++) {
      drawPixel(x, y, color, edge(x - centerX, y - centerY, radius, solid));
    }
  }
}

// A box with rounded corners
void fillRound(int x, int y, int w, int h, int radius, uint16_t color, int solid = 32) {
  fillRect(x, y + radius, w, h - 2 * radius, color, solid);             // the middle
  fillRect(x + radius, y, w - 2 * radius, radius, color, solid);        // between the top corners
  fillRect(x + radius, y + h - radius, w - 2 * radius, radius, color, solid);
  for (int row = 0; row < radius; row++) {
    for (int column = 0; column < radius; column++) {
      int amount = edge(radius - 0.5f - column, radius - 0.5f - row, radius, solid);
      drawPixel(x + column, y + row, color, amount);                    // all four corners at once
      drawPixel(x + w - 1 - column, y + row, color, amount);
      drawPixel(x + column, y + h - 1 - row, color, amount);
      drawPixel(x + w - 1 - column, y + h - 1 - row, color, amount);
    }
  }
}

// The same with a thin border
void drawBox(int x, int y, int w, int h, int radius, uint16_t fill, uint16_t border) {
  fillRound(x, y, w, h, radius, border);
  fillRound(x + 1, y + 1, w - 2, h - 2, larger(1, radius - 1), fill);
}

// ===================== TEXT =====================

inline int textWidth(const char* text, const Font& font, int spacing = 0) {
  int length = strlen(text);
  return length ? length * (font.w + spacing) - spacing : 0;
}

// Draws text and returns the x where it ended. spacing is extra room between the letters.
// maxLetters is for drawing only the start of a text.
int drawText(const char* text, int x, int y, const Font& font, uint16_t color, int spacing = 0, int maxLetters = 999) {
  const int rowBytes = (font.w + 1) / 2;
  for (int i = 0; text[i] && i < maxLetters; i++) {
    uint8_t code = (uint8_t)text[i];
    int letter = '?' - 32;
    if (code >= 32 && code < 127) letter = code - 32;
    else if (code >= 128 && code < 134) letter = 95 + code - 128;       // accents and signs, see build_dsi.py
    const uint8_t* data = font.data + letter * rowBytes * font.h;
    for (int row = 0; row < font.h; row++) {
      for (int column = 0; column < font.w; column++) {
        int solid = (data[row * rowBytes + column / 2] >> (column % 2 * 4)) & 15;
        if (solid) drawPixel(x + column, y + row, color, solid * 32 / 15);
      }
    }
    x += font.w + spacing;
  }
  return x - spacing;
}

void drawCentered(const char* text, int centerX, int y, const Font& font, uint16_t color, int spacing = 0) {
  drawText(text, centerX - textWidth(text, font, spacing) / 2, y, font, color, spacing);
}

void drawRight(const char* text, int rightX, int y, const Font& font, uint16_t color, int spacing = 0) {
  drawText(text, rightX - textWidth(text, font, spacing), y, font, color, spacing);
}

// Copies text in capital letters, including the e with an accent. "size" is the room in "result".
void capitals(const char* text, char* result, int size) {
  int i = 0;
  for (; text[i] && i < size - 1; i++) {
    char c = text[i];
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c == '\x80') c = '\x81';
    result[i] = c;
  }
  result[i] = '\0';
}

// How many letters of "text" fit on a line of maxChars, without cutting a word in half?
int lineLength(const char* text, int maxChars) {
  int length = strlen(text);
  if (length <= maxChars) return length;
  for (int space = maxChars; space > 0; space--) {
    if (text[space] == ' ') return space;
  }
  return maxChars;                        // one huge word: cut it
}

// Draws text over as many lines as it needs, and returns how many. With draw = false it only counts.
int drawWrapped(const char* text, int x, int y, int maxChars, const Font& font, int lineHeight,
                uint16_t color, bool draw = true, bool centered = false) {
  int lines = 0;
  while (*text) {
    int length = lineLength(text, maxChars);
    if (draw) {
      int left = centered ? x - length * font.w / 2 : x;
      drawText(text, left, y + lines * lineHeight, font, color, 0, length);
    }
    lines++;
    text += length;
    while (*text == ' ') text++;
  }
  return lines;
}

int countLines(const char* text, int maxChars) {
  return drawWrapped(text, 0, 0, maxChars, FONT_TINY, 0, 0, false);
}

// ===================== PICTURES =====================

// A square picture, laid out exactly as in the files that build_dsi.py makes
struct Picture {
  static const int MAX_SIZE = 144;
  uint16_t size, left, top, right, bottom, unused[3];       // left...bottom: the part that isn't empty
  uint16_t colors[256];
  uint8_t pixels[MAX_SIZE * MAX_SIZE * 3 / 2];               // color numbers, then how solid (0 to 15)

  uint16_t colorAt(int x, int y) const { return colors[pixels[y * size + x]]; }
  int solidAt(int x, int y) const {
    int i = y * size + x;
    return (pixels[size * size + i / 2] >> (i % 2 * 4)) & 15;
  }
};

// Draws part of a picture at any size. When it's shrunk, each pixel is the average of the
// ones it replaces, so it stays smooth. With silhouette, it's filled with that color instead.
void drawPicture(const Picture& p, int fromX, int fromY, int fromW, int fromH,
                 int x, int y, int w, int h, uint16_t silhouette = 0) {
  for (int row = 0; row < h; row++) {
    int y1 = fromY + row * fromH / h;
    int y2 = larger(y1 + 1, fromY + (row + 1) * fromH / h);
    for (int column = 0; column < w; column++) {
      int x1 = fromX + column * fromW / w;
      int x2 = larger(x1 + 1, fromX + (column + 1) * fromW / w);
      int red = 0, green = 0, blue = 0, solid = 0;
      for (int sy = y1; sy < y2; sy++) {
        for (int sx = x1; sx < x2; sx++) {
          int amount = p.solidAt(sx, sy);
          if (!amount) continue;
          uint16_t c = p.colorAt(sx, sy);
          red += (c & 0x1F) * amount;
          green += ((c >> 5) & 0x1F) * amount;
          blue += ((c >> 10) & 0x1F) * amount;
          solid += amount;
        }
      }
      if (!solid) continue;
      uint16_t average = silhouette ? silhouette
                         : (uint16_t)(0x8000 | red / solid | (green / solid) << 5 | (blue / solid) << 10);
      drawPixel(x + column, y + row, average, solid * 32 / ((x2 - x1) * (y2 - y1) * 15));
    }
  }
}

// Draws a whole picture in a square
void drawPicture(const Picture& p, int x, int y, int size, uint16_t silhouette = 0) {
  if (p.size) drawPicture(p, 0, 0, p.size, p.size, x, y, size, size, silhouette);
}

void drawIcon(const Icon& icon, int x, int y, int w, int h, uint16_t color) {
  const int rowBytes = (icon.w + 1) / 2;
  for (int row = 0; row < h; row++) {
    int y1 = row * icon.h / h;
    int y2 = larger(y1 + 1, (row + 1) * icon.h / h);
    for (int column = 0; column < w; column++) {
      int x1 = column * icon.w / w;
      int x2 = larger(x1 + 1, (column + 1) * icon.w / w);
      int solid = 0;
      for (int sy = y1; sy < y2; sy++) {
        for (int sx = x1; sx < x2; sx++) solid += (icon.data[sy * rowBytes + sx / 2] >> (sx % 2 * 4)) & 15;
      }
      if (solid) drawPixel(x + column, y + row, color, solid * 32 / ((x2 - x1) * (y2 - y1) * 15));
    }
  }
}
