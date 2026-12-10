#include "Deck.h"

#include <QSet>
#include <QStringList>
#include <random>

// Shuffles by hand rather than with std::shuffle, which can give a different order on another compiler
QVector<int> shuffledKeys(QVector<int> keys, quint64 seed) {
    std::mt19937_64 random(seed);
    for (int i = int(keys.size()) - 1; i > 0; --i) {
        const int j = int(random() % quint64(i + 1));
        std::swap(keys[i], keys[j]);
    }
    return keys;
}

// SplitMix64: mixes a number up so that nearby inputs give unrelated outputs
static quint64 mix(quint64 x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

bool personalShinyDay(quint32 trainerId, const QDate& day) {
    const quint64 mixed = mix((quint64(trainerId) << 32) | quint32(day.toJulianDay()));
    return (mixed & 0xFF) < 13;  // 13 in 256, about 1 in 20
}

static quint64 lapSeed(quint32 trainerId, int lap) {
    return quint64(trainerId) * 1000003ULL + quint64(lap);
}

Deck::Deck(QSettings& store, const QVector<int>& keys, quint32 trainerId) : m_keys(keys), m_trainerId(trainerId) {
    const QSet<int> known(keys.begin(), keys.end());
    const QString saved = store.value("deck/order").toString();
    // Keep the saved order, skipping anything that isn't a card any more (or never was)
    QSet<int> used;
    for (const QString& part : saved.split(',', Qt::SkipEmptyParts)) {
        bool ok = false;
        const int key = part.trimmed().toInt(&ok);
        if (!ok || !known.contains(key) || used.contains(key)) continue;
        m_firstLap << key;
        used.insert(key);
    }
    // Cards that weren't in the saved order go at the end, shuffled too. That's every card the first
    // time (or if the saved order was nothing but junk), or new forms from a newer version.
    QVector<int> missing;
    for (int key : keys)
        if (!used.contains(key)) missing << key;
    m_firstLap += shuffledKeys(missing, lapSeed(trainerId, 0) ^ quint64(m_firstLap.size()));

    QStringList order;
    for (int key : m_firstLap) order << QString::number(key);
    const QString joined = order.join(',');
    if (joined != saved) store.setValue("deck/order", joined);
}

int Deck::keyForDay(int day) const {
    if (m_firstLap.isEmpty()) return 0;
    if (day < 0) day = 0;
    const int lap = day / int(m_firstLap.size());
    const int card = day % int(m_firstLap.size());
    if (lap == 0) return m_firstLap[card];
    if (lap != m_cachedLap) {
        m_cached = shuffledKeys(m_firstLap, lapSeed(m_trainerId, lap));
        m_cachedLap = lap;
    }
    return m_cached[card];
}
