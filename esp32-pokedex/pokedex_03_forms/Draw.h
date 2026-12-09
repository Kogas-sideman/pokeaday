/*
  Draw.h - boxes, circles, text and pictures, all with smooth edges.

  Everything is drawn into "canvas" (from Screen.h) and shows up at the next showScreen().
*/
#pragma once

#include <vector>
#include "Screen.h"
#include "Assets.h"

// Turns a web color like 0xC0392B into the screen's 16-bit format
#define COLOR(rgb) \
  (uint16_t)((((rgb) >> 8) & 0xF800) | (((rgb) >> 5) & 0x07E0) | (((rgb) >> 3) & 0x001F))

// ===================== COLORS =====================

// Mixes two colors. amount goes from 0 (all "under") to 32 (all "over").
// Spreading the bits out lets one multiplication do red, green and blue together.
inline uint16_t mix(uint16_t under, uint16_t over, int amount) {
  const uint32_t MASK = 0x07E0F81F;
  uint32_t u = (under | (uint32_t)under << 16) & MASK;
  uint32_t o = (over | (uint32_t)over << 16) & MASK;
  uint32_t mixed = ((((o - u) * (uint32_t)amount) >> 5) + u) & MASK;
  return (uint16_t)(mixed | mixed >> 16);
}

inline int redOf(uint16_t c) { return (c >> 11) * 255 / 31; }
inline int greenOf(uint16_t c) { return ((c >> 5) & 0x3F) * 255 / 63; }
inline int blueOf(uint16_t c) { return (c & 0x1F) * 255 / 31; }

inline uint16_t fromRgb(int red, int green, int blue) {
  return (uint16_t)((red >> 3) << 11 | (green >> 2) << 5 | (blue >> 3));
}

