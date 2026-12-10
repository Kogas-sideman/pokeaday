#include "DexState.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>

#include "AppSettings.h"
#include "PokemonData.h"
#include "Regions.h"
#include "Tracker.h"
#include "TrainerProfile.h"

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
    for (const Trainer& t : p.trainers)
        trainers << QVariantMap{{"name", t.name}, {"role", t.role}, {"region", t.region}, {"source", t.source}};
    return {{"id", p.id}, {"number", QString("#%1").arg(p.id, 4, 10, QChar('0'))}, {"name", p.name},
            {"genus", p.genus}, {"rank", p.rank}, {"forms", forms}, {"evolutions", evolutions},
            {"debuts", debuts}, {"trainers", trainers}, {"anatomy", p.anatomy}};
}

// ===================== STARTING UP =====================

DexState::DexState(AppSettings& settings, Tracker& tracker, TrainerProfile& trainer, QObject* parent)
    : QObject(parent), m_settings(settings), m_tracker(tracker), m_trainer(trainer), m_dex(loadDex()) {
    if (m_dex.isEmpty()) qFatal("The Pokemon data is missing from the app. Build it again.");
    // Every form of every Pokemon is a card in your deck
    QVector<int> keys;
    for (const Pokemon& p : m_dex)
        for (int i = 0; i < p.forms.size(); ++i) {
            keys << p.forms[i].key;
            m_cards.insert(p.forms[i].key, {p.id, i});
        }
    m_tracker.setExtraFormCount(int(keys.size() - m_dex.size()));
    loadHabitats();
    m_deck = new Deck(m_trainer.store(), keys, m_trainer.id());
    connect(&m_settings, &AppSettings::regionChanged, this, [this] {
        refreshEntries();
        emit changed();
    });
    m_midnight.setSingleShot(true);
    connect(&m_midnight, &QTimer::timeout, this, [this] {
        if (currentDate() != m_today) today();                  // a new day: a new Pokemon!
        else startDay();                                        // woke up a little early, wait again
    });
    m_dayCheck.setInterval(30000);
    connect(&m_dayCheck, &QTimer::timeout, this, &DexState::checkDay);
    m_dayCheck.start();
    startDay();
    markToday();                                    // opening the app counts as seeing today's Pokemon
    m_id = m_todayId;
    m_form = m_todayForm;
    refresh();
}

DexState::~DexState() {
    delete m_deck;
}

QDate DexState::currentDate() const {
    return m_clock.isValid() ? m_clock : QDate::currentDate();
}

void DexState::checkDay() {
    if (currentDate() != m_today) today();
}

void DexState::setClockForTests(const QDate& day) {
    m_clock = day;
    checkDay();
}

void DexState::startDay() {
    m_today = currentDate();
    // Day 0 is the day you started. A clock set back before then just gives day 0 again.
    const qint64 day = qBound(qint64(0), m_trainer.startDate().daysTo(m_today), qint64(std::numeric_limits<int>::max()));
    m_todayKey = m_deck->keyForDay(int(day));
    const QPair<int, int> card = m_cards.value(m_todayKey, {1, 0});
    m_todayId = card.first;
    m_todayForm = card.second;
    m_shinyDay = personalShinyDay(m_trainer.id(), m_today);
    const bool pending = m_shinyDay && m_trainer.store().value("trainer/revealedOn").toString() != m_today.toString(Qt::ISODate);
    if (pending != m_revealPending) {
        m_revealPending = pending;
        emit revealChanged();
    }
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
    if (currentDate() != m_today) startDay();
    markToday();
    m_id = m_todayId;
    m_form = m_todayForm;
    refresh();
}

void DexState::markToday() {
    m_tracker.markSeen(m_todayId);
    if (m_todayForm > 0) m_tracker.markFormSeen(m_todayKey);
    if (m_shinyDay) m_tracker.addShiny(m_today, m_todayId, m_todayKey);
}

void DexState::revealSeen() {
    m_trainer.store().setValue("trainer/revealedOn", m_today.toString(Qt::ISODate));
    if (!m_revealPending) return;
    m_revealPending = false;
    emit revealChanged();
}

void DexState::pretendRevealForTests(bool pending) {
    if (pending) m_trainer.store().remove("trainer/revealedOn");
    m_revealPending = pending;
    emit revealChanged();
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

void DexState::loadHabitats() {
    QFile file(":/habitats.json");
    if (!file.open(QIODevice::ReadOnly)) qFatal("The habitat data is missing from the app. Build it again.");
    const QJsonObject data = QJsonDocument::fromJson(file.readAll()).object();
    m_biomes = data["biomes"].toArray().toVariantList();
    const QJsonObject pokemon = data["pokemon"].toObject();
    for (auto it = pokemon.begin(); it != pokemon.end(); ++it)
        m_speciesBiomes.insert(it.key().toInt(), it.value().toVariant().toStringList());
    const QJsonObject forms = data["forms"].toObject();
    for (auto it = forms.begin(); it != forms.end(); ++it)
        m_formBiomes.insert(it.key().toInt(), it.value().toVariant().toStringList());
}

QStringList DexState::livesHere() const {
    const Pokemon& p = m_dex[m_id - 1];
    const int key = p.forms.value(m_form).key;
    return m_formBiomes.contains(key) ? m_formBiomes[key] : m_speciesBiomes.value(m_id);
}

QVariantList DexState::livesIn(const QString& biome) const {
    QVariantList list;
    for (const Pokemon& p : m_dex) {
        if (m_speciesBiomes.value(p.id).contains(biome))
            list << QVariantMap{{"id", p.id}, {"key", p.forms[0].key}, {"name", p.name}, {"label", QString()}};
        for (int i = 1; i < p.forms.size(); ++i)
            if (m_formBiomes.value(p.forms[i].key).contains(biome))
                list << QVariantMap{{"id", p.id}, {"key", p.forms[i].key}, {"name", p.name}, {"label", p.forms[i].label}};
    }
    return list;
}

QVariantMap DexState::formBrief(int key) const {
    if (!m_cards.contains(key)) return {};
    const QPair<int, int> card = m_cards.value(key);
    const Pokemon& p = m_dex[card.first - 1];
    const Form& f = p.forms[card.second];
    return {{"id", p.id}, {"key", key}, {"name", p.name}, {"label", f.label},
            {"art", f.pictures.value("art")}, {"art_s", f.pictures.value("art_s")},
            {"pixel", f.pictures.value("pixel")}, {"pixel_s", f.pictures.value("pixel_s")}};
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
