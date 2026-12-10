// Checks what the tracker keeps: Pokémon and forms you've had, your shinies, and the achievements
// they earn.
#include <QTemporaryDir>
#include <QtTest>

#include "Tracker.h"

static QVariantMap achievement(const Tracker& t, int index) {
    return t.achievements().value(index).toMap();
}

static int earnedCount(const Tracker& t) {
    int earned = 0;
    for (const QVariant& a : t.achievements())
        if (a.toMap()["earned"].toBool()) ++earned;
    return earned;
}

class TrackerTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file(const char* name) { return dir.filePath(name); }

private slots:
    void noneAtStart() {
        QSettings store(file("none.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.setExtraFormCount(485);
        QCOMPARE(t.achievements().size(), 11);
        QCOMPARE(earnedCount(t), 0);
        QCOMPARE(t.formsSeenCount(), 0);
        QCOMPARE(t.shinyCount(), 0);
        const QStringList balls = {"poke-ball", "premier-ball", "great-ball", "ultra-ball", "luxury-ball", "timer-ball",
                                   "quick-ball", "dusk-ball", "cherish-ball", "master-ball", "beast-ball"};
        const QList<int> goals = {10, 25, 50, 75, 100, 250, 500, 800, 1000, 1025, 485};
        for (int i = 0; i < 11; ++i) {
            QCOMPARE(achievement(t, i)["ball"].toString(), balls[i]);
            QCOMPARE(achievement(t, i)["goal"].toInt(), goals[i]);
            QVERIFY(!achievement(t, i)["title"].toString().isEmpty());
        }
        QCOMPARE(achievement(t, 10)["title"].toString(), QString("Every form"));
    }

    void firstBallAt10() {
        QSettings store(file("ten.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.setExtraFormCount(485);
        for (int id = 1; id <= 9; ++id) t.markSeen(id);
        QCOMPARE(earnedCount(t), 0);
        QCOMPARE(achievement(t, 0)["progress"].toInt(), 9);
        t.markSeen(10);
        QCOMPARE(earnedCount(t), 1);
        QVERIFY(achievement(t, 0)["earned"].toBool());
        QCOMPARE(achievement(t, 0)["progress"].toInt(), 10);
        QCOMPARE(achievement(t, 0)["goal"].toInt(), 10);
        QCOMPARE(achievement(t, 1)["progress"].toInt(), 10);
    }

    void allSpeciesBalls() {
        QSettings store(file("all.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.setExtraFormCount(485);
        for (int id = 1; id <= 1025; ++id) t.markSeen(id);
        QCOMPARE(earnedCount(t), 10);
        QVERIFY(!achievement(t, 10)["earned"].toBool());
    }

    void everyForm() {
        QSettings store(file("forms.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.setExtraFormCount(485);
        QSignalSpy changed(&t, &Tracker::seenChanged);
        for (int key = 10001; key < 10001 + 484; ++key) t.markFormSeen(key);
        t.markFormSeen(10001);  // twice doesn't count twice
        QCOMPARE(t.formsSeenCount(), 484);
        QVERIFY(!achievement(t, 10)["earned"].toBool());
        t.markFormSeen(20000);
        QCOMPARE(t.formsSeenCount(), 485);
        QVERIFY(achievement(t, 10)["earned"].toBool());
        QCOMPARE(achievement(t, 10)["progress"].toInt(), 485);
        QCOMPARE(changed.count(), 485);
    }

    void shinyOncePerDay() {
        QSettings store(file("shiny.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.addShiny(QDate(2026, 12, 10), 25, 25);
        t.addShiny(QDate(2026, 12, 10), 25, 25);
        QCOMPARE(t.shinyCount(), 1);
        t.addShiny(QDate(2027, 1, 2), 6, 10034);
        QCOMPARE(t.shinyCount(), 2);
        const QVariantMap newest = t.shinies().first().toMap();
        QCOMPARE(newest["date"].toDate(), QDate(2027, 1, 2));
        QCOMPARE(newest["species"].toInt(), 6);
        QCOMPARE(newest["key"].toInt(), 10034);
        QCOMPARE(t.shinies().last().toMap()["species"].toInt(), 25);
    }

    void keptAcrossRuns() {
        {
            QSettings store(file("kept.ini"), QSettings::IniFormat);
            Tracker t(store);
            t.markSeen(4);
            t.markFormSeen(10100);
            t.addShiny(QDate(2026, 5, 5), 4, 4);
        }
        QSettings store(file("kept.ini"), QSettings::IniFormat);
        Tracker t(store);
        QVERIFY(t.seen(4));
        QCOMPARE(t.formsSeenCount(), 1);
        QCOMPARE(t.shinyCount(), 1);
        QCOMPARE(t.shinies().first().toMap()["date"].toDate(), QDate(2026, 5, 5));
    }

    void oldListCounts() {
        {
            QSettings store(file("old.ini"), QSettings::IniFormat);
            QStringList ids;
            for (int id = 1; id <= 12; ++id) ids << QString::number(id);
            store.setValue("seenIds", ids);
            store.setValue("shinies", QStringList{"junk", "2026-13-40|1|1", "2026-02-02|x|1"});
        }
        QSettings store(file("old.ini"), QSettings::IniFormat);
        Tracker t(store);
        t.setExtraFormCount(485);
        QCOMPARE(t.seenCount(), 12);
        QVERIFY(achievement(t, 0)["earned"].toBool());
        QCOMPARE(t.shinyCount(), 0);
    }
};

QTEST_GUILESS_MAIN(TrackerTest)
#include "tst_tracker.moc"
