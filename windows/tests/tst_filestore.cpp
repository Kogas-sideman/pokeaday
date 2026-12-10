// Checks the downloader: it only fetches safe paths, only keeps real pictures and cries,
// keeps its queue short, and copes quietly with having no internet.
#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QStandardPaths>
#include <QtTest>

#include "FileStore.h"
#include "Pictures.h"

class FileStoreTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void safePath_data() {
        QTest::addColumn<int>("kind");
        QTest::addColumn<QString>("path");
        QTest::addColumn<bool>("safe");
        QTest::newRow("art") << int(FileStore::Pictures) << "other/official-artwork/6.png" << true;
        QTest::newRow("gif") << int(FileStore::Pictures) << "versions/generation-v/black-white/animated/6.gif" << true;
        QTest::newRow("up a folder") << int(FileStore::Pictures) << "../x.png" << false;
        QTest::newRow("program") << int(FileStore::Pictures) << "a/b.exe" << false;
        QTest::newRow("web address") << int(FileStore::Pictures) << "http://evil/x.png" << false;
        QTest::newRow("empty") << int(FileStore::Pictures) << "" << false;
        QTest::newRow("cry") << int(FileStore::Cries) << "latest/6.ogg" << true;
        QTest::newRow("old cry") << int(FileStore::Cries) << "legacy/6.ogg" << true;
        QTest::newRow("picture as cry") << int(FileStore::Cries) << "latest/6.png" << false;
        QTest::newRow("cry climbing out") << int(FileStore::Cries) << "latest/6.ogg/../../x.ogg" << false;
        QTest::newRow("cry as picture") << int(FileStore::Pictures) << "latest/6.ogg" << false;
        QTest::newRow("ball") << int(FileStore::Items) << "master-ball.png" << true;
        QTest::newRow("ball up a folder") << int(FileStore::Items) << "../x.png" << false;
        QTest::newRow("ball in a folder") << int(FileStore::Items) << "a/master-ball.png" << false;
        QTest::newRow("moving ball") << int(FileStore::Items) << "master-ball.gif" << false;
        QTest::newRow("capital ball") << int(FileStore::Items) << "Master-Ball.png" << false;
    }
    void safePath() {
        QFETCH(int, kind);
        QFETCH(QString, path);
        QFETCH(bool, safe);
        QCOMPARE(FileStore::safePath(FileStore::Kind(kind), path), safe);
    }

    void looksRight() {
        const QByteArray png("\x89PNG\r\n\x1a\n", 8), gif("GIF89a"), ogg("OggS\0\x02", 6), html("<html>");
        QVERIFY(FileStore::looksRight(FileStore::Pictures, png));
        QVERIFY(FileStore::looksRight(FileStore::Pictures, gif));
        QVERIFY(!FileStore::looksRight(FileStore::Pictures, ogg));
        QVERIFY(FileStore::looksRight(FileStore::Cries, ogg));
        QVERIFY(!FileStore::looksRight(FileStore::Cries, png));
        QVERIFY(!FileStore::looksRight(FileStore::Pictures, html));
        QVERIFY(!FileStore::looksRight(FileStore::Cries, html));
        QVERIFY(FileStore::looksRight(FileStore::Items, png));
        QVERIFY(!FileStore::looksRight(FileStore::Items, gif));
        QVERIFY(!FileStore::looksRight(FileStore::Items, html));
    }

    // A picture with a big empty border is kept with the border cut off, so it fills its frame
    void trimsPngBorders() {
        QImage picture(100, 100, QImage::Format_ARGB32);
        picture.fill(Qt::transparent);
        for (int y = 40; y < 60; y++)
            for (int x = 30; x < 50; x++) picture.setPixelColor(x, y, Qt::red);
        QByteArray bytes;
        QBuffer buffer(&bytes);
        picture.save(&buffer, "PNG");
        const QImage kept = QImage::fromData(FileStore::prepared(FileStore::Pictures, "1.png", bytes));
        QCOMPARE(kept.size(), QSize(20, 20));
        QVERIFY(FileStore::prepared(FileStore::Pictures, "1.png", "<html>").isEmpty());     // not a picture
    }

    // Asking for lots of pictures at once keeps the queue short: the newest ones win
    void queueIsCapped() {
        FileStore store(FileStore::Pictures);
        store.setBaseForTests(QUrl("https://127.0.0.1:9/"));
        for (int i = 1; i <= 100; i++) QCOMPARE(store.localFile(QString("%1.png").arg(i)), QString());
        QVERIFY(store.waitingCount() <= 40);
    }

    // No internet: nothing to show yet, the picture is marked as failed, and nothing breaks
    void offlineFailsQuietly() {
        FileStore store(FileStore::Pictures);
        store.setBaseForTests(QUrl("https://127.0.0.1:9/"));
        QSignalSpy arrived(&store, &FileStore::arrived);
        QCOMPARE(store.localFile("25.png"), QString());
        QTRY_VERIFY_WITH_TIMEOUT(store.failed("25.png"), 20000);
        QCOMPARE(store.localFile("25.png"), QString());         // not retried straight away
        QVERIFY(arrived.count() >= 1);                          // screens hear about it and can show a placeholder
    }

    // The old app kept untrimmed pictures in "pictures"; the new one doesn't reuse them
    void ignoresTheOldAppsPictures() {
        const QString old = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/pictures";
        QDir().mkpath(old);
        QFile file(old + "/9999.png");
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("\x89PNG old");
        file.close();
        FileStore store(FileStore::Pictures);
        store.setBaseForTests(QUrl("https://127.0.0.1:9/"));
        QCOMPARE(store.localFile("9999.png"), QString());
    }

    // What the screens use: an empty address until the file is here
    void picturesUrlIsEmptyUntilHere() {
        Pictures pictures;
        QVERIFY(pictures.url("../nope.png").isEmpty());
        QVERIFY(pictures.url("other/official-artwork/999999.png").isEmpty());
        QCOMPARE(pictures.revision(), 0);
    }

    void itemUrlEmptyUntilHere() {
        Pictures pictures;
        QVERIFY(pictures.itemUrl("../nope").isEmpty());
        QVERIFY(pictures.itemUrl("master-ball").isEmpty());
        // once it's here, it's found
        const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/items";
        QDir().mkpath(folder);
        QImage ball(30, 30, QImage::Format_ARGB32);
        ball.fill(Qt::transparent);
        QVERIFY(ball.save(folder + "/cherish-ball.png"));
        QCOMPARE(pictures.itemUrl("cherish-ball"), QUrl::fromLocalFile(folder + "/cherish-ball.png"));
    }

    // Ball icons are kept as they come, not trimmed, so every ball sits the same way
    void itemsAreNotTrimmed() {
        QImage ball(30, 30, QImage::Format_ARGB32);
        ball.fill(Qt::transparent);
        ball.setPixel(15, 15, qRgba(255, 0, 0, 255));
        QByteArray png;
        QBuffer buffer(&png);
        ball.save(&buffer, "PNG");
        QImage out = QImage::fromData(FileStore::prepared(FileStore::Items, "poke-ball.png", png));
        QCOMPARE(out.size(), QSize(30, 30));
    }
};

QTEST_MAIN(FileStoreTest)
#include "tst_filestore.moc"
