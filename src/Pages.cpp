// Pages.cpp - what everything looks like. The layout numbers are at the end of PokedexWidget.h,
// and the colors are at the top of Draw.h.
#include "PokedexWidget.h"
#include "PokemonData.h"

#include <QDateTime>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

using namespace Layout;

static const QStringList PAGE_NAMES = {"ART", "DEX", "STATS", "EVO", "FORMS", "MORE"};
static const Icon PAGE_ICONS[] = {Icon::Art, Icon::Dex, Icon::Stats, Icon::Evo, Icon::Forms, Icon::More};
static const QStringList STYLE_NAMES = {"ART", "PIXEL", "3D"};
static const char* const STYLE_FOLDERS[] = {"art", "pixel", "home"};
static const QStringList MORE_NAMES = {"SIZE", "TRAINERS", "ANIME"};
static const QStringList STAT_NAMES = {"HP", "ATK", "DEF", "SPA", "SPD", "SPE"};
static const int GEN_STARTS[] = {1, 152, 252, 387, 494, 650, 722, 810, 906, 99999};
static const int GEN_COUNT = 9;
static const int TALL_ART_H = 234;      // how tall the big picture's area is. In the wide window it fills the space.
static const int TYPES_H = 58;          // what it is, and its types, under the picture
static const double PERSON_M = 1.7;

static const Qt::Alignment LEFT = Qt::AlignLeft | Qt::AlignVCenter;
static const Qt::Alignment RIGHT = Qt::AlignRight | Qt::AlignVCenter;
static const Qt::Alignment CENTER = Qt::AlignCenter;

// ===================== SMALL HELPERS =====================

static QColor colorOfType(const QString& type) {
    static const QMap<QString, QColor> colors = GameData::typeColors();
    return colors.value(type, QColor("#888888"));
}

static QString dexNumber(int id) {
    return QString("#%1").arg(id, 4, 10, QChar('0'));
}

static QString meters(double m) {
    return QString::number(m, 'f', 1) + " m";
}

static QString feetAndInches(double m) {
    const int inches = qRound(m * 39.3701);
    const QString text = QString("%1\"").arg(inches % 12);
    return inches >= 12 ? QString("%1'%2").arg(inches / 12).arg(text) : text;
}

QColor PokedexWidget::typeColor(int i) const {
    const QStringList& types = form().types;
    return types.isEmpty() ? QColor("#888888") : colorOfType(types[qMin(i, int(types.size()) - 1)]);
}

QString PokedexWidget::picturePath(const QString& style) const {
    return form().pictures.value(m_shiny ? style + "_s" : style);
}

QPixmap PokedexWidget::picture(const QString& path, int size) {
    return m_images->picture(path, size, devicePixelRatioF());
}

QRectF PokedexWidget::drawPicture(QPainter& p, const QPixmap& picture, const QPointF& center) {
    if (picture.isNull()) return QRectF();
    const QSizeF size = picture.deviceIndependentSize();
    const QRectF area(qRound(center.x() - size.width() / 2), qRound(center.y() - size.height() / 2), size.width(), size.height());
    p.drawPixmap(area.topLeft(), picture);
    return area;
}

// ===================== EVERYTHING TOGETHER =====================

void PokedexWidget::useColumn(Column column) {
    W = TALL_W;
    H = m_wide ? WIDE_H : TALL_H;
    NAME_Y = HEADER + 22;
    PAGE_Y = NAME_Y + BAR;
    TABS_Y = TALL_H - 38 - BAR;
    FOOTER_Y = TALL_H - 38;
    LIST_Y = NAME_Y + 80;
    m_offset = QPointF(0, 0);
    if (column == WideTop) {
        W = WIDE_W;
    } else if (column == WideLeft) {
        W = WIDE_LEFT;
        NAME_Y = HEADER;
        PAGE_Y = NAME_Y + BAR;
        TABS_Y = FOOTER_Y = WIDE_H - 38;
    } else if (column == WideRight) {
        m_offset = QPointF(WIDE_LEFT, 0);
        NAME_Y = HEADER;                // the search box goes here when the list is open, the tabs otherwise
        PAGE_Y = NAME_Y + BAR;
        TABS_Y = FOOTER_Y = WIDE_H;
        LIST_Y = NAME_Y + 80;
    }
    m_clip = QRectF(0, 0, W, H);
}

QRect PokedexWidget::artArea() const {
    if (!m_wide) return QRect(0, HEADER + 22 + BAR + SUBTABS, TALL_W, TALL_ART_H);
    const int top = HEADER + BAR + SUBTABS;
    return QRect(0, top, WIDE_LEFT, WIDE_H - 38 - TYPES_H - top);
}

void PokedexWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    p.fillRect(rect(), Color::bg);
    m_hotspots.clear();

    if (m_wide) {
        useColumn(WideTop);
        drawHeader(p);
        drawCountdown(p);

        useColumn(WideLeft);
        drawArtPage(p);
        drawNameBar(p);
        drawFooter(p);

        useColumn(WideRight);
        p.save();
        p.translate(m_offset);
        if (m_listOpen) drawList(p);
        else {
            drawPage(p);
            drawTabs(p);
        }
        p.fillRect(QRectF(0, HEADER, 1, H - HEADER), Color::line);       // between the columns
        p.restore();
    } else {
        useColumn(Tall);
        drawHeader(p);
        drawCountdown(p);
        if (m_listOpen) drawList(p);
        else {
            drawPage(p);
            drawNameBar(p);
            drawTabs(p);
        }
        drawFooter(p);
    }
    p.setPen(Color::line);
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
}

