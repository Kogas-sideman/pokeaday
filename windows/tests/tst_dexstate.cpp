// Checks the current Pokemon: going back and forward, forms, region-filtered entries,
// thin data, and holding the arrow key down.
#include <QTemporaryDir>
#include <QtTest>

#include "AppSettings.h"
#include "DexState.h"
#include "Tracker.h"

class DexStateTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QSettings* settingsFile = nullptr;
    QSettings* trackerFile = nullptr;
    AppSettings* settings = nullptr;
    Tracker* tracker = nullptr;

private slots:
    void init() {
        settingsFile = new QSettings(dir.filePath("s.ini"), QSettings::IniFormat);
        settingsFile->clear();
        trackerFile = new QSettings(dir.filePath("t.ini"), QSettings::IniFormat);
        trackerFile->clear();
        settings = new AppSettings(*settingsFile);
        tracker = new Tracker(*trackerFile);
    }
    void cleanup() { delete settings; delete tracker; delete settingsFile; delete trackerFile; }

    void wraps() {
        DexState dex(*settings, *tracker);
        dex.goTo(1);
        dex.previous();
        QCOMPARE(dex.id(), 1025);
        dex.next();
        QCOMPARE(dex.id(), 1);
        QCOMPARE(dex.pokemon()["name"].toString(), QString("Bulbasaur"));
        QCOMPARE(dex.pokemon()["number"].toString(), QString("#0001"));
    }

    void goToClampsBadIds() {
        DexState dex(*settings, *tracker);
        dex.goTo(25);
        dex.goTo(0);
        QCOMPARE(dex.id(), 25);
        dex.goTo(2000);
        QCOMPARE(dex.id(), 25);
    }

    void formResetsOnNewPokemon() {
        DexState dex(*settings, *tracker);
        dex.goTo(6);
        dex.chooseForm(1);
        QCOMPARE(dex.form(), 1);
        dex.chooseForm(99);                 // no such form: nothing changes
        QCOMPARE(dex.form(), 1);
        dex.next();
        QCOMPARE(dex.form(), 0);
    }

    void regionFiltersEntries() {
        DexState dex(*settings, *tracker);
        dex.goTo(6);
        const int all = int(dex.entries().size());
        settings->setRegion("Johto");
        QVERIFY(dex.entries().size() < all);
        QVERIFY(!dex.entriesFellBack());
        for (const QVariant& e : dex.entries()) {
            bool johto = false;
            for (const QString& game : e.toMap()["games"].toStringList())
                johto |= QStringList{"gold", "silver", "crystal", "heartgold", "soulsilver"}.contains(game);
            QVERIFY(johto);
        }
        dex.goTo(906);                      // Sprigatito: nothing from Johto
        QVERIFY(dex.entriesFellBack());
    }

    void thinData() {
        DexState dex(*settings, *tracker);
        dex.goTo(151);                      // Mew: doesn't evolve
        QVERIFY(dex.pokemon()["evolutions"].toList().size() <= 1);
        QCOMPARE(dex.pokemon()["forms"].toList().size(), 1);
        // a Pokemon nobody knows the weight of still has a weight, of 0
        int unknown = 0;
        for (const Pokemon& p : dex.dex())
            for (const Form& f : p.forms)
                if (f.weightKg == 0 && !unknown) unknown = p.id;
        if (unknown) {
            dex.goTo(unknown);
            bool found = false;
            for (const QVariant& f : dex.pokemon()["forms"].toList())
                if (f.toMap().contains("weightKg") && f.toMap()["weightKg"].toDouble() == 0) found = true;
            QVERIFY(found);
        }
        const QVariantMap first = dex.pokemon()["forms"].toList().first().toMap();
        QCOMPARE(first["stats"].toList().size(), 6);
    }

    void holdingRight() {
        DexState dex(*settings, *tracker);
        dex.goTo(1000);
        QSignalSpy changed(&dex, &DexState::changed);
        for (int i = 0; i < 100; i++) dex.next();
        QCOMPARE(dex.id(), 75);             // 1000 + 100, wrapping after 1025
        QCOMPARE(changed.count(), 100);
    }

    void todayMarksSeen() {
        DexState dex(*settings, *tracker);
        dex.today();
        QCOMPARE(dex.id(), dex.todayId());
        QCOMPARE(dex.todayId(), pokemonOfTheDay(QDate::currentDate()));
        QVERIFY(tracker->seen(dex.todayId()));
        QCOMPARE(tracker->seenCount(), 1);
        QVERIFY(dex.nextDay() > QDateTime::currentDateTime());
    }

    // Opening the app counts today's Pokemon as seen, like the old app did
    void startupMarksToday() {
        DexState dex(*settings, *tracker);
        QVERIFY(tracker->seen(dex.todayId()));
    }

    // If midnight passed while the computer slept, the next check moves on to the new day
    void catchesAMissedMidnight() {
        DexState dex(*settings, *tracker);
        dex.goTo(1);
        dex.pretendDayForTests(QDate::currentDate().addDays(-1));
        QSignalSpy day(&dex, &DexState::dayChanged);
        dex.checkDay();
        QVERIFY(day.count() >= 1);
        QCOMPARE(dex.id(), dex.todayId());
        QVERIFY(dex.nextDay() > QDateTime::currentDateTime());
    }

    // The seen list stays where the old app kept it
    void trackerReadsOldList() {
        trackerFile->setValue("seenIds", QStringList{"1", "4", "7"});
        Tracker old(*trackerFile);
        QCOMPARE(old.seenCount(), 3);
        QVERIFY(old.seen(4));
        QVERIFY(!old.seen(5));
    }
};

QTEST_MAIN(DexStateTest)
#include "tst_dexstate.moc"
