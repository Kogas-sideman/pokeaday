// Deck.h - your own deck of daily Pokémon.
// Every form of every Pokémon is one card. Your Pokémon on day n (counting from the day you started)
// is card n. The deck is shuffled with your trainer ID, so everyone gets a different order, and nobody
// gets a repeat until the whole deck has gone by. Then it's shuffled again.
#pragma once

#include <QDate>
#include <QSettings>
#include <QVector>

// The same keys in a shuffled order. The same seed always gives the same order, on every computer.
QVector<int> shuffledKeys(QVector<int> keys, quint64 seed);

// Is this one of your shiny days? About 1 day in 20, and different for every trainer ID.
bool personalShinyDay(quint32 trainerId, const QDate& day);

class Deck {
public:
    // keys: every card's key, in dex order. The first lap's order is saved in store, so it never changes,
    // even if a later version shuffles differently.
    Deck(QSettings& store, const QVector<int>& keys, quint32 trainerId);

    // Day 0 is your first day. Days before that count as day 0.
    int keyForDay(int day) const;
    int size() const { return int(m_firstLap.size()); }

private:
    QVector<int> m_keys;      // in dex order
    QVector<int> m_firstLap;  // the saved order
    quint32 m_trainerId;
    mutable int m_cachedLap = -1;
    mutable QVector<int> m_cached;
};