void PokedexWidget::drawPage(QPainter& p) {
    const QRectF page(0, PAGE_Y, W, TABS_Y - PAGE_Y);
    const QRectF underSubTabs = page.adjusted(0, SUBTABS, 0, 0);
    if (m_page != PageEvo && m_page != PageForms && m_page != PageMore) m_scrollMax = 0;
    switch (m_page) {
        case PageArt:   drawArtPage(p); break;
        case PageDex:   drawDexPage(p); break;
        case PageStats: drawStatsPage(p); break;
        case PageEvo:   drawScrolling(p, page, &PokedexWidget::drawEvoPage); break;
        case PageForms: drawScrolling(p, page, &PokedexWidget::drawFormsPage); break;
        case PageMore:
            if (m_moreView == MoreSize) drawSizeChart(p);
            else drawScrolling(p, underSubTabs, m_moreView == MoreTrainers ? &PokedexWidget::drawTrainers : &PokedexWidget::drawAnime);
            drawSubTabs(p, MORE_NAMES, m_moreView, W, [this](int i) {
                m_moreView = i;
                scrollTo(0);
            });
            break;
    }
}

// Draws a page that may be longer than the window, moved up by however far you scrolled
void PokedexWidget::drawScrolling(QPainter& p, const QRectF& area, double (PokedexWidget::*draw)(QPainter&, double)) {
    p.save();
    p.setClipRect(area, Qt::IntersectClip);
    m_clip = area;
    const double top = area.top() - m_scroll;
    const double bottom = (this->*draw)(p, top);
    m_clip = QRectF(0, 0, W, H);
    p.restore();
    m_scrollMax = qMax(0, qCeil(bottom - top - area.height()));
    if (m_scroll > m_scrollMax) scrollTo(m_scrollMax);
    drawScrollBar(p, area);
}

void PokedexWidget::drawScrollBar(QPainter& p, const QRectF& area) {
    if (m_scrollMax <= 0) return;
    const double height = qMax(24.0, area.height() * area.height() / (area.height() + m_scrollMax));
    const double y = area.top() + (area.height() - height) * m_scroll / m_scrollMax;
    p.setPen(Qt::NoPen);
    p.setBrush(withAlpha(Qt::white, 0.28));
    p.drawRoundedRect(QRectF(W - 5, y, 3, height), 1.5, 1.5);
}

// ===================== TOP AND BOTTOM =====================

void PokedexWidget::drawHeader(QPainter& p) {
    p.fillRect(QRectF(0, 0, W, HEADER), Color::surface);

    // A red plate with a slanted end, like the lid of the device
    QLinearGradient red(0, 0, 0, HEADER);
    red.setColorAt(0, Color::plate);
    red.setColorAt(1, mix(Color::plate, Qt::black, 0.4));
    p.setPen(Qt::NoPen);
    p.setBrush(red);
    p.drawPolygon(QPolygonF(QList<QPointF>{{0, 0}, {150, 0}, {130, HEADER}, {0, HEADER}}));
    p.setOpacity(0.7);
    p.drawPolygon(QPolygonF(QList<QPointF>{{155, 0}, {158, 0}, {138, HEADER}, {135, HEADER}}));
    p.setOpacity(1);
    p.fillRect(QRectF(0, 0, 150, 1), withAlpha(Qt::white, 0.25));
    p.fillRect(QRectF(0, HEADER - 1, W, 1), Color::black);
    drawLight(p, QPointF(20, 17), 9);
    drawText(p, QRectF(38, 2, 100, HEADER - 2), "POKÉDEX", pokeFont(Text::Medium, 2), mix(Color::plate, Qt::black, 0.65));
    drawText(p, QRectF(37, 0, 100, HEADER - 2), "POKÉDEX", pokeFont(Text::Medium, 2), Color::text);

    // Buttons. A TV has no wide/tall or close: it's always wide, and closing would leave a black screen.
    struct Button { Icon icon; std::function<void()> action; };
    QVector<Button> buttons;
    if (!m_tv) buttons.append({m_wide ? Icon::Tall : Icon::Wide, [this] { setWide(!m_wide); }});
    buttons.append({Icon::Grid, [this] { openTracker(); }});
    buttons.append({Icon::Gear, [this] { openSettings(); }});
    if (!m_tv) buttons.append({Icon::Close, [] { QCoreApplication::quit(); }});
    double x = buttonsLeft();
    for (const auto& b : buttons) {
        const QRectF area(x, 5, 26, 26);
        const bool over = clickable(area, b.action);
        drawBox(p, area, 5, Color::panel, over ? Color::accent : Color::line);
        drawIcon(p, b.icon, area.adjusted(6, 6, -6, -6), over ? Color::text : Color::dim);
        x += 29;
    }
}

double PokedexWidget::buttonsLeft() const {
    return W - 5 - 29 * (m_tv ? 2 : 4);
}

void PokedexWidget::drawCountdown(QPainter& p) {
    const qint64 left = qMax<qint64>(0, QDateTime::currentDateTime().secsTo(m_today.addDays(1).startOfDay()));
    const QString time = QString("%1:%2:%3").arg(left / 3600, 2, 10, QChar('0')).arg(left / 60 % 60, 2, 10, QChar('0')).arg(left % 60, 2, 10, QChar('0'));
    const QString label = isShinyDay(m_today) ? "SHINY DAY!  NEXT IN" : "NEXT POKÉMON IN";
    const QColor labelColor = isShinyDay(m_today) ? Color::gold : Color::dim;
    const QFont f = pokeFont(Text::Small, 1);
    if (m_wide) {
        // In the header, just left of the buttons
        const QRectF area(180, 0, buttonsLeft() - 16 - 180, HEADER);
        drawText(p, area, time, f, Color::accent, RIGHT);
        drawText(p, area.adjusted(0, 0, -textWidth(time, f) - 12, 0), label, f, labelColor, RIGHT);
        return;
    }
    const QRectF area(12, HEADER, W - 24, NAME_Y - HEADER);
    p.fillRect(QRectF(0, HEADER, W, NAME_Y - HEADER), Color::bg);
    drawText(p, area, label, f, labelColor);
    drawText(p, area, time, f, Color::accent, RIGHT);
}

