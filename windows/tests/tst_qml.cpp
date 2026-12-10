// Runs the screen tests in tests/qml. Each one gets the same objects the app has (Dex, Settings...),
// with settings saved in a throwaway folder so the tests never touch your real ones.
#include <QCoreApplication>
#include <QQmlEngine>
#include <QSettings>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest>

#include "AppSetup.h"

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
        loadAppFonts();
    }
    void qmlEngineAvailable(QQmlEngine* engine) {
        static bool done = false;               // the objects are made once, for every test file
        if (!done) registerAppObjects(this);
        done = true;
        engine->addImportPath("qrc:/");
    }
};

QUICK_TEST_MAIN_WITH_SETUP(screens, Setup)
#include "tst_qml.moc"
