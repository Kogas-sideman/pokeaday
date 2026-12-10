// main.cpp - starts the app. Start reading here.
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QSurfaceFormat>
#include <QtQml/qqmlextensionplugin.h>

#include "AppSetup.h"

Q_IMPORT_QML_PLUGIN(PokedexPlugin)       // the screens in qml/, built into the app

int main(int argc, char* argv[]) {
    // Smooth edges on the icons and shapes: 4 samples per pixel, which a Pi 3 handles fine
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    // These names decide where your settings are saved, so changing them would reset the app
    app.setApplicationName("PokedexWidget");
    app.setOrganizationName("PokedexWidget");
    loadAppFonts();
    registerAppObjects(&app, app.arguments().contains("--tv"));      // --tv: full screen, for a TV

    QQmlApplicationEngine engine;
    engine.load(mainScreen());
    if (engine.rootObjects().isEmpty()) return 1;
    return app.exec();
}