void PokedexWidget::drawArrow(QPainter& p, const QRectF& area, Icon icon, const std::function<void()>& action) {
    const bool over = clickable(area, action);
    drawBox(p, area, 6, over ? mix(Color::panel, Color::accent, 0.25) : Color::panel, over ? Color::accent : Color::line);
    const double size = qMin(area.width(), area.height()) * 0.5;
    drawIcon(p, icon, QRectF(area.center().x() - size / 2, area.center().y() - size / 2, size, size), over ? Color::text : Color::accent);
}

void PokedexWidget::drawNameBar(QPainter& p) {
    // The background fades from the Pokemon's type color to black
    const QRectF bar(0, NAME_Y, W, PAGE_Y - NAME_Y);
    QLinearGradient fade(bar.topLeft(), bar.bottomLeft());
    fade.setColorAt(0, mix(QColor(8, 8, 8), typeColor(), 0.36));
    fade.setColorAt(1, mix(QColor(8, 8, 8), typeColor(), 0.12));
    p.fillRect(bar, fade);
    p.fillRect(QRectF(0, PAGE_Y - 2, W, 2), typeColor());

    drawArrow(p, QRectF(6, NAME_Y + 7, 38, 34), Icon::Left, [this] { goTo(m_current - 1); });
    drawArrow(p, QRectF(W - 44, NAME_Y + 7, 38, 34), Icon::Right, [this] { goTo(m_current + 1); });

    const QRectF middle(50, NAME_Y, W - 100, PAGE_Y - NAME_Y - 2);
    const bool over = clickable(middle, [this] { openList(); });
    drawText(p, QRectF(middle.left(), NAME_Y + 3, middle.width(), 26), pokemon().name.toUpper(), pokeFont(Text::Large), Color::text, CENTER);
    QString line = dexNumber(pokemon().id);
    if (m_form > 0) line += "  " + form().label;
    const QFont small = pokeFont(Text::Small, 0.5);
    const double width = qMin(textWidth(line, small), middle.width() - 20);
    const double x = middle.center().x() - (width + 16) / 2;
    drawText(p, QRectF(x, NAME_Y + 29, width, 16), line, small, m_form > 0 ? Color::gold : Color::soft);
    drawIcon(p, Icon::Down, QRectF(x + width + 5, NAME_Y + 32, 11, 11), over ? Color::accent : Color::soft);    // it opens the list
}

// Under the page in the tall window. Above it in the wide one, which has no ART tab: the picture is always there.
void PokedexWidget::drawTabs(QPainter& p) {
    const double top = m_wide ? NAME_Y : TABS_Y;
    const double edge = m_wide ? top + BAR - 1 : top;      // the side that touches the page
    const int first = m_wide ? PageDex : PageArt, count = PageCount - first;
    p.fillRect(QRectF(0, top, W, BAR), Color::surface);
    p.fillRect(QRectF(0, edge, W, 1), Color::line);
    for (int i = first; i < PageCount; i++) {
        const double width = double(W) / count, left = width * (i - first);
        const QRectF area(left, top, width, BAR);
        const bool active = (i == m_page), over = clickable(area, [this, i] { openPage(i); });
        if (active) {
            p.fillRect(area, withAlpha(Color::accent, 0.2));
            p.fillRect(QRectF(left + 6, m_wide ? edge - 2 : edge, width - 12, 3), Color::accent);
        }
        drawIcon(p, PAGE_ICONS[i], QRectF(area.center().x() - 10, top + 9, 20, 20), active ? Color::accent : over ? Color::soft : Color::dim);
        drawText(p, QRectF(left, top + 31, width, 15), PAGE_NAMES[i], pokeFont(Text::Small), active || over ? Color::text : Color::dim, CENTER);
    }
}

void PokedexWidget::drawFooter(QPainter& p) {
    p.fillRect(QRectF(0, FOOTER_Y, W, H - FOOTER_Y), Color::bg);
    p.fillRect(QRectF(0, FOOTER_Y, W, 1), Color::line);
    const struct { Icon icon; QString label; std::function<void()> action; } buttons[] = {
        {Icon::Shuffle, "RANDOM", [this] { goToRandom(); }},
        {Icon::Sun, "TODAY", [this] { goToToday(); }},
    };
    const double width = (W - 24) / 2.0;
    double x = 8;
    for (const auto& b : buttons) {
        const QRectF area(x, FOOTER_Y + 6, width, 26);
        const bool over = clickable(area, b.action);
        const QColor color = over ? Color::accent : Color::soft;
        drawBox(p, area, 5, Color::panel, over ? Color::accent : Color::line);
        const QFont f = pokeFont(Text::Small, 1);
        const double start = area.center().x() - (textWidth(b.label, f) + 20) / 2;
        drawIcon(p, b.icon, QRectF(start, area.top() + 6, 14, 14), color);
        drawText(p, QRectF(start + 20, area.top(), 100, 26), b.label, f, color);
        x += width + 8;
    }
}

// ===================== PARTS OF PAGES =====================

// A row of small tabs under the name. The selected one is underlined.
void PokedexWidget::drawSubTabs(QPainter& p, const QStringList& labels, int selected, double width, const std::function<void(int)>& choose) {
    p.fillRect(QRectF(0, PAGE_Y, W, SUBTABS), Color::surface);
    p.fillRect(QRectF(0, PAGE_Y + SUBTABS - 1, W, 1), Color::line);
    for (int i = 0; i < labels.size(); i++) {
        const QRectF area(width * i / labels.size(), PAGE_Y, width / labels.size(), SUBTABS);
        const bool over = clickable(area, [choose, i] { choose(i); });
        drawText(p, area, labels[i], pokeFont(Text::Small, 1), i == selected ? Color::accent : over ? Color::soft : Color::dim, CENTER);
        if (i == selected) p.fillRect(QRectF(area.left() + 8, area.bottom() - 3, area.width() - 16, 3), Color::accent);
    }
}

