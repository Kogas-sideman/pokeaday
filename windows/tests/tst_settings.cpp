// Checks the settings: sensible defaults, everything saved, bad values fixed, and the old
// app's settings file still loads.
#include <QTemporaryDir>
#include <QtTest>

#include "AppSettings.h"

class SettingsTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file(const char* name) { return dir.filePath(name); }

private slots:
    void defaults() {
        QSettings store(file("defaults.ini"), QSettings::IniFormat);
        AppSettings s(store);
        QCOMPARE(s.region(), QString());
        QCOMPARE(s.artStyle(), 0);
        QCOMPARE(s.movingSprites(), true);
        QCOMPARE(s.criesOn(), true);
        QCOMPARE(s.cryVolume(), 0.6);
        QCOMPARE(s.oldCries(), false);
        QCOMPARE(s.windowMode(), 0);
        QCOMPARE(s.alwaysOnTop(), false);
        QCOMPARE(s.regions().first(), QString("Kanto"));
        QCOMPARE(s.regions().size(), 10);
    }

    void savesAndReloads() {
        {
            QSettings store(file("saved.ini"), QSettings::IniFormat);
            AppSettings s(store);
            QSignalSpy changed(&s, &AppSettings::regionChanged);
            s.setRegion("Johto");
            QCOMPARE(changed.count(), 1);
            s.setArtStyle(2);
            s.setMovingSprites(false);
            s.setCriesOn(false);
            s.setCryVolume(0.25);
            s.setOldCries(true);
            s.setWindowMode(1);
            s.setAlwaysOnTop(true);
        }
        QSettings store(file("saved.ini"), QSettings::IniFormat);
        AppSettings s(store);
        QCOMPARE(s.region(), QString("Johto"));
        QCOMPARE(s.artStyle(), 2);
        QCOMPARE(s.movingSprites(), false);
        QCOMPARE(s.criesOn(), false);
        QCOMPARE(s.cryVolume(), 0.25);
        QCOMPARE(s.oldCries(), true);
        QCOMPARE(s.windowMode(), 1);
        QCOMPARE(s.alwaysOnTop(), true);
    }

    void remembersTheWindow() {
        {
            QSettings store(file("window.ini"), QSettings::IniFormat);
            AppSettings s(store);
            QCOMPARE(s.windowWidth(), 0);           // nothing saved yet
            s.setWindowGeometry(50, 40, 640, 360);
        }
        QSettings store(file("window.ini"), QSettings::IniFormat);
        AppSettings s(store);
        QCOMPARE(s.windowX(), 50);
        QCOMPARE(s.windowY(), 40);
        QCOMPARE(s.windowWidth(), 640);
        QCOMPARE(s.windowHeight(), 360);
        s.setWindowGeometry(0, 0, 10, 10);          // too small to use: not kept
        QCOMPARE(s.windowWidth(), 640);
    }

    void clampsBadValues() {
        QSettings store(file("bad.ini"), QSettings::IniFormat);
        store.setValue("style", 7);
        store.setValue("cryVolume", 3.0);
        store.setValue("windowMode", -1);
        store.setValue("region", "Narnia");
        AppSettings s(store);
        QCOMPARE(s.artStyle(), 0);
        QCOMPARE(s.cryVolume(), 1.0);
        QCOMPARE(s.windowMode(), 0);
        QCOMPARE(s.region(), QString());
        s.setArtStyle(9);
        QCOMPARE(s.artStyle(), 0);
        s.setRegion("Narnia");
        QCOMPARE(s.region(), QString());
    }

    // The old app saved "style", "wide", "games" and "seenIds"
    void readsOldAppSettings() {
        QSettings store(file("old.ini"), QSettings::IniFormat);
        store.setValue("style", 1);
        store.setValue("wide", true);
        store.setValue("games", QStringList{"red", "blue"});
        store.setValue("seenIds", QStringList{"1", "4", "7"});
        AppSettings s(store);
        QCOMPARE(s.artStyle(), 1);
        QCOMPARE(store.value("seenIds").toStringList(), (QStringList{"1", "4", "7"}));
    }
};

QTEST_MAIN(SettingsTest)
#include "tst_settings.moc"
