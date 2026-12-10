// Checks your deck of daily Pokémon: every card once before any repeats, the same order every
// time for the same trainer, a different order for someone else, and about 1 shiny day in 20.
#include <QSet>
#include <QTemporaryDir>
#include <QtTest>

#include "Deck.h"

static QVector<int> keysUpTo(int count) {
    QVector<int> keys;
    for (int k = 1; k <= count; ++k) keys << k;
    return keys;
}

class DeckTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file(const char* name) { return dir.filePath(name); }

private slots:
    void shuffleKeepsEveryKey() {
        const QVector<int> keys = keysUpTo(1510);
        const QVector<int> shuffled = shuffledKeys(keys, 42);
        QCOMPARE(shuffled.size(), 1510);
        QCOMPARE(QSet<int>(shuffled.begin(), shuffled.end()), QSet<int>(keys.begin(), keys.end()));
        QVERIFY(shuffled != keys);
    }

    void shuffleIsRepeatable() {
        const QVector<int> keys = keysUpTo(1510);
        QCOMPARE(shuffledKeys(keys, 7), shuffledKeys(keys, 7));
        QVERIFY(shuffledKeys(keys, 7) != shuffledKeys(keys, 8));
    }

    void firstLapHasNoRepeats() {
        QSettings store(file("lap0.ini"), QSettings::IniFormat);
        Deck deck(store, keysUpTo(1510), 12345);
        QCOMPARE(deck.size(), 1510);
        QSet<int> seen;
        for (int day = 0; day < 1510; ++day) seen.insert(deck.keyForDay(day));
        QCOMPARE(seen.size(), 1510);
    }

    void laterLapsReshuffle() {
        QSettings store(file("laps.ini"), QSettings::IniFormat);
        Deck deck(store, keysUpTo(1510), 12345);
        QSet<int> seen;
        bool differs = false;
        for (int day = 1510; day < 3020; ++day) {
            seen.insert(deck.keyForDay(day));
            if (deck.keyForDay(day) != deck.keyForDay(day - 1510)) differs = true;
        }
        QCOMPARE(seen.size(), 1510);
        QVERIFY(differs);
        // and lap 2 isn't lap 1 again
        bool lap2Differs = false;
        for (int day = 0; day < 1510; ++day)
            if (deck.keyForDay(3020 + day) != deck.keyForDay(1510 + day)) lap2Differs = true;
        QVERIFY(lap2Differs);
    }

    void orderIsSaved() {
        int day37;
        {
            QSettings store(file("saved.ini"), QSettings::IniFormat);
            Deck deck(store, keysUpTo(1510), 999);
            day37 = deck.keyForDay(37);
        }
        {
            QSettings store(file("saved.ini"), QSettings::IniFormat);
            QVERIFY(!store.value("deck/order").toString().isEmpty());
            Deck deck(store, keysUpTo(1510), 999);
            QCOMPARE(deck.keyForDay(37), day37);
        }
        // someone else's deck is in a different order
        QSettings other(file("other.ini"), QSettings::IniFormat);
        Deck theirs(other, keysUpTo(1510), 1000);
        bool differs = false;
        for (int day = 0; day < 30; ++day) {
            QSettings mine(file("saved.ini"), QSettings::IniFormat);
            if (Deck(mine, keysUpTo(1510), 999).keyForDay(day) != theirs.keyForDay(day)) differs = true;
        }
        QVERIFY(differs);
    }

    void newKeysGoLast() {
        QVector<int> firstTen;
        {
            QSettings store(file("grow.ini"), QSettings::IniFormat);
            Deck deck(store, keysUpTo(10), 5);
            for (int day = 0; day < 10; ++day) firstTen << deck.keyForDay(day);
        }
        QSettings store(file("grow.ini"), QSettings::IniFormat);
        Deck deck(store, keysUpTo(12), 5);
        QCOMPARE(deck.size(), 12);
        for (int day = 0; day < 10; ++day) QCOMPARE(deck.keyForDay(day), firstTen[day]);
        QCOMPARE(QSet<int>({deck.keyForDay(10), deck.keyForDay(11)}), QSet<int>({11, 12}));
    }

    // New cards at the end are shuffled too, not lined up in dex order
    void newKeysAreShuffled() {
        {
            QSettings store(file("tail.ini"), QSettings::IniFormat);
            Deck deck(store, keysUpTo(10), 5);
        }
        QSettings store(file("tail.ini"), QSettings::IniFormat);
        Deck deck(store, keysUpTo(200), 5);
        QVector<int> tail;
        for (int day = 10; day < 200; ++day) tail << deck.keyForDay(day);
        QVector<int> inOrder = tail;
        std::sort(inOrder.begin(), inOrder.end());
        QCOMPARE(inOrder.first(), 11);
        QCOMPARE(inOrder.last(), 200);
        QVERIFY(tail != inOrder);
    }

    // A saved order with nothing usable in it is shuffled fresh, not left in dex order
    void allJunkReshuffles() {
        QSettings store(file("alljunk.ini"), QSettings::IniFormat);
        store.setValue("deck/order", "abc,,-4,99999");
        Deck deck(store, keysUpTo(1510), 5);
        QVector<int> order;
        for (int day = 0; day < 1510; ++day) order << deck.keyForDay(day);
        QVERIFY(order != keysUpTo(1510));
        QSettings fresh(file("alljunk-fresh.ini"), QSettings::IniFormat);
        QCOMPARE(Deck(fresh, keysUpTo(1510), 5).keyForDay(0), order[0]);
    }

    void junkIsSkipped() {
        QSettings store(file("junk.ini"), QSettings::IniFormat);
        store.setValue("deck/order", "5,5,abc,99999,1");
        Deck deck(store, keysUpTo(6), 5);
        QCOMPARE(deck.size(), 6);
        QSet<int> seen;
        for (int day = 0; day < 6; ++day) seen.insert(deck.keyForDay(day));
        QCOMPARE(seen, QSet<int>({1, 2, 3, 4, 5, 6}));
        QCOMPARE(deck.keyForDay(0), 5);
        QCOMPARE(deck.keyForDay(1), 1);
    }

    void oddDays() {
        QSettings store(file("odd.ini"), QSettings::IniFormat);
        Deck deck(store, keysUpTo(1510), 77);
        QCOMPARE(deck.keyForDay(-40), deck.keyForDay(0));
        const int far = deck.keyForDay(1000000);
        QVERIFY(far >= 1 && far <= 1510);
        const int farther = deck.keyForDay(std::numeric_limits<int>::max());
        QVERIFY(farther >= 1 && farther <= 1510);
    }

    void shinyRate() {
        const QDate start(2026, 1, 1);
        int shiny = 0;
        for (int i = 0; i < 20000; ++i)
            if (personalShinyDay(4242, start.addDays(i))) ++shiny;
        const double rate = shiny / 20000.0;
        QVERIFY2(rate > 0.04 && rate < 0.062, qPrintable(QString::number(rate)));

        int disagree = 0;
        for (int i = 0; i < 100; ++i)
            if (personalShinyDay(4242, start.addDays(i)) != personalShinyDay(4243, start.addDays(i))) ++disagree;
        QVERIFY(disagree > 0);

        for (int i = 0; i < 100; ++i)
            QCOMPARE(personalShinyDay(4242, start.addDays(i)), personalShinyDay(4242, start.addDays(i)));
    }
};

QTEST_GUILESS_MAIN(DeckTest)
#include "tst_deck.moc"