void PokedexWidget::drawTypes(QPainter& p, const QStringList& types, double x, double y, double width, bool centered) {
    const double gap = 8;
    if (centered) x -= (types.size() * (width + gap) - gap) / 2;
    for (const QString& type : types) {
        const QColor color = colorOfType(type);
        p.setPen(Qt::NoPen);
        p.setBrush(mix(color, Qt::black, 0.35));            // darker edge at the bottom
        p.drawRoundedRect(QRectF(x, y, width, 22), 5, 5);
        p.setBrush(color);
        p.drawRoundedRect(QRectF(x, y, width, 20), 5, 5);
        drawText(p, QRectF(x, y, width, 20), type.toUpper(), pokeFont(Text::Small, 1), Color::black, CENTER);
        x += width + gap;
    }
}

// The names of all the games with this entry, each in its own color. Returns how tall it was.
double PokedexWidget::drawGames(QPainter& p, const QStringList& games, const QRectF& area, bool oneLine) {
    static const QMap<QString, QString> names = GameData::displayNames();
    static const QMap<QString, QColor> colors = GameData::gameColors();
    const QFont f = pokeFont(oneLine ? Text::Small : Text::Body);
    const double lineH = oneLine ? 15 : 19, slash = textWidth(" / ", f);
    double x = area.left(), y = area.top();
    for (int i = 0; i < games.size(); i++) {
        const QString name = names.value(games[i], games[i]);
        const double width = textWidth(name, f);
        const bool last = (i == games.size() - 1);
        if (x > area.left() && x + width + (last ? 0 : slash) > area.right()) {
            if (oneLine) {
                drawText(p, QRectF(x, y, 30, lineH), "...", f, Color::dim);
                return lineH;
            }
            x = area.left();
            y += lineH;
        }
        drawText(p, QRectF(x, y, width + 1, lineH), name, f, readable(colors.value(games[i], QColor("#888888"))));
        x += width;
        if (!last) {
            drawText(p, QRectF(x, y, slash + 1, lineH), " / ", f, Color::dim);
            x += slash;
        }
    }
    return y + lineH - area.top();
}

void PokedexWidget::drawNothing(QPainter& p, const QString& line1, const QString& line2) {
    const double y = (PAGE_Y + TABS_Y) / 2.0;
    drawText(p, QRectF(16, y - 14, W - 32, 20), line1, pokeFont(Text::Body), Color::soft, CENTER);
    drawText(p, QRectF(16, y + 10, W - 32, 18), line2, pokeFont(Text::Small), Color::dim, CENTER);
}

// A glow in the Pokemon's type colors. With two types, one is on the left and the other on the right.
void PokedexWidget::drawGlow(QPainter& p, const QRectF& area) {
    p.fillRect(area, QColor(8, 8, 8));
    for (int side = 0; side < 2; side++) {
        QRadialGradient glow(area.center() + QPointF(side ? 50 : -50, 0), 170);
        const QColor color = typeColor(side);
        glow.setColorAt(0, withAlpha(color, 0.3));
        glow.setColorAt(0.5, withAlpha(color, 0.12));
        glow.setColorAt(1, withAlpha(color, 0));
        p.fillRect(area, glow);
    }
}

// ===================== ART =====================

