// Checks that the new Qt Quick app starts: its main screen loads with no QML errors.
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

#include "AppSetup.h"

Q_IMPORT_QML_PLUGIN(PokedexPlugin)

class StartupTest : public QObject {
    Q_OBJECT
private slots:
    void loadsMainWithoutErrors() {
        QObject owner;
        registerAppObjects(&owner);
        QQmlApplicationEngine engine;
        QList<QQmlError> problems;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError>& w) { problems << w; });
        engine.load(mainScreen());
        QCOMPARE(engine.rootObjects().size(), 1);
        for (const QQmlError& e : problems) qWarning() << e.toString();
        QVERIFY(problems.isEmpty());
    }
};

QTEST_MAIN(StartupTest)
#include "tst_startup.moc"
