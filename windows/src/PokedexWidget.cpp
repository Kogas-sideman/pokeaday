#include "PokedexWidget.h"
#include "GameFilter.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QRandomGenerator>
#include <QScreen>
#include <QSettings>
#include <QWheelEvent>
#include <QtMath>

using namespace Layout;

// ===================== STARTING UP =====================

PokedexWidget::PokedexWidget(bool tv, QWidget* parent)
    : QWidget(parent, tv ? Qt::Widget : Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
    , m_dex(loadDex())
    , m_tv(tv)
{
    if (m_dex.isEmpty()) qFatal("The Pokemon data is missing from the app. Build it again.");

    setWindowTitle("Pokédex");
    setMouseTracking(true);             // so buttons can light up under the mouse
    setFocusPolicy(Qt::StrongFocus);

    m_images = new ImageStore(this);
    connect(m_images, &ImageStore::arrived, this, [this] {
        updateMovie();
        update();
    });

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText("Name, number or type");
    m_search->setFont(pokeFont(Text::Body));
    m_search->setMaxLength(24);
    m_search->setContextMenuPolicy(Qt::NoContextMenu);
    m_search->setStyleSheet("QLineEdit { background: transparent; border: none; color: #F2F2F2; selection-background-color: #E0453A; }");
    m_search->installEventFilter(this);
    m_search->hide();
    connect(m_search, &QLineEdit::textChanged, this, &PokedexWidget::updateFound);

    m_sparkle = new ShinySparkle(this);

    m_tracker = new DexTrackerPanel(m_images, this);
    m_tracker->hide();
    connect(m_tracker, &DexTrackerPanel::pokemonClicked, this, [this](int id) {
        m_tracker->hide();
        goToId(id);
    });

    m_games = GameFilter::loadSavedGames();
    m_style = qBound(0, QSettings().value("style", 0).toInt(), int(StyleCount) - 1);
    setWide(m_tv || QSettings().value("wide", false).toBool());          // a TV is always wide
    goToToday();

    connect(&m_clock, &QTimer::timeout, this, &PokedexWidget::tick);
    m_clock.start(1000);
}

void PokedexWidget::tick() {
    if (QDate::currentDate() != m_today) goToToday();       // it's past midnight: a new Pokemon!
    else if (m_wide) update(0, 0, WIDE_W, HEADER);          // just the countdown
    else update(0, HEADER, TALL_W, NAME_Y - HEADER);
}

// ===================== GOING PLACES =====================

void PokedexWidget::goTo(int position) {
    const int count = m_dex.size();
    m_current = (position % count + count) % count;
    m_form = m_entry = 0;
    m_scroll = 0;
    closeList();
    filterEntries();
    updateMovie();
    update();
}

void PokedexWidget::goToId(int id) {
    for (int i = 0; i < m_dex.size(); i++) {
        if (m_dex[i].id == id) return goTo(i);
    }
}

void PokedexWidget::goToToday() {
    m_today = QDate::currentDate();
    m_shiny = isShinyDay(m_today);
    m_page = m_wide ? PageDex : PageArt;
    const int id = pokemonOfTheDay(m_today);
    DexTrackerData::markSeen(id);
    goToId(id);
    if (m_shiny) QTimer::singleShot(800, m_sparkle, &ShinySparkle::play);       // after the picture is there
}

void PokedexWidget::goToRandom() {
    goTo(QRandomGenerator::global()->bounded(int(m_dex.size())));
}

void PokedexWidget::chooseForm(int index) {
    m_form = index;
    if (!m_wide) return openPage(PageArt);                  // show it off
    updateMovie();                                          // the wide window shows it already
    update();
}

void PokedexWidget::openPage(int page) {
    const int from = m_page;
    m_page = (page + PageCount) % PageCount;
    if (m_wide && m_page == PageArt) m_page = page < from ? PageMore : PageDex;      // the picture is always there
    m_scroll = 0;
    updateMovie();
    update();
}

void PokedexWidget::setStyle(int style) {
    m_style = style;
    QSettings().setValue("style", style);
    updateMovie();
    update();
}

void PokedexWidget::toggleShiny() {
    m_shiny = !m_shiny;
    updateMovie();
    update();
}

void PokedexWidget::turnEntry(int direction) {
    if (m_entries.size() < 2) return;
    const int count = m_entries.size();
    m_entry = (m_entry + direction + count) % count;
    update();
}

void PokedexWidget::scrollTo(int position) {
    m_scroll = qBound(0, position, m_scrollMax);
    update();
}

// ===================== THE LIST AND SEARCH =====================

void PokedexWidget::openList(const QString& search) {
    m_listOpen = true;
    m_search->show();
    m_search->setFocus();
    if (m_search->text() == search) updateFound();          // otherwise setText does it
    else m_search->setText(search);
    updateMovie();
}

void PokedexWidget::closeList() {
    if (!m_listOpen) return;
    m_listOpen = false;
    m_search->hide();
    setFocus();
    m_scroll = 0;
    updateMovie();
    update();
}

void PokedexWidget::updateFound() {
    const QString text = m_search->text().trimmed().toLower();
    bool isNumber = false;
    const int number = QString(text).remove('#').toInt(&isNumber);
    m_found.clear();
    QVector<int> less;                  // names with the text in the middle go after ones that start with it
    for (int i = 0; i < m_dex.size(); i++) {
        const Pokemon& p = m_dex[i];
        const QString name = p.name.toLower().replace(QChar(0xE9), 'e');            // so "flabebe" finds Flabébé
        if (text.isEmpty() || name.startsWith(QString(text).replace(QChar(0xE9), 'e'))) m_found << i;
        else if (isNumber ? p.id == number : (name.contains(text) || p.forms[0].types.contains(text))) less << i;
    }
    m_found << less;
    m_scrollMax = qMax(0, int(m_found.size()) * LIST_ROW - (FOOTER_Y - LIST_Y));
    m_pick = text.isEmpty() ? m_current : 0;
    scrollTo(text.isEmpty() ? (m_current - 3) * LIST_ROW : 0);
}

void PokedexWidget::movePick(int direction) {
    if (m_found.isEmpty()) return;
    m_pick = qBound(0, m_pick + direction, int(m_found.size()) - 1);
    const int top = m_pick * LIST_ROW, room = FOOTER_Y - LIST_Y;
    if (top < m_scroll) scrollTo(top);
    else if (top + LIST_ROW > m_scroll + room) scrollTo(top + LIST_ROW - room);
    update();
}

// ===================== SETTINGS AND TRACKER =====================

// Switches between the tall window and the wide one
void PokedexWidget::setWide(bool wide) {
    const QRect before = geometry();
    m_wide = wide;
    if (!m_tv) QSettings().setValue("wide", wide);          // the TV doesn't change what the desktop app remembers
    closeList();
    if (wide && m_page == PageArt) m_page = PageDex;
    useColumn(wide ? WideRight : Tall);
    setFixedSize(wide ? WIDE_W : TALL_W, wide ? WIDE_H : TALL_H);
    m_search->setGeometry(int(m_offset.x()) + 36, NAME_Y + 7, 200, 28);
    m_sparkle->setGeometry(artArea());
    m_tracker->setGeometry(rect());

    // Keep the bottom-right corner where it was, but stay on the screen
    if (isVisible() && !m_tv) {
        QRect after(QPoint(), size());
        after.moveBottomRight(before.bottomRight());
        const QRect screen = this->screen()->availableGeometry();
        // If the window is bigger than the screen, line it up with the top left instead
        after.moveLeft(qMax(screen.left(), qMin(after.left(), screen.right() - after.width() + 1)));
        after.moveTop(qMax(screen.top(), qMin(after.top(), screen.bottom() - after.height() + 1)));
        move(after.topLeft());
    }
    m_scroll = 0;
    updateMovie();
    update();
}

void PokedexWidget::openSettings() {
    GameFilter dialog(m_games, this);
    dialog.move(mapToGlobal(QPoint((width() - dialog.width()) / 2, (height() - dialog.height()) / 2)));
    if (dialog.exec() != QDialog::Accepted) return;
    m_games = dialog.selectedGames();
    GameFilter::saveGames(m_games);
    filterEntries();
    update();
}

void PokedexWidget::openTracker() {
    closeList();
    m_tracker->refresh();
    m_tracker->show();
    m_tracker->raise();
}

// Keeps only the games you picked. If that leaves nothing, shows them all.
void PokedexWidget::filterEntries() {
    m_entry = 0;
    m_entries.clear();
    for (const DexEntry& entry : pokemon().entries) {
        DexEntry kept{entry.text, {}};
        for (const QString& game : entry.games) if (m_games.contains(game)) kept.games << game;
        if (!kept.games.isEmpty()) m_entries << kept;
    }
    if (m_entries.isEmpty()) m_entries = pokemon().entries;
}

// ===================== MOVING SPRITE =====================

// Starts, changes or stops the moving sprite, depending on what's on screen
void PokedexWidget::updateMovie() {
    QString path;
    const bool showing = m_wide || (m_page == PageArt && !m_listOpen);      // the wide window always shows it
    if (showing && m_style == StylePixel) path = form().pictures.value(m_shiny ? "anim_s" : "anim");
    if (path == m_moviePath && (m_movie || path.isEmpty())) return;
    m_movie.reset();
    m_moviePath = path;
    if (path.isEmpty()) return;
    const QString file = m_images->file(path);
    if (file.isEmpty()) return;                             // still downloading: arrived() brings us back here
    m_movie = std::make_unique<QMovie>(file);
    connect(m_movie.get(), &QMovie::frameChanged, this, [this] { update(artArea()); });
    connect(m_movie.get(), &QMovie::finished, m_movie.get(), &QMovie::start);       // some only play once
    m_movie->start();
}

// ===================== MOUSE =====================

bool PokedexWidget::clickable(const QRectF& area, std::function<void()> action) {
    const QRectF visible = area.intersected(m_clip).translated(m_offset);       // in the window
    if (visible.isEmpty()) return false;
    m_hotspots.append({visible, std::move(action)});
    return visible.contains(m_mouse);
}

const PokedexWidget::Hotspot* PokedexWidget::hotspotAt(const QPointF& point) const {
    for (int i = m_hotspots.size() - 1; i >= 0; i--) {      // the last one drawn is on top
        if (m_hotspots[i].area.contains(point)) return &m_hotspots[i];
    }
    return nullptr;
}

void PokedexWidget::updateHover() {
    const Hotspot* spot = hotspotAt(m_mouse);
    const QRectF area = spot ? spot->area : QRectF();
    if (area == m_hovered) return;
    m_hovered = area;
    setCursor(spot ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void PokedexWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    m_mouse = e->position();
    const Hotspot* spot = hotspotAt(m_mouse);
    m_pressed = spot ? spot->area : QRectF();
    if (!spot && m_mouse.y() < NAME_Y && !m_tv) {           // drag the window by its top
        m_dragging = true;
        m_dragFrom = e->globalPosition().toPoint() - frameGeometry().topLeft();
    }
}

void PokedexWidget::mouseMoveEvent(QMouseEvent* e) {
    m_mouse = e->position();
    if (m_dragging) move(e->globalPosition().toPoint() - m_dragFrom);
    else updateHover();
}

void PokedexWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    m_dragging = false;
    m_mouse = e->position();
    const Hotspot* spot = hotspotAt(m_mouse);
    if (!spot || spot->area != m_pressed) return;           // let go somewhere else: never mind
    const std::function<void()> action = spot->action;      // a copy, because drawing again replaces them all
    action();
}

void PokedexWidget::leaveEvent(QEvent*) {
    m_mouse = QPointF(-1, -1);
    updateHover();
}

void PokedexWidget::wheelEvent(QWheelEvent* e) {
    const int turned = e->angleDelta().y();                 // 120 for each click of the wheel
    if (turned == 0) return;
    if (!m_listOpen && m_page == PageDex) turnEntry(turned > 0 ? -1 : 1);
    else scrollTo(m_scroll - turned * (m_listOpen ? LIST_ROW * 3 : 60) / 120);
    e->accept();
}

// ===================== KEYBOARD =====================

void PokedexWidget::keyPressEvent(QKeyEvent* e) {
    if (m_tracker->isVisible()) {
        if (e->key() == Qt::Key_Escape) m_tracker->hide();
        return;
    }
    const bool plain = !(e->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier));
    switch (e->key()) {
        case Qt::Key_Left:   goTo(m_current - 1); break;
        case Qt::Key_Right:  goTo(m_current + 1); break;
        case Qt::Key_Up:     if (m_page == PageDex) turnEntry(-1); else scrollTo(m_scroll - 60); break;
        case Qt::Key_Down:   if (m_page == PageDex) turnEntry(1); else scrollTo(m_scroll + 60); break;
        case Qt::Key_PageUp:   openPage(m_page - 1); break;
        case Qt::Key_PageDown: openPage(m_page + 1); break;
        case Qt::Key_Home:   goToToday(); break;
        default:
            // Just start typing a name to search
            if (plain && !e->text().isEmpty() && e->text()[0].isLetterOrNumber()) openList(e->text());
            else QWidget::keyPressEvent(e);
    }
}

// Keys while you're typing in the search box
bool PokedexWidget::eventFilter(QObject* object, QEvent* event) {
    if (object != m_search || event->type() != QEvent::KeyPress) return QWidget::eventFilter(object, event);
    switch (static_cast<QKeyEvent*>(event)->key()) {
        case Qt::Key_Escape:   closeList(); return true;
        case Qt::Key_Up:       movePick(-1); return true;
        case Qt::Key_Down:     movePick(1); return true;
        case Qt::Key_PageUp:   movePick(-9); return true;
        case Qt::Key_PageDown: movePick(9); return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (m_pick < m_found.size()) goTo(m_found[m_pick]);
            return true;
        default: return QWidget::eventFilter(object, event);
    }
}
