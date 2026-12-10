// Tracker.h - which Pokemon you've had as your daily Pokemon. The dex tracker screen shows this.
// It's saved in the same place the old app saved it, so nobody's list is lost.
#pragma once

#include <QObject>
#include <QSet>
#include <QSettings>

class Tracker : public QObject {
    Q_OBJECT
    Q_PROPERTY(int seenCount READ seenCount NOTIFY seenChanged)

public:
    // The app passes QSettings("PokeADay", "DexTracker"); the tests pass a file
    explicit Tracker(QSettings& store, QObject* parent = nullptr);

    int seenCount() const { return int(m_seen.size()); }
    Q_INVOKABLE bool seen(int id) const { return m_seen.contains(id); }
    void markSeen(int id);

signals:
    void seenChanged();

private:
    QSettings& m_store;
    QSet<int> m_seen;
};
