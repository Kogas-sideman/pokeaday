#include "Tracker.h"

#include <QStringList>
#include <algorithm>

static QSet<int> loadSet(const QSettings& store, const char* key) {
    QSet<int> set;
    for (const QString& text : store.value(key).toStringList()) {
        bool ok = false;
        const int n = text.toInt(&ok);
        if (ok && n > 0) set.insert(n);
    }
    return set;
}

Tracker::Tracker(QSettings& store, QObject* parent) : QObject(parent), m_store(store) {
    m_seen = loadSet(store, "seenIds");
    m_forms = loadSet(store, "formsSeen");
    // Each shiny is saved as "yyyy-MM-dd|species|key". Anything that doesn't read right is skipped.
    for (const QString& line : store.value("shinies").toStringList()) {
        const QStringList parts = line.split('|');
        if (parts.size() != 3) continue;
        bool speciesOk = false, keyOk = false;
        const Shiny shiny{QDate::fromString(parts[0], Qt::ISODate), parts[1].toInt(&speciesOk), parts[2].toInt(&keyOk)};
        if (!shiny.date.isValid() || !speciesOk || !keyOk) continue;
        if (std::any_of(m_shinies.begin(), m_shinies.end(), [&](const Shiny& s) { return s.date == shiny.date; }))
            continue;
        m_shinies << shiny;
    }
    std::sort(m_shinies.begin(), m_shinies.end(), [](const Shiny& a, const Shiny& b) { return a.date < b.date; });
}

void Tracker::save(QSettings& store, const char* key, const QSet<int>& set) {
    QList<int> sorted(set.begin(), set.end());
    std::sort(sorted.begin(), sorted.end());
    QStringList list;
    for (int n : sorted) list << QString::number(n);
    store.setValue(key, list);
}

void Tracker::markSeen(int id) {
    if (m_seen.contains(id)) return;
    m_seen.insert(id);
    save(m_store, "seenIds", m_seen);
    emit seenChanged();
}

void Tracker::markFormSeen(int key) {
    if (m_forms.contains(key)) return;
    m_forms.insert(key);
    save(m_store, "formsSeen", m_forms);
    emit seenChanged();
}

void Tracker::addShiny(const QDate& day, int species, int key) {
    if (!day.isValid()) return;
    for (const Shiny& s : m_shinies)
        if (s.date == day) return;
    m_shinies << Shiny{day, species, key};
    std::sort(m_shinies.begin(), m_shinies.end(), [](const Shiny& a, const Shiny& b) { return a.date < b.date; });
    QStringList list;
    for (const Shiny& s : m_shinies)
        list << QString("%1|%2|%3").arg(s.date.toString(Qt::ISODate)).arg(s.species).arg(s.key);
    m_store.setValue("shinies", list);
    emit seenChanged();
}

QVariantList Tracker::shinies() const {
    QVariantList list;
    for (auto s = m_shinies.crbegin(); s != m_shinies.crend(); ++s)
        list << QVariantMap{{"date", s->date}, {"species", s->species}, {"key", s->key}};
    return list;
}

QVariantList Tracker::achievements() const {
    // Fancier balls as they go
    static const struct {
        int goal;
        const char* ball;
    } milestones[] = {{10, "poke-ball"},   {25, "premier-ball"}, {50, "great-ball"},   {75, "ultra-ball"},
                      {100, "luxury-ball"}, {250, "timer-ball"},  {500, "quick-ball"},  {800, "dusk-ball"},
                      {1000, "cherish-ball"}, {1025, "master-ball"}};
    QVariantList list;
    const int seen = seenCount();
    for (const auto& m : milestones) {
        const QString title = m.goal == 1025 ? tr("Every Pokémon") : tr("%1 Pokémon").arg(m.goal);
        list << QVariantMap{{"title", title}, {"ball", m.ball}, {"goal", m.goal},
                            {"progress", std::min(seen, m.goal)}, {"earned", seen >= m.goal}};
    }
    const int forms = formsSeenCount();
    list << QVariantMap{{"title", tr("Every form")}, {"ball", "beast-ball"}, {"goal", m_extraForms},
                        {"progress", std::min(forms, m_extraForms)}, {"earned", m_extraForms > 0 && forms >= m_extraForms}};
    return list;
}