// In the wide window, this is the whole left column under the name
void PokedexWidget::drawArtPage(QPainter& p) {
    const double split = W - 100;       // the style tabs, then SHINY
    drawSubTabs(p, STYLE_NAMES, m_style, split, [this](int i) { setStyle(i); });
    const bool overShiny = clickable(QRectF(split + 1, PAGE_Y, W - split - 1, SUBTABS), [this] { toggleShiny(); });
    const QColor shinyColor = m_shiny ? Color::gold : overShiny ? Color::soft : Color::dim;
    p.fillRect(QRectF(split, PAGE_Y + 6, 1, SUBTABS - 13), Color::line);
    drawIcon(p, Icon::Star, QRectF(split + 15, PAGE_Y + 8, 13, 13), shinyColor);
    drawText(p, QRectF(split + 35, PAGE_Y, 60, SUBTABS), "SHINY", pokeFont(Text::Small, 1), shinyColor);

    const QRectF area = artArea();
    const int fit = int(area.height()) - 18;            // how big the picture can be
    drawGlow(p, area);

    // A scanner look: faint dots, and a bracket in each corner
    p.setPen(Qt::NoPen);
    p.setBrush(withAlpha(Qt::white, 0.12));
    for (double y = area.top() + 13; y < area.bottom(); y += 16) {
        for (double x = 16; x < W; x += 16) p.drawRect(QRectF(x, y, 1, 1));
    }
    p.setPen(QPen(withAlpha(mix(typeColor(), Qt::white, 0.25), 0.65), 2));
    const QRectF corners = area.adjusted(9, 9, -9, -9);
    for (const QPointF& c : {corners.topLeft(), corners.topRight(), corners.bottomLeft(), corners.bottomRight()}) {
        const double toX = c.x() < W / 2.0 ? 16 : -16, toY = c.y() < area.center().y() ? 16 : -16;
        p.drawLine(c, c + QPointF(toX, 0));
        p.drawLine(c, c + QPointF(0, toY));
    }

    // Click its left or right half for the previous or next one
    clickable(QRectF(0, area.top(), W / 2.0, area.height()), [this] { goTo(m_current - 1); });
    clickable(QRectF(W / 2.0, area.top(), W / 2.0, area.height()), [this] { goTo(m_current + 1); });

    const QString path = picturePath(STYLE_FOLDERS[m_style]);
    const QPointF center(W / 2.0, area.center().y() - 2);
    QPixmap shown;
    QRectF spot;
    if (m_movie && !m_movie->currentPixmap().isNull()) {
        shown = m_movie->currentPixmap();
        const QSize size = shown.size();
        const double biggest = qMax(size.width(), size.height());
        const double scale = biggest > fit ? fit / biggest : qMin(3, int(fit / biggest));       // whole numbers keep pixels square
        spot = QRectF(QPointF(), QSizeF(size) * scale);
        spot.moveCenter(center);
        spot.moveTopLeft(QPointF(qRound(spot.left()), qRound(spot.top())));
    } else {
        shown = picture(path, fit);
        if (!shown.isNull()) {
            spot = QRectF(QPointF(), shown.deviceIndependentSize());
            spot.moveCenter(center);
        }
    }
    if (shown.isNull()) {
        const bool failed = m_images->failed(path);
        drawText(p, area.adjusted(0, -10, 0, -10), failed ? "No picture" : "Loading...", pokeFont(Text::Body), Color::dim, CENTER);
        if (failed) drawText(p, area.adjusted(0, 14, 0, 14), "Check your internet connection", pokeFont(Text::Small), Color::dim, CENTER);
    } else {
        // A soft shadow on the floor
        p.save();
        p.translate(spot.center().x(), spot.bottom() - 3);
        p.scale(spot.width() * 0.45, 9);
        QRadialGradient shadow(0, 0, 1);
        shadow.setColorAt(0, withAlpha(Qt::black, 0.6));
        shadow.setColorAt(1, withAlpha(Qt::black, 0));
        p.fillRect(QRectF(-1, -1, 2, 2), shadow);
        p.restore();
        p.setRenderHint(QPainter::SmoothPixmapTransform, !m_movie || spot.width() < shown.width());
        p.drawPixmap(spot, shown, QRectF(shown.rect()));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
    }
    if (m_shiny) {
        // Placed for the tall window, and spread out to fit the wide one
        static const double stars[][3] = {{46, 60, 16}, {264, 44, 22}, {284, 140, 13}, {30, 152, 13}, {66, 26, 11}, {252, 200, 16}};
        const double sx = W / double(TALL_W), sy = area.height() / TALL_ART_H;
        for (const auto& s : stars) drawIcon(p, Icon::Star, QRectF(s[0] * sx - s[2] / 2, area.top() + s[1] * sy - s[2] / 2, s[2], s[2]), Color::gold);
    }
    if (!pokemon().rank.isEmpty()) {
        const QString rank = pokemon().rank.toUpper();
        const QRectF badge(16, area.top() + 16, textWidth(rank, pokeFont(Text::Small, 1)) + 14, 20);
        drawBox(p, badge, 5, Color::bg, Color::gold);
        drawText(p, badge, rank, pokeFont(Text::Small, 1), Color::gold, CENTER);
    }

    // Under it: what it is, its types, and the start of its dex entry
    double y = area.bottom();
    p.fillRect(QRectF(0, y, W, TABS_Y - y), Color::bg);
    p.fillRect(QRectF(0, y, W, 1), Color::line);
    drawText(p, QRectF(8, y + 5, W - 16, 18), pokemon().genus, pokeFont(Text::Body), Color::soft, CENTER);
    drawTypes(p, form().types, W / 2.0, y + 27, 96, true);
    if (m_wide) return;                 // the entry is on the right
    const QRectF box(8, y + 56, W - 16, TABS_Y - y - 60);
    const bool over = clickable(box, [this] { openPage(PageDex); });
    drawBox(p, box, 7, Color::panel, over ? Color::accent : Color::line);
    if (m_entries.isEmpty()) return;
    const DexEntry& entry = m_entries[m_entry];
    drawGames(p, entry.games, QRectF(16, box.top() + 5, W - 46, 15), true);
    drawParagraph(p, QRectF(16, box.top() + 21, W - 32, 0), entry.text, pokeFont(Text::Small), Color::text, 15.5, 5);
}

// ===================== DEX =====================

void PokedexWidget::drawDexPage(QPainter& p) {
    // Top: a small picture with the category, size and types next to it. The wide window shows those on the left.
    double top = PAGE_Y + 8;
    if (!m_wide) {
        const QRectF frame(8, PAGE_Y + 8, 84, 84);
        drawBox(p, frame, 8, mix(Color::bg, typeColor(), 0.22), mix(Color::bg, typeColor(), 0.55));
        drawPicture(p, picture(picturePath("art"), 74), frame.center());
        drawText(p, QRectF(102, PAGE_Y + 10, W - 110, 20), pokemon().genus, pokeFont(Text::Body), Color::text);
        const QString weight = form().weightKg > 0 ? QString::number(form().weightKg, 'f', 1) + " kg" : QString("??? kg");
        drawText(p, QRectF(102, PAGE_Y + 34, W - 110, 18), meters(form().heightM) + "   " + weight, pokeFont(Text::Small), Color::dim);
        drawTypes(p, form().types, 102, PAGE_Y + 64, 98, false);
        top = PAGE_Y + 100;
    }

    // Bottom: the entry. Scroll or use the arrows for the next one.
    const QRectF panel(8, top, W - 16, TABS_Y - top - 6);
    drawBox(p, panel, 8, Color::panel, Color::line);
    if (m_entries.isEmpty()) return drawNothing(p, "No entries");
    const DexEntry& entry = m_entries[m_entry];
    double y = panel.top() + 8;
    y += drawGames(p, entry.games, QRectF(18, y, W - 36, 0), false) + 6;
    p.fillRect(QRectF(18, y, W - 36, 1), Color::line);
    drawParagraph(p, QRectF(18, y + 9, W - 36, 0), entry.text, pokeFont(Text::Reading), Color::text, 21);

    if (m_entries.size() > 1) {
        const double pagerY = panel.bottom() - 36;
        drawArrow(p, QRectF(16, pagerY, 48, 28), Icon::Left, [this] { turnEntry(-1); });
        drawArrow(p, QRectF(W - 64, pagerY, 48, 28), Icon::Right, [this] { turnEntry(1); });
        drawText(p, QRectF(70, pagerY, W - 140, 28), QString("%1 / %2").arg(m_entry + 1).arg(m_entries.size()), pokeFont(Text::Body), Color::soft, CENTER);
    }
}

