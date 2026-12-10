#include "DexState.h"

#include <QRandomGenerator>

#include "AppSettings.h"
#include "PokemonData.h"
#include "Regions.h"
#include "Tracker.h"

// ===================== TURNING THE DATA INTO WHAT QML READS =====================

static QVariantMap formMap(const Form& f) {
    QVariantList stats;
    for (int s : f.stats) stats << s;
    QVariantMap pictures;
    for (auto it = f.pictures.begin(); it != f.pictures.end(); ++it) pictures[it.key()] = it.value();
    return {{"key", f.key}, {"label", f.label}, {"types", f.types}, {"abilities", f.abilities},
            {"heightM", f.heightM}, {"weightKg", f.weightKg}, {"stats", stats}, {"pictures", pictures}};
}

static QVariantMap pokemonMap(const Pokemon& p) {
    QVariantList forms, evolutions, debuts, trainers;
    for (const Form& f : p.forms) forms << formMap(f);
    for (const Evolution& e : p.evolutions)
        evolutions << QVariantMap{{"id", e.id}, {"name", e.name}, {"from", e.from}, {"how", e.how}};
    for (const Debut& d : p.debuts) debuts << QVariantMap{{"form", d.form}, {"where", d.where}, {"title", d.title}};
    for (const Trainer& t : p.trainers) trainers << QVariantMap{{"name", t.name}, {"role", t.role}};
    return {{"id", p.id}, {"number", QString("#%1").arg(p.id, 4, 10, QChar('0'))}, {"name", p.name},
            {"genus", p.genus}, {"rank", p.rank}, {"forms", forms}, {"evolutions", evolutions},
            {"debuts", debuts}, {"trainers", trainers}};
}

// ===================== STARTING UP =====================

DexState::DexState(AppSettings& settings, Tracker& tracker, QObject* parent)
    : QObject(parent), m_settings(settings), m_tracker(tracker), m_dex(loadDex()) {
    if (m_dex.isEmpty()) qFatal("The Pokemon data is missing from the app. Build it again.");
    connect(&m_settings, &AppSettings::regionChanged, this, [this] {
        refreshEntries();
        emit changed();
    });
    m_midnight.setSingleShot(true);
    connect(&m_midnight, &QTimer::timeout, this, [this] {
        if (QDate::currentDate() != m_today) today();           // a new day: a new Pokemon!
        else startDay();                                        // woke up a little early, wait again
    });
    m_dayCheck.setInterval(30000);
    connect(&m_dayCheck, &QTimer::timeout, this, &DexState::checkDay);
    m_dayCheck.start();
    startDay();
    m_tracker.markSeen(m_todayId);                  // opening the app counts as seeing today's Pokemon
    m_id = m_todayId;
    refresh();
}

void DexState::checkDay() {
    if (QDate::currentDate() != m_today) today();
}

void DexState::startDay() {
    m_today = QDate::currentDate();
    m_todayId = pokemonOfTheDay(m_today);
    m_shinyDay = isShinyDay(m_today);
    m_nextDay = m_today.addDays(1).startOfDay();
    m_midnight.start(int(qBound(qint64(1000), QDateTime::currentDateTime().msecsTo(m_nextDay) + 500, qint64(86400000))));
    emit dayChanged();
}

// ===================== GOING PLACES =====================

void DexState::goTo(int id) {
    if (id < 1 || id > m_dex.size()) return;
    m_id = id;
    m_form = 0;
    refresh();
}

void DexState::next() { goTo(m_id % int(m_dex.size()) + 1); }
void DexState::previous() { goTo(m_id == 1 ? int(m_dex.size()) : m_id - 1); }
void DexState::random() { goTo(QRandomGenerator::global()->bounded(1, int(m_dex.size()) + 1)); }

void DexState::today() {
    if (QDate::currentDate() != m_today) startDay();
    m_tracker.markSeen(m_todayId);
    goTo(m_todayId);
}

void DexState::chooseForm(int index) {
    if (index < 0 || index >= m_dex[m_id - 1].forms.size()) return;
    m_form = index;
    refresh();
}

// ===================== TELLING THE SCREENS =====================

void DexState::refresh() {
    m_pokemon = pokemonMap(m_dex[m_id - 1]);
    refreshEntries();
    emit changed();
}

void DexState::refreshEntries() {
    m_entries.clear();
    for (const DexEntry& e : entriesFor(m_dex[m_id - 1].entries, m_settings.region(), &m_fellBack))
        m_entries << QVariantMap{{"text", e.text}, {"games", e.games}};
}

QVariantMap DexState::brief(int id) const {
    if (id < 1 || id > m_dex.size()) return {};
    const Pokemon& p = m_dex[id - 1];
    const Form& f = p.forms[0];
    return {{"id", p.id}, {"name", p.name}, {"types", f.types}, {"art", f.pictures.value("art")},
            {"art_s", f.pictures.value("art_s")}, {"pixel", f.pictures.value("pixel")}};
}

// ===================== GAMES =====================

QString DexState::gameName(const QString& game) const {
    return GameData::displayNames().value(game, game);
}

QColor DexState::gameColor(const QString& game) const {
    QColor color = GameData::gameColors().value(game, QColor("#C4C4C8"));
    // Dark colors are made lighter until they're easy to read on the dark background
    auto brightness = [](const QColor& c) { return 0.3 * c.red() + 0.59 * c.green() + 0.11 * c.blue(); };
    for (int i = 0; i < 20 && brightness(color) < 120; i++)
        color = QColor::fromRgbF(color.redF() + (1 - color.redF()) * 0.08, color.greenF() + (1 - color.greenF()) * 0.08,
                                 color.blueF() + (1 - color.blueF()) * 0.08);
    return color;
}