// The screen can't show very small steps between colors, so a smooth shade would have stripes.
// Nudging neighbouring pixels up by different amounts hides them.
inline uint16_t smoothColor(int red, int green, int blue, int x, int y) {
  static const uint8_t NUDGE[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
  int n = NUDGE[y & 3][x & 3];
  return fromRgb(min(255, red + n / 2), min(255, green + n / 4), min(255, blue + n / 2));
}

// Makes a color light enough to read on a dark background
uint16_t readable(uint16_t color) {
  for (int i = 0; i < 8; i++) {
    if (redOf(color) * 3 + greenOf(color) * 6 + blueOf(color) >= 1150) break;
    color = mix(color, 0xFFFF, 6);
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
  for (int row = y; row < y + h; row++) {
    for (int column = x; column < x + w; column++) drawPixel(column, row, color, solid);
  }
}

// A circle with a smooth edge. Takes decimals, so it can sit exactly between two pixels.
void fillCircle(float centerX, float centerY, float radius, uint16_t color, int solid = 32) {
  for (int y = (int)(centerY - radius); y <= (int)(centerY + radius) + 1; y++) {
    for (int x = (int)(centerX - radius); x <= (int)(centerX + radius) + 1; x++) {
      float dx = x - centerX, dy = y - centerY;
      float inside = radius + 0.5f - sqrtf(dx * dx + dy * dy);      // how far inside the edge
      if (inside > 0) drawPixel(x, y, color, (int)(min(inside, 1.0f) * solid));
    }
  }
}

// A box with rounded corners
void fillRound(int x, int y, int w, int h, int radius, uint16_t color, int solid = 32) {
  for (int row = 0; row < h; row++) {
    // How far into a corner's square are we? Zero means we aren't.
    float dy = max(0.0f, max(radius - 0.5f - row, row - (h - radius - 0.5f)));
    for (int column = 0; column < w; column++) {
      int amount = solid;
      if (dy > 0 && (column < radius || column >= w - radius)) {
        float dx = max(radius - 0.5f - column, column - (w - radius - 0.5f));
        float inside = radius + 0.5f - sqrtf(dx * dx + dy * dy);
        if (inside <= 0) continue;
        amount = (int)(min(inside, 1.0f) * solid);
      }
      drawPixel(x + column, y + row, color, amount);
    }
  }
}

// The same with a thin border
void drawBox(int x, int y, int w, int h, int radius, uint16_t fill, uint16_t border) {
  fillRound(x, y, w, h, radius, border);
  fillRound(x + 1, y + 1, w - 2, h - 2, max(1, radius - 1), fill);
}

// ===================== TEXT =====================

inline int textWidth(const String& text, const Font& font, int spacing = 0) {
  return text.length() ? (int)text.length() * (font.w + spacing) - spacing : 0;
}

// Draws text and returns the x where it ended. spacing is extra room between the letters.
int drawText(const String& text, int x, int y, const Font& font, uint16_t color, int spacing = 0) {
  const int rowBytes = (font.w + 1) / 2;
  for (int i = 0; i < (int)text.length(); i++) {
    uint8_t code = (uint8_t)text[i];
    int letter = '?' - 32;
    if (code >= 32 && code < 127) letter = code - 32;
    else if (code >= 128 && code < 133) letter = 95 + code - 128;     // accents and signs, see DexData.h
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

void drawCentered(const String& text, int centerX, int y, const Font& font, uint16_t color, int spacing = 0) {
  drawText(text, centerX - textWidth(text, font, spacing) / 2, y, font, color, spacing);
}

void drawRight(const String& text, int rightX, int y, const Font& font, uint16_t color, int spacing = 0) {
  drawText(text, rightX - textWidth(text, font, spacing), y, font, color, spacing);
}

// Capital letters, including the e with an accent
String capitals(String text) {
  text.toUpperCase();
  text.replace("\x80", "\x81");
  return text;
}

// Breaks text into lines of at most maxChars, without cutting words in half
std::vector<String> wrapText(const String& text, int maxChars) {
  std::vector<String> lines;
  int start = 0;
  int length = text.length();
  while (start < length) {
    int end = start + maxChars;
    if (end >= length) {
      end = length;
    } else {
      int space = end;
      while (space > start && text[space] != ' ') space--;
      if (space > start) end = space;       // otherwise one huge word: cut it
    }
    lines.push_back(text.substring(start, end));
    start = end;
    while (start < length && text[start] == ' ') start++;
  }
  return lines;
}

// Draws text over several lines and returns the next free y
int drawLines(const std::vector<String>& lines, int x, int y, const Font& font, int lineHeight, uint16_t color) {
  for (const String& line : lines) {
    drawText(line, x, y, font, color);
    y += lineHeight;
  }
  return y;
}

// ===================== PICTURES =====================

// A square picture. Files on the card hold all the colors first, then how solid each pixel is.
struct Picture {
  int size = 0;
  uint16_t* color = nullptr;
  uint8_t* solid = nullptr;               // 0 to 15, two pixels in each byte
  bool ok = false;                        // was it loaded?
  int left = 0, top = 0, right = 0, bottom = 0;     // the part that isn't empty

  size_t bytes() const { return size * size * 2 + size * size / 2; }

  bool makeRoom(int newSize) {
    size = newSize;
    color = (uint16_t*)ps_malloc(bytes());
    solid = (uint8_t*)(color + size * size);
    return color != nullptr;
  }
  int solidAt(int x, int y) const {
    int i = y * size + x;
    return (solid[i / 2] >> (i % 2 * 4)) & 15;
  }
  void findEdges() {
    left = top = size;
    right = bottom = 0;
    for (int y = 0; y < size; y++) {
      for (int x = 0; x < size; x++) {
        if (solidAt(x, y) < 4) continue;
        left = min(left, x);
        right = max(right, x + 1);
        top = min(top, y);
        bottom = max(bottom, y + 1);
      }
    }
    if (right <= left) left = top = 0, right = bottom = size;       // completely empty
  }
};

// Draws part of a picture at any size. When it's shrunk, each pixel is the average of the
// ones it replaces, so it stays smooth.
void drawPicture(const Picture& p, int fromX, int fromY, int fromW, int fromH, int x, int y, int w, int h) {
  for (int row = 0; row < h; row++) {
    int y1 = fromY + row * fromH / h;
    int y2 = max(y1 + 1, fromY + (row + 1) * fromH / h);
    for (int column = 0; column < w; column++) {
      int x1 = fromX + column * fromW / w;
      int x2 = max(x1 + 1, fromX + (column + 1) * fromW / w);
      int red = 0, green = 0, blue = 0, solid = 0;
      for (int sy = y1; sy < y2; sy++) {
        for (int sx = x1; sx < x2; sx++) {
          int amount = p.solidAt(sx, sy);
          if (!amount) continue;
          uint16_t c = p.color[sy * p.size + sx];
          red += (c >> 11) * amount;
          green += ((c >> 5) & 0x3F) * amount;
          blue += (c & 0x1F) * amount;
          solid += amount;
        }
      }
      if (!solid) continue;
      uint16_t average = (uint16_t)((red / solid) << 11 | (green / solid) << 5 | (blue / solid));
      int pixels = (x2 - x1) * (y2 - y1);
      drawPixel(x + column, y + row, average, solid * 32 / (pixels * 15));
    }
  }
}

// Draws a whole picture in a square
void drawPicture(const Picture& p, int x, int y, int size) {
  if (p.ok) drawPicture(p, 0, 0, p.size, p.size, x, y, size, size);
}

void drawIcon(const Icon& icon, int x, int y, int w, int h, uint16_t color) {
  const int rowBytes = (icon.w + 1) / 2;
  for (int row = 0; row < h; row++) {
    int y1 = row * icon.h / h;
    int y2 = max(y1 + 1, (row + 1) * icon.h / h);
    for (int column = 0; column < w; column++) {
      int x1 = column * icon.w / w;
      int x2 = max(x1 + 1, (column + 1) * icon.w / w);
      int solid = 0;
      for (int sy = y1; sy < y2; sy++) {
        for (int sx = x1; sx < x2; sx++) solid += (icon.data[sy * rowBytes + sx / 2] >> (sx % 2 * 4)) & 15;
      }
      if (solid) drawPixel(x + column, y + row, color, solid * 32 / ((x2 - x1) * (y2 - y1) * 15));
    }
  }
}

void drawIcon(const Icon& icon, int x, int y, uint16_t color) {
  drawIcon(icon, x, y, icon.w, icon.h, color);
}
