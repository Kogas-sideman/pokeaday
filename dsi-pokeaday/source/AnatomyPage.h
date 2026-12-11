/*
  AnatomyPage.h - the ANATOMY tab, with the same facts and words as the Windows version:

    1  the size chart, next to a person, and its average height and weight
    2  BODY, GENDER, EGG GROUPS
    3  HATCHING, GROWTH, CATCH RATE

  The letters \x82, \x83 and \x85 in the texts are the female sign, the male sign and a middle dot
  (see make_assets_dsi.py).
*/
#pragma once

#define FEMALE "\x82"
#define MALE "\x83"
#define DOT "\x85"

struct Fact {
  char title[16];
  char big[32];
  char small[40];
};

const int FACTS_PER_PAGE = 3;

// 1059860 -> "1,059,860"
const char* withCommas(long number, char* text, int size) {
  char digits[24];
  int length = snprintf(digits, sizeof(digits), "%ld", number);
  int out = 0;
  for (int i = 0; i < length && out < size - 1; i++) {
    if (i > 0 && (length - i) % 3 == 0 && out < size - 1) text[out++] = ',';
    if (out < size - 1) text[out++] = digits[i];
  }
  text[out] = '\0';
  return text;
}

// The experience points to reach level 100 for each way of growing
long expToHundred(const char* growth) {
  static const struct { const char* name; long exp; } GROWTH[] = {
    { "Erratic", 600000 }, { "Fast", 800000 }, { "Medium Fast", 1000000 },
    { "Medium Slow", 1059860 }, { "Slow", 1250000 }, { "Fluctuating", 1640000 },
  };
  for (const auto& g : GROWTH) {
    if (!strcmp(growth, g.name)) return g.exp;
  }
  return 0;
}

const char* catchWords(int rate) {
  return rate >= 200 ? "Easy to catch" : rate >= 100 ? "Fairly easy" : rate >= 46 ? "Fairly hard"
       : rate >= 4 ? "Hard to catch" : "Very hard to catch";
}

bool hasEggGroup(const Anatomy& a, const char* group) {
  char item[24];
  for (int i = 0; itemOf(a.eggGroups, i, item, sizeof(item)); i++) {
    if (!strcmp(item, group)) return true;
  }
  return false;
}

// 12.5 -> "12.5", 50.0 -> "50" (like Windows shows them)
const char* percent(int eighths, char* text, int size) {
  int tenths = eighths * 125;             // 12.5% is 125 tenths of a percent
  if (tenths % 10 == 0) snprintf(text, size, "%d", tenths / 10);
  else snprintf(text, size, "%d.%d", tenths / 10, tenths % 10);
  return text;
}

void setFact(Fact& f, const char* title, const char* big, const char* small) {
  snprintf(f.title, sizeof(f.title), "%s", title);
  snprintf(f.big, sizeof(f.big), "%s", big);
  snprintf(f.small, sizeof(f.small), "%s", small);
}

// The six facts, in the Windows order and words
void anatomyLines(const Pokemon& p, const Form& form, Fact out[6]) {
  (void)form;
  const Anatomy& a = p.anatomy;
  char big[32], small[40], number[24], other[24];

  // BODY: the shape, and its color under it
  const char* shape = a.shape[0] ? a.shape : a.color[0] ? a.color : "-";
  setFact(out[0], "BODY", shape, a.shape[0] && a.color[0] ? a.color : "");

  // GENDER
  if (a.female < 0) setFact(out[1], "GENDER", "No gender", "");
  else if (a.female == 0) setFact(out[1], "GENDER", "", "100% " MALE);
  else if (a.female == 8) setFact(out[1], "GENDER", "", "100% " FEMALE);
  else {
    snprintf(small, sizeof(small), "%s%% " MALE " " DOT " %s%% " FEMALE, percent(8 - a.female, number, sizeof(number)),
             percent(a.female, other, sizeof(other)));
    setFact(out[1], "GENDER", "", small);
  }

  // EGG GROUPS: one big, the second under it
  char first[24] = "-", second[24] = "";
  itemOf(a.eggGroups, 0, first, sizeof(first));
  itemOf(a.eggGroups, 1, second, sizeof(second));
  setFact(out[2], "EGG GROUPS", first, second);

  // HATCHING: 257 steps for each egg cycle
  withCommas((long)a.eggCycles * 257, number, sizeof(number));
  if (hasEggGroup(a, "Ditto")) {
    setFact(out[3], "HATCHING", "Any partner", "almost every Pok\x80mon");
  } else if (hasEggGroup(a, "Undiscovered")) {
    if (a.baby && a.eggCycles) snprintf(small, sizeof(small), "%s steps to hatch", number);
    else small[0] = '\0';
    setFact(out[3], "HATCHING", "Can't breed", small);
  } else {
    snprintf(big, sizeof(big), "%d egg cycles", a.eggCycles);
    snprintf(small, sizeof(small), "about %s steps", number);
    setFact(out[3], "HATCHING", big, small);
  }

  // GROWTH
  long exp = expToHundred(a.growth);
  if (exp) snprintf(small, sizeof(small), "Lv. 100: %s exp", withCommas(exp, number, sizeof(number)));
  else small[0] = '\0';
  setFact(out[4], "GROWTH", a.growth[0] ? a.growth : "-", small);

  // CATCH RATE
  snprintf(big, sizeof(big), "%d / 255", a.catchRate);
  setFact(out[5], "CATCH RATE", big, catchWords(a.catchRate));
}

