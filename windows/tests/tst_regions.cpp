// Checks the region picker: every game belongs to one region, and choosing a region shows
// only that region's Pokedex entries, or all of them when the Pokemon has none from there.
#include <QSet>
#include <QtTest>

#include "DexData.h"
#include "Regions.h"

class RegionsTest : public QObject {
    Q_OBJECT
    QVector<Pokemon> dex;

    static bool fromRegion(const DexEntry& e, const QString& region) {
        for (const QString& game : e.games)
            if (gamesIn(region).contains(game)) return true;
        return false;
    }

private slots:
    void initTestCase() { dex = loadDex(); QCOMPARE(dex.size(), 1025); }

    void namesInOrder() {
        QCOMPARE(regionNames(), (QStringList{"Kanto", "Johto", "Hoenn", "Sinnoh", "Hisui", "Unova", "Kalos",
                                             "Alola", "Galar", "Paldea"}));
    }

    void everyGameHasOneRegion() {
        QSet<QString> games;
        for (const Pokemon& p : dex)
            for (const DexEntry& e : p.entries)
                for (const QString& g : e.games) games.insert(g);
        QCOMPARE(games.size(), 38);
        for (const QString& game : games) {
            int count = 0;
            for (const QString& region : regionNames()) count += gamesIn(region).count(game);
            QVERIFY2(count == 1, qPrintable(game));
        }
    }

    void filtersToRegion() {
        bool fellBack = true;
        const QVector<DexEntry> johto = entriesFor(dex[5].entries, "Johto", &fellBack);       // Charizard
        QVERIFY(!johto.isEmpty());
        QVERIFY(!fellBack);
        for (const DexEntry& e : johto) QVERIFY(fromRegion(e, "Johto"));
        QVERIFY(johto.size() < dex[5].entries.size());
    }

    void fallsBackWhenNone() {
        bool fellBack = false;
        const QVector<DexEntry> all = entriesFor(dex[905].entries, "Kanto", &fellBack);       // Sprigatito
        QVERIFY(fellBack);
        QCOMPARE(all.size(), dex[905].entries.size());
    }

    void allMeansAll() {
        bool fellBack = true;
        QCOMPARE(entriesFor(dex[5].entries, "", &fellBack).size(), dex[5].entries.size());
        QVERIFY(!fellBack);
    }
};

QTEST_MAIN(RegionsTest)
#include "tst_regions.moc"
