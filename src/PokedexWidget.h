// PokedexWidget.h - the whole window.
//
// The code is in two files:
//   PokedexWidget.cpp ... what happens when you click, scroll or type
//   Pages.cpp ........... what everything looks like
//
// How clicking works: while a page is being drawn, it calls clickable() for every button. That
// remembers where the button is and what it does. A click then just looks for the spot under the mouse.
#pragma once

#include <QDate>
#include <QLineEdit>
#include <QMovie>
#include <QTimer>
#include <QWidget>
#include <functional>
#include <memory>

#include "DexData.h"
#include "DexTracker.h"
#include "Draw.h"
#include "ImageStore.h"
#include "ShinySparkle.h"

class PokedexWidget : public QWidget {
    Q_OBJECT

public:
    explicit PokedexWidget(QWidget* parent = nullptr);

    enum Page { PageArt, PageDex, PageStats, PageEvo, PageForms, PageMore, PageCount };
    enum ArtStyle { StyleArt, StylePixel, Style3D, StyleCount };
    enum MoreView { MoreSize, MoreTrainers, MoreAnime, MoreCount };

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    // ===================== WHAT'S ON SCREEN =====================
    QVector<Pokemon> m_dex;             // every Pokemon
    int m_current = 0;                  // position in m_dex (not the dex number)
    int m_form = 0;                     // which of its forms, 0 is the normal one
    int m_page = PageArt;
    int m_style = StyleArt;
    bool m_shiny = false;
    int m_entry = 0;                    // which dex entry is showing
    int m_moreView = MoreSize;
    int m_scroll = 0;                   // how far down the page or list is, in pixels
    int m_scrollMax = 0;

    bool m_listOpen = false;            // the list of all Pokemon, on top of the page
    QVector<int> m_found;               // what's in the list: positions in m_dex
    int m_pick = 0;                     // the highlighted one

    QDate m_today;
    QSet<QString> m_games;              // which games' entries to show
    QVector<DexEntry> m_entries;        // the current Pokemon's entries from those games

    // ===================== PARTS =====================
    ImageStore* m_images;
    QLineEdit* m_search;
    DexTrackerPanel* m_tracker;
    ShinySparkle* m_sparkle;
    std::unique_ptr<QMovie> m_movie;    // the moving pixel sprite
    QString m_moviePath;
    QTimer m_clock;

    // ===================== CLICKING =====================
    struct Hotspot {
        QRectF area;
        std::function<void()> action;
    };
    QVector<Hotspot> m_hotspots;
    QRectF m_clip;                      // buttons outside this part don't count (scrolled away)
    QPointF m_mouse = QPointF(-1, -1);
    QRectF m_hovered, m_pressed;
    bool m_dragging = false;
    QPoint m_dragFrom;

    // Makes an area do something when clicked. Returns true if the mouse is over it.
    bool clickable(const QRectF& area, std::function<void()> action);
    const Hotspot* hotspotAt(const QPointF& point) const;
    void updateHover();

    // ===================== ACTIONS (PokedexWidget.cpp) =====================
    const Pokemon& pokemon() const { return m_dex[m_current]; }
    const Form& form() const { return pokemon().forms[m_form]; }
    void goTo(int position);            // goes around in a circle at both ends
    void goToId(int id);
    void goToToday();
    void goToRandom();
    void chooseForm(int index);
    void openPage(int page);
    void setStyle(int style);
    void toggleShiny();
    void turnEntry(int direction);
    void scrollTo(int position);
    void openList(const QString& search = QString());
    void closeList();
    void updateFound();
    void movePick(int direction);
    void openSettings();
    void openTracker();
    void filterEntries();
    void updateMovie();
    void tick();                        // once a second

    // ===================== DRAWING (Pages.cpp) =====================
    QString picturePath(const QString& style) const;        // of the current form, shiny or not
    QPixmap picture(const QString& path, int size);
    QRectF drawPicture(QPainter& p, const QPixmap& picture, const QPointF& center);
    QColor typeColor(int i = 0) const;
    void drawHeader(QPainter& p);
    void drawCountdown(QPainter& p);
    void drawNameBar(QPainter& p);
    void drawTabs(QPainter& p);
    void drawFooter(QPainter& p);
    void drawSubTabs(QPainter& p, const QStringList& labels, int selected, double width, const std::function<void(int)>& choose);
    void drawArrow(QPainter& p, const QRectF& area, Icon icon, const std::function<void()>& action);
    void drawTypes(QPainter& p, const QStringList& types, double x, double y, double width, bool centered);
    double drawGames(QPainter& p, const QStringList& games, const QRectF& area, bool oneLine);
    void drawGlow(QPainter& p, const QRectF& area);
    void drawNothing(QPainter& p, const QString& line1, const QString& line2 = QString());
    void drawScrollBar(QPainter& p, const QRectF& area);

    void drawArtPage(QPainter& p);
    void drawDexPage(QPainter& p);
    void drawStatsPage(QPainter& p);
    // These can be longer than the window. They start at y = top and return where they end.
    double drawEvoPage(QPainter& p, double top);
    double drawFormsPage(QPainter& p, double top);
    double drawTrainers(QPainter& p, double top);
    double drawAnime(QPainter& p, double top);
    void drawSizeChart(QPainter& p);
    void drawScrolling(QPainter& p, const QRectF& area, double (PokedexWidget::*draw)(QPainter&, double));
    void drawList(QPainter& p);
};

// ===================== LAYOUT =====================
// The window is 320 x 620, in strips from top to bottom

namespace Layout {
    const int W = 320, H = 620;
    const int HEADER = 36;              // 0: the light, the title and the buttons
    const int NAME_Y = 58;              // 36: countdown. 58: previous, name, next
    const int PAGE_Y = 108;             // the page itself
    const int TABS_Y = 532;
    const int FOOTER_Y = 582;           // RANDOM and TODAY
    const int SUBTABS = 30;             // the row of small tabs on the ART and MORE pages
    const int LIST_Y = 138;             // where the rows of the big list start
    const int LIST_ROW = 48;
}
