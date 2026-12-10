// Checks cries: the right file for new and old cries, falling back to the new one,
// nothing when neither can be had, and a new cry replacing the last one.
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "AppSettings.h"
#include "CryPlayer.h"
#include "FileStore.h"

class CriesTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QSettings* file = nullptr;
    AppSettings* settings = nullptr;
    FileStore* store = nullptr;

    static void pretendDownloaded(const QString& name) {
        const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/cries";
        QDir().mkpath(folder);
        QFile f(folder + "/" + name);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("OggS fake");
    }

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init() {
        file = new QSettings(dir.filePath("s.ini"), QSettings::IniFormat);
        file->clear();
        settings = new AppSettings(*file);
        store = new FileStore(FileStore::Cries);
        store->setBaseForTests(QUrl("https://127.0.0.1:9/"));      // no internet in these tests
    }
    void cleanup() { delete store; delete settings; delete file; }

    void paths() {
        QCOMPARE(CryPlayer::cryPath(6, false), QString("latest/6.ogg"));
        QCOMPARE(CryPlayer::cryPath(6, true), QString("legacy/6.ogg"));
        QCOMPARE(CryPlayer::cryPath(10034, false), QString("latest/10034.ogg"));
    }

    void fallsBackToNew() {
        settings->setOldCries(true);
        CryPlayer cries(*settings, *store);
        cries.play(906, 906);                           // Sprigatito has no Game Boy cry
        QCOMPARE(cries.lastPath(), QString("legacy/906.ogg"));
        // One press is enough: when the old one can't be had, it goes on to the new one by itself
        QTRY_COMPARE_WITH_TIMEOUT(cries.lastPath(), QString("latest/906.ogg"), 20000);
    }

    // Forms like Alcremie's flavors have no cry of their own: they use the Pokemon's
    void fallsBackToTheSpecies() {
        CryPlayer cries(*settings, *store);
        cries.play(30001, 869);
        QCOMPARE(cries.lastPath(), QString("latest/30001.ogg"));
        QTRY_COMPARE_WITH_TIMEOUT(cries.lastPath(), QString("latest/869.ogg"), 20000);
    }

    void noneAvailable() {
        CryPlayer cries(*settings, *store);
        cries.setCurrent(907, 907);
        cries.play(907, 907);
        QTRY_VERIFY_WITH_TIMEOUT(store->failed("latest/907.ogg"), 20000);
        QTRY_VERIFY(!cries.available());
        const QUrl before = cries.playerSource();
        cries.play(907, 907);
        QCOMPARE(cries.playerSource(), before);         // nothing new was played
    }

    void newStopsOld() {
        pretendDownloaded("latest_1.ogg");
        pretendDownloaded("latest_2.ogg");
        CryPlayer cries(*settings, *store);
        cries.play(1, 1);
        QVERIFY(cries.playerSource().toString().endsWith("latest_1.ogg"));
        cries.play(2, 2);
        QVERIFY(cries.playerSource().toString().endsWith("latest_2.ogg"));     // one player, now on the second
    }

    void volumeFollowsSettings() {
        CryPlayer cries(*settings, *store);
        settings->setCryVolume(0.25);
        QCOMPARE(cries.volume(), 0.25f);
    }
};

QTEST_MAIN(CriesTest)
#include "tst_cries.moc"