// ===================== STATS =====================

void PokedexWidget::drawStatsPage(QPainter& p) {
    const Form& f = form();
    int total = 0;
    for (int value : f.stats) total += value;
    const QFont heading = pokeFont(Text::Small, 1.5);
    double y = PAGE_Y + 10;
    drawText(p, QRectF(12, y, 150, 18), "BASE STATS", heading, Color::dim);
    drawText(p, QRectF(150, y, W - 162, 18), QString("TOTAL %1").arg(total), pokeFont(Text::Small), Color::accent, RIGHT);

    // Bars made of blocks, going from red to green. 255 is the highest possible.
    const int blocks = 20;
    y += 26;
    for (int i = 0; i < 6; i++) {
        const int value = qBound(0, f.stats[i], 255);
        drawText(p, QRectF(12, y, 40, 22), STAT_NAMES[i], pokeFont(Text::Body), Color::soft);
        drawText(p, QRectF(48, y, 36, 22), QString::number(f.stats[i]), pokeFont(Text::Body), Color::text, RIGHT);
        const int filled = qBound(value > 0 ? 1 : 0, qRound(value * blocks / 255.0), blocks);
        const QColor color = QColor::fromHsv(qMin(120, value * 120 / 180), 190, 205);
        for (int b = 0; b < blocks; b++) {
            const QRectF block(94 + b * 10.8, y + 4, 9, 14);
            p.fillRect(block, b < filled ? color : Color::panel);
            if (b >= filled) continue;
            p.fillRect(QRectF(block.left(), block.top(), 9, 2), withAlpha(Qt::white, 0.5));
            p.fillRect(QRectF(block.left(), block.bottom() - 2, 9, 2), withAlpha(Qt::black, 0.45));
        }
        y += 28;
    }

    y += 8;
    auto drawFact = [&](const QString& title, const QString& value, const QString& other, double x) {
        drawBox(p, QRectF(x, y, 148, 66), 8, Color::panel, Color::line);
        drawText(p, QRectF(x + 12, y + 7, 124, 16), title, heading, Color::dim);
        drawText(p, QRectF(x + 12, y + 24, 124, 20), value, pokeFont(Text::Medium), Color::text);
        drawText(p, QRectF(x + 12, y + 44, 124, 16), other, pokeFont(Text::Small), Color::dim);
    };
    drawFact("HEIGHT", meters(f.heightM), feetAndInches(f.heightM), 8);
    if (f.weightKg > 0) drawFact("WEIGHT", QString::number(f.weightKg, 'f', 1) + " kg", QString::number(f.weightKg * 2.20462, 'f', 1) + " lb", 164);
    else drawFact("WEIGHT", "???", "Unknown", 164);

    y += 74;
    drawBox(p, QRectF(8, y, W - 16, TABS_Y - y - 6), 8, Color::panel, Color::line);
    drawText(p, QRectF(20, y + 8, 200, 16), "ABILITIES", heading, Color::dim);
    y += 30;
    if (f.abilities.isEmpty()) drawText(p, QRectF(20, y, 200, 20), "Unknown", pokeFont(Text::Body), Color::dim);
    for (QString ability : f.abilities) {
        const bool hidden = ability.endsWith(" (hidden)");
        ability.remove(" (hidden)");
        drawText(p, QRectF(20, y, 220, 22), ability, pokeFont(Text::Body), Color::text);
        if (hidden) drawText(p, QRectF(30 + textWidth(ability, pokeFont(Text::Body)), y, 80, 22), "HIDDEN", pokeFont(Text::Small, 1), Color::gold);
        y += 23;
    }
}

// ===================== EVO =====================

double PokedexWidget::drawEvoPage(QPainter& p, double top) {
    const QVector<Evolution>& all = pokemon().evolutions;
    if (all.size() < 2) {
        drawNothing(p, "Does not evolve");
        return top;
    }
    const double height = all.size() <= 4 ? 98 : 78;        // longer families get smaller boxes
    double y = top + 8;
    for (const Evolution& e : all) {
        const QRectF box(8, y, W - 16, height - 6);
        y += height;
        const bool isCurrent = (e.id == pokemon().id);
        const bool over = clickable(box, [this, e] { if (e.id != pokemon().id) goToId(e.id); });
        const bool known = e.id >= 1 && e.id <= m_dex.size();
        const Form* f = known ? &m_dex[e.id - 1].forms[0] : nullptr;
        const QColor color = f && !f->types.isEmpty() ? colorOfType(f->types[0]) : Color::dim;
        drawBox(p, box, 8, mix(Color::panel, color, isCurrent ? 0.24 : over ? 0.16 : 0.07), isCurrent || over ? Color::accent : Color::line, isCurrent ? 2 : 1);
        const double size = box.height() - 10;
        if (f && box.bottom() > PAGE_Y && box.top() < TABS_Y) drawPicture(p, picture(f->pictures.value(m_shiny ? "art_s" : "art"), int(size)), QPointF(box.left() + 10 + size / 2, box.center().y()));
        const double x = box.left() + size + 24;
        const QRectF text(x, 0, box.right() - x - 8, 0);
        const QString how = e.from == 0 ? QString("First stage") : e.how;
        const double howH = drawParagraph(p, text, how, pokeFont(Text::Small), Color::gold, 15, 3, false, false);
        const double start = box.center().y() - (20 + howH) / 2;
        drawText(p, QRectF(x, start, text.width(), 20), e.name.toUpper(), pokeFont(Text::Medium), Color::text);
        drawParagraph(p, QRectF(x, start + 20, text.width(), 0), how, pokeFont(Text::Small), e.from == 0 ? Color::dim : Color::gold, 15, 3);
    }
    return y + 2;
}

