// Draw.h - the colors, letters, icons and boxes every page is made of.
#pragma once

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QString>

// ===================== COLORS =====================

namespace Color {
    inline const QColor bg(0x0A, 0x0A, 0x0A);
    inline const QColor surface(0x13, 0x13, 0x18);
    inline const QColor panel(0x1B, 0x1B, 0x1E);
    inline const QColor line(0x33, 0x33, 0x38);
    inline const QColor accent(0xE0, 0x45, 0x3A);
    inline const QColor plate(0xD0, 0x3A, 0x30);
    inline const QColor text(0xF2, 0xF2, 0xF2);
    inline const QColor soft(0xC4, 0xC4, 0xC8);
    inline const QColor dim(0x93, 0x93, 0x9A);
    inline const QColor black(0x11, 0x11, 0x11);
    inline const QColor gold(0xFF, 0xDD, 0x57);
    inline const QColor person(0x8F, 0xA3, 0xB5);
}

// "amount" is how much of b, from 0 to 1
QColor mix(const QColor& a, const QColor& b, double amount);
QColor withAlpha(QColor color, double alpha);
// Makes dark colors light enough to read on a dark background
QColor readable(QColor color);

// ===================== TEXT =====================

enum class Text { Small, Body, Reading, Medium, Large };

void loadFonts();                               // once, when the app starts
QFont pokeFont(Text size, double spacing = 0);      // spacing is extra room between letters
double textWidth(const QString& text, const QFont& font);

// Draws one line. "area" is where, "align" is how it sits in it. Long text is cut off with "...".
void drawText(QPainter& p, const QRectF& area, const QString& text, const QFont& font, const QColor& color,
              Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter);

// Draws text over as many lines as it needs, and returns how tall it was.
// With maxLines, the rest is cut off with "...". With draw = false, it only measures.
double drawParagraph(QPainter& p, const QRectF& area, const QString& text, const QFont& font, const QColor& color,
                     double lineHeight, int maxLines = 0, bool centered = false, bool draw = true);

// ===================== SHAPES =====================

enum class Icon { Art, Dex, Stats, Evo, Forms, More, Left, Right, Down, Star, Person, Grid, Gear, Close, Sun, Shuffle, Search, Wide, Tall };

void drawBox(QPainter& p, const QRectF& area, double radius, const QColor& fill, const QColor& border, double borderWidth = 1);
void drawIcon(QPainter& p, Icon icon, const QRectF& area, const QColor& color);
void drawLight(QPainter& p, QPointF center, double radius);     // the blue glass light
