// Checks your trainer profile: the ID is made once and kept, names are tidied, and only small PNG
// pictures can be imported as your sprite.
#include <QDir>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "TrainerProfile.h"

class TrainerTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file(const QString& name) { return dir.filePath(name); }

    QString makePng(const QString& name, int width, int height) {
        QImage image(width, height, QImage::Format_ARGB32);
        image.fill(Qt::red);
        const QString path = file(name);
        QDir().mkpath(QFileInfo(path).path());
        image.save(path, "PNG");
        return path;
    }

private slots:
    void initTestCase() {
        QStandardPaths::setTestModeEnabled(true);
    }

    void idMadeOnce() {
        quint32 id;
        QString text;
        {
            QSettings store(file("id.ini"), QSettings::IniFormat);
            TrainerProfile t(store);
            id = t.id();
            text = t.idText();
            QVERIFY(id != 0);
        }
        QSettings store(file("id.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QCOMPARE(t.id(), id);
        QCOMPARE(t.idText(), text);
        QCOMPARE(text.size(), 5);
        QVERIFY(text.toInt() >= 0);
        QCOMPARE(text, QString("%1").arg(id % 100000, 5, 10, QChar('0')));
    }

    void startDateKept() {
        {
            QSettings store(file("start.ini"), QSettings::IniFormat);
            store.setValue("trainer/start", "2025-03-04");
        }
        QSettings store(file("start.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QCOMPARE(t.startDate(), QDate(2025, 3, 4));

        QSettings fresh(file("fresh.ini"), QSettings::IniFormat);
        TrainerProfile newbie(fresh);
        QCOMPARE(newbie.startDate(), QDate::currentDate());
        QCOMPARE(fresh.value("trainer/start").toString(), QDate::currentDate().toString(Qt::ISODate));
    }

    void nameIsTidied() {
        QSettings store(file("name.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QSignalSpy changed(&t, &TrainerProfile::changed);
        t.setName("  Cj  ");
        QCOMPARE(t.name(), QString("Cj"));
        QCOMPARE(changed.count(), 1);
        t.setName("Abcdefghijklmnopqrst");
        QCOMPARE(t.name(), QString("Abcdefghijkl"));
        QSettings again(file("name.ini"), QSettings::IniFormat);
        QCOMPARE(TrainerProfile(again).name(), QString("Abcdefghijkl"));
    }

    void spriteAndOutfitClamped() {
        QSettings store(file("sprite.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        t.setSprite(7);
        QCOMPARE(t.sprite(), 7);
        t.setSprite(12);
        QCOMPARE(t.sprite(), 0);
        t.setSprite(-1);
        QCOMPARE(t.sprite(), 0);
        t.setOutfit(5);
        QCOMPARE(t.outfit(), 5);
        t.setOutfit(9);
        QCOMPARE(t.outfit(), 0);
    }

    void garbledSettings() {
        {
            QSettings store(file("garbled.ini"), QSettings::IniFormat);
            store.setValue("trainer/id", "abc");
            store.setValue("trainer/start", "nope");
            store.setValue("trainer/sprite", "x");
        }
        QSettings store(file("garbled.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QVERIFY(t.id() != 0);
        QCOMPARE(t.startDate(), QDate::currentDate());
        QCOMPARE(t.sprite(), 0);
        QCOMPARE(store.value("trainer/id").toUInt(), t.id());
        QCOMPARE(store.value("trainer/start").toString(), QDate::currentDate().toString(Qt::ISODate));
    }

    void importsAGoodPng() {
        QSettings store(file("import.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        const QString png = makePng("my pics é/me.png", 64, 64);
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(png)), QString());
        QVERIFY(t.customSprite().isLocalFile());
        QVERIFY(QFile::exists(t.customSprite().toLocalFile()));
        QVERIFY(t.customSprite().toLocalFile() != png);
        QCOMPARE(QImage(t.customSprite().toLocalFile()).size(), QSize(64, 64));
    }

    void rejectsBadPictures() {
        QSettings store(file("reject.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        t.clearSprite();

        QFile text(file("notes.png"));
        QVERIFY(text.open(QIODevice::WriteOnly));
        text.write("hello, not a picture");
        text.close();

        QImage photo(40, 40, QImage::Format_RGB32);
        photo.fill(Qt::blue);
        photo.save(file("photo.png"), "JPG");  // a JPEG with a .png name

        const QString big = makePng("big.png", 1000, 1000);

        QFile huge(file("huge.png"));
        QVERIFY(huge.open(QIODevice::WriteOnly));
        QFile small(makePng("small.png", 8, 8));
        QVERIFY(small.open(QIODevice::ReadOnly));
        huge.write(small.readAll());
        huge.write(QByteArray(3 * 1024 * 1024, '\0'));
        huge.close();

        for (const QString& path : {file("notes.png"), file("photo.png"), big, file("huge.png"), file("missing.png")}) {
            QVERIFY2(!t.importSprite(QUrl::fromLocalFile(path)).isEmpty(), qPrintable(path));
            QCOMPARE(t.customSprite(), QUrl());
        }
        QVERIFY(!t.importSprite(QUrl("https://example.com/a.png")).isEmpty());
    }

    void clearSprite() {
        QSettings store(file("clear.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(makePng("c.png", 16, 16))), QString());
        QVERIFY(!t.customSprite().isEmpty());
        t.clearSprite();
        QCOMPARE(t.customSprite(), QUrl());
        QSettings again(file("clear.ini"), QSettings::IniFormat);
        QCOMPARE(TrainerProfile(again).customSprite(), QUrl());
    }
};

QTEST_GUILESS_MAIN(TrainerTest)
#include "tst_trainerprofile.moc"