// ===================== FORMS =====================

double PokedexWidget::drawFormsPage(QPainter& p, double top) {
    const QVector<Form>& forms = pokemon().forms;
    if (forms.size() < 2) {
        drawNothing(p, "No other forms");
        return top;
    }
    const double height = 116;
    for (int i = 0; i < forms.size(); i++) {
        const Form& f = forms[i];
        const QRectF box(8 + i % 3 * 102, top + 8 + i / 3 * height, 99, height - 6);
        if (box.bottom() < PAGE_Y || box.top() > TABS_Y) continue;      // scrolled away: don't download it yet
        const bool selected = (i == m_form), over = clickable(box, [this, i] { chooseForm(i); });
        const QColor color = f.types.isEmpty() ? Color::dim : colorOfType(f.types[0]);
        drawBox(p, box, 8, mix(Color::panel, color, selected ? 0.26 : over ? 0.2 : 0.12), selected || over ? Color::accent : Color::line, selected ? 2 : 1);
        const QRectF label(box.left() + 4, 0, box.width() - 8, 0);
        const double labelH = drawParagraph(p, label, f.label, pokeFont(Text::Small), Color::text, 13, 3, true, false);
        const int size = int(box.height() - labelH - 12);
        drawPicture(p, picture(f.pictures.value(m_shiny ? "art_s" : "art"), size), QPointF(box.center().x(), box.top() + 5 + size / 2.0));
        drawParagraph(p, QRectF(label.left(), box.bottom() - labelH - 4, label.width(), 0), f.label, pokeFont(Text::Small), selected ? Color::text : Color::soft, 13, 3, true);
    }
    return top + 8 + (forms.size() + 2) / 3 * height + 2;
}

// ===================== MORE > SIZE =====================

void PokedexWidget::drawSizeChart(QPainter& p) {
    m_scrollMax = 0;
    const double top = PAGE_Y + SUBTABS, floor = TABS_Y - 62;
    drawGlow(p, QRectF(0, top, W, floor - top));
    const double tall = form().heightM;
    const QString path = form().pictures.value(m_shiny ? "art_s" : "art");
    const QPixmap art = picture(path, 300);
    if (tall <= 0) return drawNothing(p, "No size data");
    if (art.isNull()) return drawNothing(p, m_images->failed(path) ? "No picture" : "Loading...");

    // How many pixels is a meter? Both have to fit, in height and side by side.
    const double personShape = 94.0 / 220, artShape = double(art.width()) / art.height();
    double scale = (floor - top - 20) / qMax(tall, PERSON_M);
    scale = qMin(scale, (W - 74) / (tall * artShape + PERSON_M * personShape));

    // Lines at a round distance, so there are about 2 to 6 of them
    double step = 0.5;
    for (double s : {0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0}) {
        step = s;
        if ((floor - top) / (s * scale) <= 6) break;
    }
    for (int i = 1; floor - i * step * scale > top + 10; i++) {
        const double y = qRound(floor - i * step * scale) + 0.5;
        p.setPen(QPen(withAlpha(Qt::white, 0.28), 1, Qt::DashLine));
        p.drawLine(QPointF(46, y), QPointF(W - 8, y));
        drawText(p, QRectF(8, y - 8, 38, 16), QString::number(i * step, 'f', step < 1 ? 1 : 0) + "m", pokeFont(Text::Small), Color::dim);
    }

    const double personH = qMax(3.0, PERSON_M * scale), personW = personH * personShape;
    const double h = qMax(2.0, tall * scale), w = h * artShape;
    const double gap = (W - 46 - personW - w) / 3;
    const double personX = 46 + gap;
    drawIcon(p, Icon::Person, QRectF(personX, floor - personH, personW, personH), Color::person);
    const double pixels = qMax(w, h) * devicePixelRatioF();
    const QPixmap fitting = pixels < 150 ? picture(path, qMax(2, qRound(qMax(w, h)))) : art;        // a small one, made smoothly
    p.drawPixmap(QRectF(personX + personW + gap, floor - h, w, h), fitting, QRectF(fitting.rect()));
    p.fillRect(QRectF(0, floor, W, 2), typeColor());

    drawText(p, QRectF(16, floor + 10, 120, 16), "PERSON", pokeFont(Text::Small, 1), Color::dim);
    drawText(p, QRectF(16, floor + 28, 120, 22), feetAndInches(PERSON_M), pokeFont(Text::Medium), Color::person);
    drawText(p, QRectF(110, floor + 10, W - 126, 16), pokemon().name.toUpper(), pokeFont(Text::Small, 1), Color::dim, RIGHT);
    drawText(p, QRectF(90, floor + 28, W - 106, 22), feetAndInches(tall) + " / " + meters(tall), pokeFont(Text::Medium), Color::text, RIGHT);
}

// ===================== MORE > TRAINERS =====================

double PokedexWidget::drawTrainers(QPainter& p, double top) {
    if (pokemon().trainers.isEmpty()) {
        drawNothing(p, "No notable trainers yet");
        return top;
    }
    double y = top + 8;
    for (const Trainer& t : pokemon().trainers) {
        drawBox(p, QRectF(8, y, W - 16, 46), 8, Color::panel, Color::line);
        p.setPen(Qt::NoPen);
        p.setBrush(mix(Color::panel, typeColor(), 0.6));
        p.drawEllipse(QPointF(34, y + 23), 15, 15);
        drawText(p, QRectF(19, y + 8, 30, 30), t.name.left(1), pokeFont(Text::Medium), Color::text, CENTER);
        drawText(p, QRectF(60, y + 5, W - 80, 20), t.name, pokeFont(Text::Medium), Color::text);
        drawText(p, QRectF(60, y + 25, W - 80, 16), t.role, pokeFont(Text::Small), Color::dim);
        y += 52;
    }
    return y + 2;
}

