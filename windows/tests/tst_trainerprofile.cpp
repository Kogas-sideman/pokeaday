// Checks your trainer profile: the ID is made once and kept, names are tidied, and only small PNG
// pictures can be imported as your sprite.
#include <QDir>
#include <QImage>
#include <QImageReader>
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

    // A PNG that says it's enormous, without being enormous: the size check must refuse it before opening it
    QString makeFakeGiantPng(const QString& name, quint32 width, quint32 height) {
        auto be = [](quint32 v) {
            QByteArray b;
            for (int shift = 24; shift >= 0; shift -= 8) b.append(char((v >> shift) & 0xff));
            return b;
        };
        auto chunk = [&](const QByteArray& type, const QByteArray& data) {
            const QByteArray body = type + data;
            quint32 crc = 0xffffffffu;  // each chunk's checksum has to be right for Qt to believe it
            for (char ch : body) {
                crc ^= quint8(ch);
                for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
            }
            return be(quint32(data.size())) + body + be(crc ^ 0xffffffffu);
        };
        QFile f(file(name));
        f.open(QIODevice::WriteOnly);
        f.write(QByteArray::fromHex("89504e470d0a1a0a") +
                chunk("IHDR", be(width) + be(height) + QByteArray::fromHex("0806000000")) +
                chunk("IDAT", QByteArray::fromHex("789c030000000001")) + chunk("IEND", QByteArray()));
        return f.fileName();
    }

    void rejectsBadPictures() {
        QSettings store(file("reject.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        t.clearSprite();

        QFile text(file("notes.png"));
        QVERIFY(text.open(QIODevice::WriteOnly));
        text.write("hello, not a picture");
        text.close();

        QImage gif(20, 20, QImage::Format_RGB32);
        gif.fill(Qt::blue);
        QVERIFY(gif.save(file("drawing.bmp"), "BMP"));  // a real picture, but not a PNG or JPG

        QFile huge(file("huge.png"));
        QVERIFY(huge.open(QIODevice::WriteOnly));
        QFile small(makePng("small.png", 8, 8));
        QVERIFY(small.open(QIODevice::ReadOnly));
        huge.write(small.readAll());
        huge.write(QByteArray(21 * 1024 * 1024, '\0'));
        huge.close();

        const QString giant = makeFakeGiantPng("giant.png", 30000, 30000);
        QCOMPARE(QImageReader(giant).size(), QSize(30000, 30000));

        for (const QString& path : {file("notes.png"), file("drawing.bmp"), file("huge.png"), giant, file("missing.png")}) {
            QVERIFY2(!t.importSprite(QUrl::fromLocalFile(path)).isEmpty(), qPrintable(path));
            QCOMPARE(t.customSprite(), QUrl());
        }
        QVERIFY(!t.importSprite(QUrl("https://example.com/a.png")).isEmpty());
    }

    // A failed import keeps the picture you already had
    void failedImportKeepsOldPicture() {
        QSettings store(file("keep.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(makePng("first.png", 30, 30))), QString());
        const QUrl before = t.customSprite();
        QVERIFY(!t.importSprite(QUrl::fromLocalFile(file("notes.png"))).isEmpty());
        QCOMPARE(t.customSprite(), before);
        QCOMPARE(QImage(t.customSprite().toLocalFile()).size(), QSize(30, 30));
    }

    // Phone photos are JPGs: they work too, and are saved as a PNG
    void importsAJpeg() {
        QSettings store(file("jpeg.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QImage photo(300, 200, QImage::Format_RGB32);
        photo.fill(Qt::darkGreen);
        QVERIFY(photo.save(file("holiday photo.jpg"), "JPG"));
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(file("holiday photo.jpg"))), QString());
        QImageReader saved(t.customSprite().toLocalFile());
        QCOMPARE(saved.format(), QByteArray("png"));
        QCOMPARE(saved.size(), QSize(300, 200));
    }

    // Big pictures are shrunk to 512 on their longest side, keeping their shape; small ones aren't grown
    void shrinksBigPictures() {
        QSettings store(file("shrink.ini"), QSettings::IniFormat);
        TrainerProfile t(store);
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(makePng("wide.png", 2000, 1000))), QString());
        QCOMPARE(QImage(t.customSprite().toLocalFile()).size(), QSize(512, 256));
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(makePng("tall.png", 1000, 4000))), QString());
        QCOMPARE(QImage(t.customSprite().toLocalFile()).size(), QSize(128, 512));
        QCOMPARE(t.importSprite(QUrl::fromLocalFile(makePng("tiny.png", 1, 1))), QString());
        QCOMPARE(QImage(t.customSprite().toLocalFile()).size(), QSize(1, 1));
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
