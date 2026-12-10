// shoot - takes screenshots of the app, for checking how screens look. Not part of the app.
//
//   shoot 1920x1080 k:Right t:char w:500 c:640,300 s:name ...
//     k:Key        presses a key (Left, Right, Up, Down, PgUp, PgDn, Enter, Esc, Home, Tab)
//     t:text       types text
//     c:x,y        clicks that spot on the 1280 x 720 stage
//     w:ms         waits
//     s:name       saves out/name.png
//     go:6         goes to that Pokemon
//     reveal       shows the rare-day reveal
//     p:Settings.artStyle=1   sets a property (numbers and true/false)
// Settings go in a throwaway folder, so your own are never touched.
#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QtQml/qqmlextensionplugin.h>

#include "AppSetup.h"

Q_IMPORT_QML_PLUGIN(PokedexPlugin)

static Qt::Key keyNamed(const QString& name) {
    static const QHash<QString, Qt::Key> keys = {
        {"Left", Qt::Key_Left}, {"Right", Qt::Key_Right}, {"Up", Qt::Key_Up}, {"Down", Qt::Key_Down},
        {"PgUp", Qt::Key_PageUp}, {"PgDn", Qt::Key_PageDown}, {"Enter", Qt::Key_Return}, {"Esc", Qt::Key_Escape},
        {"Home", Qt::Key_Home}, {"Tab", Qt::Key_Tab}, {"Back", Qt::Key_Backspace}};
    return keys.value(name, Qt::Key_unknown);
}

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QTemporaryDir settings;
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    app.setOrganizationName("PokedexShoot");
    app.setApplicationName("PokedexShoot");
    loadAppFonts();
    registerAppObjects(&app);

    QQmlApplicationEngine engine;
    engine.load(mainScreen());
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
    if (!window) return 1;
    QStringList args = app.arguments().mid(1);
    if (!args.isEmpty() && args.first().contains('x')) {
        const QStringList size = args.takeFirst().split('x');
        window->resize(size[0].toInt(), size[1].toInt());
    }
    QTest::qWait(1500);
    QDir().mkpath("out");
    auto* stage = window->property("stage").value<QQuickItem*>();
    for (const QString& a : args) {
        const QString rest = a.mid(2);
        if (a.startsWith("k:")) QTest::keyClick(window, keyNamed(rest));
        else if (a.startsWith("t:")) for (const QChar c : rest) QTest::keyClick(window, c.toLatin1());
        else if (a.startsWith("w:")) QTest::qWait(rest.toInt());
        else if (a == "reveal") QMetaObject::invokeMethod(appObject("Dex"), "pretendRevealForTests", Q_ARG(bool, true));
        else if (a.startsWith("go:")) QMetaObject::invokeMethod(appObject("Dex"), "goTo", Q_ARG(int, a.mid(3).toInt()));
        else if (a.startsWith("p:")) {
            const QString object = rest.section('.', 0, 0), property = rest.section('.', 1).section('=', 0, 0);
            const QString value = rest.section('=', 1);
            QVariant v = value == "true" ? QVariant(true) : value == "false" ? QVariant(false) : QVariant(value.toDouble());
            QObject* target = appObject(object) ? appObject(object) : window->findChild<QObject*>(object);
            if (target) target->setProperty(property.toUtf8(), v);
        }
        else if (a.startsWith("c:")) {
            const QStringList xy = rest.split(',');
            const QPointF spot = stage->mapToScene(QPointF(xy[0].toDouble(), xy[1].toDouble()));
            QTest::mouseClick(window, Qt::LeftButton, {}, spot.toPoint());
        } else if (a.startsWith("s:")) {
            QTest::qWait(800);
            window->grabWindow().save(QString("out/%1.png").arg(rest));
        }
        QTest::qWait(60);
    }
    return 0;
}
