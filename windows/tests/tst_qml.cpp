// Runs the screen tests in tests/qml. Each one gets the same objects the app has (Dex, Settings...),
// with settings saved in a throwaway folder so the tests never touch your real ones.
#include <QCoreApplication>
#include <QImage>
#include <QQmlContext>
#include <QUrl>
#include <QQmlEngine>
#include <QSettings>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest>

#include "AppSetup.h"
#include "Deck.h"

Q_IMPORT_QML_PLUGIN(PokedexPlugin)

class Setup : public QObject {
    Q_OBJECT
    QTemporaryDir m_dir;

public slots:
    void applicationAvailable() {
        // A fresh, empty picture folder every run, so "not downloaded yet" really is not downloaded yet
        qputenv("XDG_DATA_HOME", (m_dir.path() + "/data").toUtf8());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
        QCoreApplication::setOrganizationName("PokedexTest");
        QCoreApplication::setApplicationName("PokedexTest");
        // A trainer whose today isn't a shiny day, so the reveal only shows when a test asks for it
        quint32 id = 1;
        while (personalShinyDay(id, QDate::currentDate())) ++id;
        QSettings().setValue("trainer/id", id);
        loadAppFonts();
    }
    void qmlEngineAvailable(QQmlEngine* engine) {
        static bool done = false;               // the objects are made once, for every test file
        if (!done) registerAppObjects(this);
        done = true;
        engine->addImportPath("qrc:/");
        // A tall picture for tests that import one as a trainer sprite
        const QString picture = m_dir.filePath("tall picture.png");
        if (!QFile::exists(picture)) {
            QImage image(60, 120, QImage::Format_RGB32);
            image.fill(Qt::magenta);
            image.save(picture);
        }
        engine->rootContext()->setContextProperty("testPictureUrl", QUrl::fromLocalFile(picture));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(screens, Setup)
#include "tst_qml.moc"
