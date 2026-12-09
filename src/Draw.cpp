#include "Draw.h"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainterPath>
#include <QTextLayout>
#include <QtMath>

// ===================== COLORS =====================

QColor mix(const QColor& a, const QColor& b, double amount) {
    auto part = [amount](int from, int to) { return qBound(0, qRound(from + (to - from) * amount), 255); };
    return QColor(part(a.red(), b.red()), part(a.green(), b.green()), part(a.blue(), b.blue()));
}

QColor withAlpha(QColor color, double alpha) {
    color.setAlphaF(static_cast<float>(qBound(0.0, alpha, 1.0)));
    return color;
}

QColor readable(QColor color) {
    auto brightness = [](const QColor& c) { return 0.3 * c.red() + 0.59 * c.green() + 0.11 * c.blue(); };
    for (int i = 0; i < 20 && brightness(color) < 120; i++) color = mix(color, Qt::white, 0.08);
    return color;
}

// ===================== TEXT =====================

struct FontFile {
    const char* path;
    int weight;
    QString family;
};
static FontFile fontFiles[] = {
    {":/fonts/JetBrainsMono-SemiBold.ttf", QFont::DemiBold, "Consolas"},
    {":/fonts/JetBrainsMono-Bold.ttf", QFont::Bold, "Consolas"},
    {":/fonts/JetBrainsMono-ExtraBold.ttf", QFont::ExtraBold, "Consolas"},
};

void loadFonts() {
    for (FontFile& f : fontFiles) {
        const QStringList families = QFontDatabase::applicationFontFamilies(QFontDatabase::addApplicationFont(f.path));
        if (!families.isEmpty()) f.family = families.first();
    }
}

QFont pokeFont(Text size, double spacing) {
    int file = 0, pixels = 13;
    switch (size) {
        case Text::Small:   file = 1; pixels = 11; break;
        case Text::Body:    file = 0; pixels = 13; break;
        case Text::Reading: file = 0; pixels = 14; break;
        case Text::Medium:  file = 2; pixels = 15; break;
        case Text::Large:   file = 2; pixels = 22; break;
    }
    QFont f(fontFiles[file].family);
    f.setWeight(QFont::Weight(fontFiles[file].weight));
    f.setPixelSize(pixels);
    if (spacing != 0) f.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
    return f;
}

double textWidth(const QString& text, const QFont& font) {
    return QFontMetricsF(font).horizontalAdvance(text);
}

void drawText(QPainter& p, const QRectF& area, const QString& text, const QFont& font, const QColor& color, Qt::Alignment align) {
    p.setFont(font);
    p.setPen(color);
    QString fitting = text;
    if (textWidth(text, font) > area.width() + 1) fitting = QFontMetricsF(font).elidedText(text, Qt::ElideRight, area.width());
    p.drawText(area, int(align) | Qt::TextSingleLine | Qt::TextDontClip, fitting);
}

double drawParagraph(QPainter& p, const QRectF& area, const QString& text, const QFont& font, const QColor& color,
                     double lineHeight, int maxLines, bool centered, bool draw) {
    QTextLayout layout(text, font);
    layout.beginLayout();
    QStringList lines;
    while (true) {
        QTextLine line = layout.createLine();
        if (!line.isValid()) break;
        line.setLineWidth(area.width());
        if (maxLines > 0 && lines.size() == maxLines - 1) {        // the last one we have room for
            lines << text.mid(line.textStart());
            break;
        }
        lines << text.mid(line.textStart(), line.textLength()).trimmed();
    }
    layout.endLayout();
    if (draw) {
        double y = area.top();
        for (const QString& line : lines) {
            drawText(p, QRectF(area.left(), y, area.width(), lineHeight), line, font, color,
                     (centered ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignVCenter);
            y += lineHeight;
        }
    }
    return lines.size() * lineHeight;
}

// ===================== SHAPES =====================

void drawBox(QPainter& p, const QRectF& area, double radius, const QColor& fill, const QColor& border, double borderWidth) {
    const double half = borderWidth / 2;
    p.setPen(QPen(border, borderWidth));
    p.setBrush(fill);
    p.drawRoundedRect(area.adjusted(half, half, -half, -half), radius, radius);
}

void drawLight(QPainter& p, QPointF c, double r) {
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x2E, 0x2E, 0x33));
    p.drawEllipse(c, r + 2, r + 2);
    QRadialGradient glass(c - QPointF(r * 0.2, r * 0.2), r * 1.2);
    glass.setColorAt(0, QColor(0x8C, 0xCB, 0xF2));
    glass.setColorAt(0.45, QColor(0x35, 0x8A, 0xC4));
    glass.setColorAt(1, QColor(0x12, 0x3C, 0x5C));
    p.setBrush(glass);
    p.drawEllipse(c, r, r);
    p.setBrush(QColor(0xE8, 0xF6, 0xFF));
    p.drawEllipse(c - QPointF(r * 0.35, r * 0.35), r * 0.2, r * 0.2);
}

