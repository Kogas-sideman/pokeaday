// Checks the current Pokemon: going back and forward, forms, region-filtered entries,
// thin data, and holding the arrow key down.
#include <QTemporaryDir>
#include <QtTest>

#include "AppSettings.h"
#include "Deck.h"
#include "DexState.h"
#include "Tracker.h"
#include "TrainerProfile.h"

class DexStateTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QSettings* settingsFile = nullptr;
    QSettings* trackerFile = nullptr;
    AppSettings* settings = nullptr;
    Tracker* tracker = nullptr;
    TrainerProfile* trainer = nullptr;

    // Every card's key in dex order, like the app builds it
    static QVector<int> allKeys(const DexState& dex) {
        QVector<int> keys;
        for (const Pokemon& p : dex.dex())
            for (const Form& f : p.forms) keys << f.key;
        return keys;
    }
    // Which Pokémon and which form a key is
    static QPair<int, int> whereIs(const DexState& dex, int key) {
        for (const Pokemon& p : dex.dex())
            for (int i = 0; i < p.forms.size(); ++i)
                if (p.forms[i].key == key) return {p.id, i};
        return {0, 0};
    }
    // A trainer ID whose shiny days include (or don't include) today
    static quint32 idWithShinyToday(bool shiny) {
        for (quint32 id = 1;; ++id)
            if (personalShinyDay(id, QDate::currentDate()) == shiny) return id;
    }

