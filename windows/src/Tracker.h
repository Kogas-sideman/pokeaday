// Tracker.h - which Pokémon (and which extra forms) you've had as your daily Pokémon, your shinies,
// and the achievements they earn. The dex tracker and the trainer card show this.
// The seen list is saved in the same place the old app saved it, so nobody's list is lost.
#pragma once

#include <QDate>
#include <QObject>
#include <QSet>
#include <QSettings>
#include <QVariantList>

class Tracker : public QObject {
    Q_OBJECT
    Q_PROPERTY(int seenCount READ seenCount NOTIFY seenChanged)
    Q_PROPERTY(int formsSeenCount READ formsSeenCount NOTIFY seenChanged)
    Q_PROPERTY(int shinyCount READ shinyCount NOTIFY seenChanged)
    Q_PROPERTY(QVariantList shinies READ shinies NOTIFY seenChanged)
    Q_PROPERTY(QVariantList achievements READ achievements NOTIFY seenChanged)

public:
    // The app passes QSettings("PokeADay", "DexTracker"); the tests pass a file
    explicit Tracker(QSettings& store, QObject* parent = nullptr);

    int seenCount() const { return int(m_seen.size()); }
    Q_INVOKABLE bool seen(int id) const { return m_seen.contains(id); }
    void markSeen(int id);

    // Extra forms (Alolan Vulpix, Mega Charizard X...), by their key. Plain Pokémon go in markSeen.
    int formsSeenCount() const { return int(m_forms.size()); }
    void markFormSeen(int key);
    void setExtraFormCount(int count) { m_extraForms = count; }

    // One shiny a day at most. Newest first, each {date, species, key}.
    void addShiny(const QDate& day, int species, int key);
    int shinyCount() const { return int(m_shinies.size()); }
    QVariantList shinies() const;

    // Each {title, ball, goal, progress, earned}: ten for Pokémon seen, then one for every extra form
    QVariantList achievements() const;

signals:
    void seenChanged();

private:
    struct Shiny {
        QDate date;
        int species;
        int key;
    };
    static void save(QSettings& store, const char* key, const QSet<int>& set);

    QSettings& m_store;
    QSet<int> m_seen;
    QSet<int> m_forms;
    QVector<Shiny> m_shinies;  // oldest first
    int m_extraForms = 485;
};