// The icons are drawn on a 22 x 22 grid, then stretched to fit "area". The person has its own size.
void drawIcon(QPainter& p, Icon icon, const QRectF& area, const QColor& color) {
    const QSizeF grid = (icon == Icon::Person) ? QSizeF(94, 220) : QSizeF(22, 22);
    p.save();
    p.translate(area.topLeft());
    p.scale(area.width() / grid.width(), area.height() / grid.height());
    auto line = [&](double width) {
        p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
    };
    auto solid = [&] {
        p.setPen(Qt::NoPen);
        p.setBrush(color);
    };
    auto polygon = [&](std::initializer_list<QPointF> points) { p.drawPolygon(QPolygonF(QList<QPointF>(points))); };
    auto polyline = [&](std::initializer_list<QPointF> points) { p.drawPolyline(QPolygonF(QList<QPointF>(points))); };

    switch (icon) {
        case Icon::Art:
            line(2);
            p.drawRoundedRect(QRectF(2, 4, 18, 14), 2, 2);
            solid();
            p.drawEllipse(QPointF(15.2, 8.2), 1.7, 1.7);
            polygon({{3.5, 17}, {8.5, 9}, {12, 14}, {14, 12}, {18.5, 17}});
            break;
        case Icon::Dex:
            line(2);
            polyline({{11, 6}, {7, 4.2}, {2, 4.2}, {2, 16.2}, {7, 16.2}, {11, 18}, {15, 16.2}, {20, 16.2}, {20, 4.2}, {15, 4.2}, {11, 6}});
            polyline({{11, 6}, {11, 18}});
            line(1.4);
            for (double y : {8.4, 12.0}) {
                p.drawLine(QPointF(4.6, y), QPointF(8, y));
                p.drawLine(QPointF(14, y), QPointF(17.4, y));
            }
            break;
        case Icon::Stats:
            solid();
            p.drawRoundedRect(QRectF(2, 12, 4.5, 7.5), 1, 1);
            p.drawRoundedRect(QRectF(8.8, 3, 4.5, 16.5), 1, 1);
            p.drawRoundedRect(QRectF(15.6, 8, 4.5, 11.5), 1, 1);
            break;
        case Icon::Evo:
            line(3);
            polyline({{4, 10.5}, {11, 3.5}, {18, 10.5}});
            polyline({{4, 18}, {11, 11}, {18, 18}});
            break;
        case Icon::Forms:
            line(2);
            polyline({{8, 5}, {8, 4.5}, {9.5, 3}, {17.5, 3}, {19, 4.5}, {19, 11.5}, {17.5, 13}});
            solid();
            p.drawRoundedRect(QRectF(2, 8, 13, 12), 2.5, 2.5);
            break;
        case Icon::More:
            line(2);
            p.drawEllipse(QPointF(11, 11), 8.8, 8.8);
            solid();
            p.drawEllipse(QPointF(11, 6.8), 1.5, 1.5);
            p.drawRoundedRect(QRectF(9.8, 10, 2.4, 6.6), 1, 1);
            break;
        case Icon::Left:  solid(); polygon({{15, 3}, {15, 19}, {5.5, 11}}); break;
        case Icon::Right: solid(); polygon({{7, 3}, {7, 19}, {16.5, 11}}); break;
        case Icon::Down:  solid(); polygon({{3, 7}, {19, 7}, {11, 16}}); break;
        case Icon::Star:
            solid();
            polygon({{11, 0}, {13.8, 8.2}, {22, 11}, {13.8, 13.8}, {11, 22}, {8.2, 13.8}, {0, 11}, {8.2, 8.2}});
            break;
        case Icon::Grid:
            solid();
            for (double y : {3.0, 12.5}) for (double x : {3.0, 12.5}) p.drawRoundedRect(QRectF(x, y, 6.5, 6.5), 1.2, 1.2);
            break;
        case Icon::Gear:
            line(2.6);
            p.drawEllipse(QPointF(11, 11), 5, 5);
            line(3);
            for (int i = 0; i < 8; i++) {
                QPointF direction(qCos(i * M_PI / 4), qSin(i * M_PI / 4));
                p.drawLine(QPointF(11, 11) + direction * 6.6, QPointF(11, 11) + direction * 8.2);
            }
            break;
        case Icon::Close:
            line(2.6);
            p.drawLine(QPointF(5, 5), QPointF(17, 17));
            p.drawLine(QPointF(17, 5), QPointF(5, 17));
            break;
        case Icon::Sun:
            solid();
            p.drawEllipse(QPointF(11, 11), 4.4, 4.4);
            line(2);
            for (int i = 0; i < 8; i++) {
                QPointF direction(qCos(i * M_PI / 4), qSin(i * M_PI / 4));
                p.drawLine(QPointF(11, 11) + direction * 7.2, QPointF(11, 11) + direction * 9.4);
            }
            break;
        case Icon::Shuffle:
            line(2);
            polyline({{2, 6}, {6, 6}, {13, 16}, {17, 16}});
            polyline({{2, 16}, {6, 16}, {7.8, 13.4}});
            polyline({{11.2, 8.6}, {13, 6}, {17, 6}});
            solid();
            polygon({{16, 2.5}, {21, 6}, {16, 9.5}});
            polygon({{16, 12.5}, {21, 16}, {16, 19.5}});
            break;
        case Icon::Wide:                // a wide window with a picture on its left: "make it wide"
        case Icon::Tall: {              // a tall one with a picture at its top: "make it tall"
            const bool wide = (icon == Icon::Wide);
            const QRectF frame = wide ? QRectF(2, 5, 18, 12) : QRectF(5.5, 2, 11, 18);
            line(2);
            p.drawRoundedRect(frame, 2, 2);
            solid();
            p.drawRoundedRect(wide ? QRectF(5, 8, 6, 6) : QRectF(8.5, 5, 5, 5), 1, 1);
            break;
        }
        case Icon::Search:
            line(2.4);
            p.drawEllipse(QPointF(9.5, 9.5), 6, 6);
            p.drawLine(QPointF(14.2, 14.2), QPointF(19, 19));
            break;
        case Icon::Person: {
            // Someone of average height for the size chart, just an outline standing still
            QPainterPath body;
            auto add = [&body](auto makeShape) {            // "united" so overlapping parts leave no holes
                QPainterPath shape;
                makeShape(shape);
                body = body.united(shape);
            };
            add([](QPainterPath& s) { s.addEllipse(QRectF(35, 0, 24, 28)); });                      // head
            add([](QPainterPath& s) { s.addRect(QRectF(42, 24, 10, 14)); });                        // neck
            add([](QPainterPath& s) { s.addRoundedRect(QRectF(24, 34, 46, 78), 13, 13); });         // body
            add([](QPainterPath& s) { s.addPolygon(QPolygonF(QList<QPointF>{{26, 90}, {68, 90}, {69, 122}, {25, 122}, {26, 90}})); });
            for (int side : {-1, 1}) {
                auto x = [side](double v) { return 47 + side * v; };
                add([&](QPainterPath& s) {                  // leg and shoe
                    s.addPolygon(QPolygonF(QList<QPointF>{{x(1.5), 116}, {x(22), 116}, {x(17), 212}, {x(5), 212}, {x(1.5), 116}}));
                });
                add([&](QPainterPath& s) { s.addRoundedRect(QRectF(qMin(x(4), x(23)), 207, 19, 12), 4, 4); });
                QPainterPath arm(QPointF(x(19), 43));
                arm.lineTo(x(30), 76);
                arm.lineTo(x(32), 108);
                QPainterPathStroker pen;
                pen.setWidth(11);
                pen.setCapStyle(Qt::RoundCap);
                pen.setJoinStyle(Qt::RoundJoin);
                body = body.united(pen.createStroke(arm));
            }
            solid();
            p.drawPath(body);
            break;
        }
    }
    p.restore();
}