// ===================== MORE > ANIME =====================

double PokedexWidget::drawAnime(QPainter& p, double top) {
    if (pokemon().debuts.isEmpty()) {
        drawNothing(p, "Not in the anime yet", "as of December 2026");
        return top;
    }
    double y = top + 8;
    for (int i = 0; i < pokemon().debuts.size(); i++) {
        const Debut& d = pokemon().debuts[i];
        const bool isForm = !d.form.isEmpty();
        const QRectF text(22, y + 24, W - 42, 0);
        const double titleH = drawParagraph(p, text, d.title, pokeFont(Text::Body), Color::text, 18, 0, false, false);
        const QRectF box(8, y, W - 16, titleH + 48);
        drawBox(p, box, 8, Color::panel, Color::line);
        p.setPen(Qt::NoPen);
        p.setBrush(isForm ? Color::gold : Color::accent);
        p.drawRoundedRect(QRectF(8, y, 4, box.height()), 2, 2);
        if (isForm) drawText(p, QRectF(22, y + 6, W - 42, 16), pokemon().name + " (" + d.form + ")", pokeFont(Text::Small), Color::gold);
        else drawText(p, QRectF(22, y + 6, W - 42, 16), i == 0 ? "FIRST APPEARANCE" : "FIRST IN THE MAIN SHOW", pokeFont(Text::Small, 1), Color::dim);
        drawParagraph(p, text, d.title, pokeFont(Text::Body), Color::text, 18);
        drawText(p, QRectF(22, y + 25 + titleH, W - 42, 16), d.where, pokeFont(Text::Small), Color::dim);
        y += box.height() + 6;
    }
    return y + 2;
}

// ===================== THE LIST OF ALL POKEMON =====================

void PokedexWidget::drawList(QPainter& p) {
    // Search box and CLOSE
    p.fillRect(QRectF(0, NAME_Y, W, LIST_Y - NAME_Y), Color::surface);
    drawBox(p, QRectF(8, NAME_Y + 6, 232, 30), 6, Color::bg, Color::accent);
    drawIcon(p, Icon::Search, QRectF(15, NAME_Y + 14, 14, 14), Color::dim);
    const QRectF close(246, NAME_Y + 6, 66, 30);
    const bool overClose = clickable(close, [this] { closeList(); });
    drawBox(p, close, 6, Color::panel, overClose ? Color::accent : Color::line);
    drawText(p, close, "CLOSE", pokeFont(Text::Small, 1), overClose ? Color::accent : Color::soft, CENTER);

    // Generations, 1 to 9
    const bool searching = !m_search->text().trimmed().isEmpty();
    const int first = m_scroll / LIST_ROW;
    const int firstId = first < m_found.size() ? m_dex[m_found[first]].id : 0;
    drawText(p, QRectF(10, NAME_Y + 43, 30, 30), "GEN", pokeFont(Text::Small, 1), Color::dim);
    for (int g = 0; g < GEN_COUNT; g++) {
        const QRectF area(44 + g * 30, NAME_Y + 44, 27, 28);
        const bool active = !searching && firstId >= GEN_STARTS[g] && firstId < GEN_STARTS[g + 1];
        const bool over = clickable(area, [this, g] {
            m_search->clear();
            scrollTo((GEN_STARTS[g] - 1) * LIST_ROW);
        });
        drawBox(p, area, 6, active ? Color::accent : Color::panel, active || over ? Color::accent : Color::line);
        drawText(p, area, QString::number(g + 1), pokeFont(Text::Body), active ? Color::text : Color::soft, CENTER);
    }
    p.fillRect(QRectF(0, LIST_Y - 1, W, 1), Color::line);

    // The rows you can see right now
    const QRectF area(0, LIST_Y, W, FOOTER_Y - LIST_Y);
    if (m_found.isEmpty()) {
        drawNothing(p, "Nothing found", "Try part of a name, a number or a type");
        return;
    }
    p.save();
    p.setClipRect(area, Qt::IntersectClip);
    m_clip = area;
    for (int i = first; i < m_found.size(); i++) {
        const QRectF row(0, LIST_Y + i * LIST_ROW - m_scroll, W, LIST_ROW - 1);
        if (row.top() >= FOOTER_Y) break;
        const Pokemon& one = m_dex[m_found[i]];
        const Form& f = one.forms[0];
        const bool over = clickable(row, [this, position = m_found[i]] { goTo(position); });
        const QColor plain = i % 2 ? Color::bg : Color::surface;
        p.fillRect(row, i == m_pick ? mix(Color::bg, Color::accent, 0.28) : over ? mix(plain, Qt::white, 0.07) : plain);
        p.fillRect(QRectF(0, row.top(), 4, row.height()), f.types.isEmpty() ? Color::dim : colorOfType(f.types[0]));
        drawPicture(p, picture(f.pictures.value("pixel"), 44), QPointF(36, row.center().y()));
        drawText(p, QRectF(68, row.top() + 6, 80, 15), dexNumber(one.id), pokeFont(Text::Small), Color::dim);
        drawText(p, QRectF(68, row.top() + 22, 168, 20), one.name, pokeFont(Text::Medium), Color::text);
        for (int t = 0; t < f.types.size() && t < 2; t++) {
            const double y = row.top() + (f.types.size() > 1 ? 8 + t * 16 : 16);
            drawText(p, QRectF(W - 100, y, 88, 15), f.types[t].toUpper(), pokeFont(Text::Small), readable(colorOfType(f.types[t])), RIGHT);
        }
    }
    m_clip = QRectF(0, 0, W, H);
    p.restore();
    drawScrollBar(p, area);
}