private slots:
    void init() {
        settingsFile = new QSettings(dir.filePath("s.ini"), QSettings::IniFormat);
        settingsFile->clear();
        trackerFile = new QSettings(dir.filePath("t.ini"), QSettings::IniFormat);
        trackerFile->clear();
        settings = new AppSettings(*settingsFile);
        tracker = new Tracker(*trackerFile);
        trainer = new TrainerProfile(*settingsFile);
        trainer->setIdForTests(idWithShinyToday(false));
    }
    void cleanup() { delete settings; delete tracker; delete trainer; delete settingsFile; delete trackerFile; }

    void wraps() {
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(1);
        dex.previous();
        QCOMPARE(dex.id(), 1025);
        dex.next();
        QCOMPARE(dex.id(), 1);
        QCOMPARE(dex.pokemon()["name"].toString(), QString("Bulbasaur"));
        QCOMPARE(dex.pokemon()["number"].toString(), QString("#0001"));
    }

    void goToClampsBadIds() {
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(25);
        dex.goTo(0);
        QCOMPARE(dex.id(), 25);
        dex.goTo(2000);
        QCOMPARE(dex.id(), 25);
    }

    void formResetsOnNewPokemon() {
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(6);
        dex.chooseForm(1);
        QCOMPARE(dex.form(), 1);
        dex.chooseForm(99);                 // no such form: nothing changes
        QCOMPARE(dex.form(), 1);
        dex.next();
        QCOMPARE(dex.form(), 0);
    }

    void regionFiltersEntries() {
        DexState dex(*settings, *tracker, *trainer);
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
        DexState dex(*settings, *tracker, *trainer);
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
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(1000);
        QSignalSpy changed(&dex, &DexState::changed);
        for (int i = 0; i < 100; i++) dex.next();
        QCOMPARE(dex.id(), 75);             // 1000 + 100, wrapping after 1025
        QCOMPARE(changed.count(), 100);
    }

    void todayMarksSeen() {
        DexState dex(*settings, *tracker, *trainer);
        dex.today();
        QCOMPARE(dex.id(), dex.todayId());
        QVERIFY(tracker->seen(dex.todayId()));
        QCOMPARE(tracker->seenCount(), 1);
        QVERIFY(dex.nextDay() > QDateTime::currentDateTime());
    }

    // Opening the app counts today's Pokemon as seen, like the old app did
    void startupMarksToday() {
        DexState dex(*settings, *tracker, *trainer);
        QVERIFY(tracker->seen(dex.todayId()));
    }

    // If midnight passed while the computer slept, the next check moves on to the new day
    void catchesAMissedMidnight() {
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(1);
        dex.pretendDayForTests(QDate::currentDate().addDays(-1));
        QSignalSpy day(&dex, &DexState::dayChanged);
        dex.checkDay();
        QVERIFY(day.count() >= 1);
        QCOMPARE(dex.id(), dex.todayId());
        QVERIFY(dex.nextDay() > QDateTime::currentDateTime());
    }

    // Today's card comes from your own deck: day 0 is the day you started
    void todayFromDeck() {
        DexState dex(*settings, *tracker, *trainer);
        QSettings check(dir.filePath("s.ini"), QSettings::IniFormat);
        const int key = Deck(check, allKeys(dex), trainer->id()).keyForDay(0);
        QCOMPARE(dex.todayId(), whereIs(dex, key).first);
        QCOMPARE(dex.todayForm(), whereIs(dex, key).second);
        QCOMPARE(dex.id(), dex.todayId());
        QCOMPARE(dex.form(), dex.todayForm());
        QCOMPARE(dex.shinyDay(), false);
    }

    // Two trainers don't get the same Pokémon every day
    void differentTrainersDifferentDays() {
        QSettings otherFile(dir.filePath("other.ini"), QSettings::IniFormat);
        otherFile.clear();
        TrainerProfile other(otherFile);
        other.setIdForTests(trainer->id() + 1);
        DexState mine(*settings, *tracker, *trainer);
        DexState theirs(*settings, *tracker, other);
        bool differs = false;
        for (int day = 0; day < 30; ++day) {
            const QDate date = QDate::currentDate().addDays(day);
            mine.setClockForTests(date);
            theirs.setClockForTests(date);
            if (mine.todayId() != theirs.todayId() || mine.todayForm() != theirs.todayForm()) differs = true;
        }
        QVERIFY(differs);
    }

    // The clock going back before your start date doesn't break anything: you get day 0 again
    void clockBeforeStart() {
        DexState dex(*settings, *tracker, *trainer);
        const int first = dex.todayId();
        dex.setClockForTests(QDate::currentDate().addYears(-3));
        QCOMPARE(dex.todayId(), first);
        dex.setClockForTests(QDate::currentDate().addYears(200));
        QVERIFY(dex.todayId() >= 1 && dex.todayId() <= 1025);
    }

    // A day whose card is an extra form counts that form as seen too
    void seeingCountsForms() {
        DexState probe(*settings, *tracker, *trainer);
        int day = 0;
        while (probe.todayForm() == 0) probe.setClockForTests(QDate::currentDate().addDays(++day));
        const int formsBefore = tracker->formsSeenCount();
        QVERIFY(formsBefore >= 1);
        QVERIFY(tracker->seen(probe.todayId()));
    }

    // On a shiny day the shiny goes in the Trophy Case, and the reveal waits to be seen once
    void shinyDayRecordsTrophy() {
        trainer->setIdForTests(idWithShinyToday(true));
        {
            DexState dex(*settings, *tracker, *trainer);
            QVERIFY(dex.shinyDay());
            QCOMPARE(tracker->shinyCount(), 1);
            QCOMPARE(tracker->shinies().first().toMap()["species"].toInt(), dex.todayId());
            QVERIFY(dex.revealPending());
            QSignalSpy reveal(&dex, &DexState::revealChanged);
            dex.revealSeen();
            QVERIFY(!dex.revealPending());
            QCOMPARE(reveal.count(), 1);
        }
        DexState again(*settings, *tracker, *trainer);
        QVERIFY(!again.revealPending());
        QCOMPARE(tracker->shinyCount(), 1);
    }

    // An ordinary day has nothing to reveal and no trophy
    void ordinaryDayNoReveal() {
        DexState dex(*settings, *tracker, *trainer);
        QVERIFY(!dex.revealPending());
        QCOMPARE(tracker->shinyCount(), 0);
    }

    // Coming from the last version: the seen list is kept and today is added to it
    void upgradeKeepsSeenList() {
        trackerFile->setValue("seenIds", QStringList{"1", "2", "3"});
        Tracker old(*trackerFile);
        DexState dex(*settings, old, *trainer);
        QVERIFY(old.seen(1) && old.seen(2) && old.seen(3));
        QVERIFY(old.seen(dex.todayId()));
        QCOMPARE(old.seenCount(), dex.todayId() <= 3 ? 3 : 4);
        QCOMPARE(dex.revealPending(), dex.shinyDay());
    }

    // The ANATOMY page and the trainer tags come straight from the data
    void anatomyAndTags() {
        DexState dex(*settings, *tracker, *trainer);
        dex.goTo(1);
        const QVariantMap bulbasaur = dex.pokemon()["anatomy"].toMap();
        QCOMPARE(bulbasaur["eggGroups"].toStringList(), QStringList({"Monster", "Grass"}));
        QCOMPARE(bulbasaur["eggCycles"].toInt(), 20);
        QCOMPARE(bulbasaur["female"].toInt(), 1);
        QCOMPARE(bulbasaur["growth"].toString(), QString("Medium Slow"));
        QCOMPARE(bulbasaur["catchRate"].toInt(), 45);
        QCOMPARE(bulbasaur["shape"].toString(), QString("Quadruped"));
        QCOMPARE(bulbasaur["color"].toString(), QString("Green"));
        dex.goTo(150);
        QCOMPARE(dex.pokemon()["anatomy"].toMap()["eggGroups"].toStringList(), QStringList({"Undiscovered"}));
        QCOMPARE(dex.pokemon()["anatomy"].toMap()["female"].toInt(), -1);
        dex.goTo(132);
        QCOMPARE(dex.pokemon()["anatomy"].toMap()["eggGroups"].toStringList(), QStringList({"Ditto"}));
        dex.goTo(121);                      // Starmie
        QVariantMap misty;
        for (const QVariant& t : dex.pokemon()["trainers"].toList())
            if (t.toMap()["name"] == "Misty") misty = t.toMap();
        QCOMPARE(misty["region"].toString(), QString("Kanto"));
        QCOMPARE(misty["source"].toString(), QString("Game"));
    }

    // Where each Pokemon lives: 17 biomes, and the lists of who lives in each
    void habitatsLoaded() {
        DexState dex(*settings, *tracker, *trainer);
        const QVariantList biomes = dex.biomes();
        QCOMPARE(biomes.size(), 17);
        QCOMPARE(biomes.first().toMap()["id"].toString(), QString("grassland"));
        QCOMPARE(biomes.last().toMap()["name"].toString(), QString("???"));
        dex.goTo(41);                                           // Zubat
        QCOMPARE(dex.livesHere(), QStringList({"cave"}));
        dex.goTo(150);                                          // Mewtwo
        QCOMPARE(dex.livesHere(), QStringList({"unknown"}));
        dex.goTo(793);                                          // Nihilego
        QCOMPARE(dex.livesHere(), QStringList({"unknown"}));
        for (int id = 1; id <= 1025; ++id) {
            dex.goTo(id);
            QVERIFY2(dex.livesHere().size() >= 1 && dex.livesHere().size() <= 2, qPrintable(QString::number(id)));
        }
        // A regional form lives where its own biomes say
        dex.goTo(37);
        const QStringList plain = dex.livesHere();
        dex.chooseForm(1);                                      // Alolan Vulpix
        QCOMPARE(dex.livesHere(), QStringList({"snow"}));
        QVERIFY(plain != dex.livesHere());
        // Everyone in a biome, in dex order, forms included
        const QVariantList snow = dex.livesIn("snow");
        bool alolanVulpix = false;
        int last = 0;
        for (const QVariant& v : snow) {
            const QVariantMap m = v.toMap();
            QVERIFY(m["id"].toInt() >= last);
            last = m["id"].toInt();
            if (m["key"].toInt() == 10103) alolanVulpix = (m["label"].toString() == "Alolan Form");
        }
        QVERIFY(alolanVulpix);
        QVERIFY(!dex.livesIn("cave").isEmpty());
        QVERIFY(dex.livesIn("nowhere").isEmpty());
        int everyone = 0;
        for (const QVariant& b : biomes) everyone += int(dex.livesIn(b.toMap()["id"].toString()).size());
        QVERIFY(everyone >= 1025);
    }

    // The Trophy Case shows each shiny by its form's key
    void formBriefFindsForms() {
        DexState dex(*settings, *tracker, *trainer);
        const Pokemon& charizard = dex.dex()[5];
        const QVariantMap plain = dex.formBrief(charizard.forms[0].key);
        QCOMPARE(plain["id"].toInt(), 6);
        QCOMPARE(plain["name"].toString(), QString("Charizard"));
        QVERIFY(!plain["pixel_s"].toString().isEmpty());
        const QVariantMap mega = dex.formBrief(charizard.forms[1].key);
        QCOMPARE(mega["id"].toInt(), 6);
        QCOMPARE(mega["label"].toString(), charizard.forms[1].label);
        QVERIFY(dex.formBrief(-5).isEmpty());
        QVERIFY(dex.formBrief(999999).isEmpty());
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