// "AVERAGE  0.7 m (2'4") · 6.9 kg (15.2 lb)"
void averageLine(const Form& form, char* out, int room) {
  char meters[16], feet[16], kilos[16], pounds[16];
  tenths(form.height, meters, sizeof(meters));
  feetAndInches(form.height, feet, sizeof(feet));
  if (form.weight > 0) {
    tenths(form.weight, kilos, sizeof(kilos));
    tenths((int)(form.weight * 2.20462f + 0.5f), pounds, sizeof(pounds));
    snprintf(out, room, "AVERAGE  %s m (%s) " DOT " %s kg (%s lb)", meters, feet, kilos, pounds);
  } else {
    snprintf(out, room, "AVERAGE  %s m (%s) " DOT " ??? kg", meters, feet);
  }
}

// The average line in two, at its dot, because it's too wide for one line on big Pokemon:
// "AVERAGE  3.5 m (11'6")" and "590.0 kg (1300.7 lb)"
void averageLines(const Form& form, char* first, char* second, int room) {
  char text[96];
  averageLine(form, text, sizeof(text));
  const char* dot = strstr(text, " " DOT " ");
  if (!dot) {
    snprintf(first, room, "%s", text);
    second[0] = '\0';
    return;
  }
  snprintf(first, room, "%.*s", (int)(dot - text), text);
  snprintf(second, room, "%s", dot + 3);
}

// ===================== DRAWING =====================

const int FACT_H = 37;

void drawFact(const Fact& f, int y) {
  drawBox(4, y, SCREEN_W - 8, FACT_H - 3, 5, COLOR_PANEL, COLOR_LINE);
  drawText(f.title, 10, y + 4, FONT_TINY, COLOR_DIM);
  drawText(f.big[0] ? f.big : f.small, 84, y + 3, FONT_BODY, COLOR_TEXT);
  if (f.big[0]) drawText(f.small, 84, y + 18, FONT_TINY, COLOR_SOFT);
}

// How much is male and female, as a bar under GENDER
void drawGenderBar(int female, int y) {
  if (female < 0) return;
  const int x = 84, w = SCREEN_W - 8 - 6 - x, h = 5;
  int pink = w * female / 8;
  fillRound(x, y, w, h, 2, COLOR(0x4A90D9));
  if (pink > 0) fillRound(x + w - pink, y, pink, h, 2, COLOR(0xE3628F));
}

void drawAnatomyPage() {
  if (!pokemon.anatomy.known && subPage > 0) {
    drawNothing("No data", "This card is older than ANATOMY");
    drawPager(subPage, 3);
    return;
  }
  if (subPage == 0) {
    drawSizeChart(PAGE_Y + 1, 104);       // its labels go under the floor, down to 118
    char first[64], second[64];
    averageLines(currentForm(), first, second, sizeof(first));
    drawCentered(first, SCREEN_W / 2, 120, FONT_TINY, COLOR_SOFT);
    drawCentered(second, SCREEN_W / 2, 131, FONT_TINY, COLOR_SOFT);
  } else {
    Fact facts[6];
    anatomyLines(pokemon, currentForm(), facts);
    for (int i = 0; i < FACTS_PER_PAGE; i++) {
      int which = (subPage - 1) * FACTS_PER_PAGE + i;
      int y = PAGE_Y + 3 + i * FACT_H;
      drawFact(facts[which], y);
      if (which == 1) drawGenderBar(pokemon.anatomy.female, y + 22);
    }
  }
  drawPager(subPage, 3);
}
