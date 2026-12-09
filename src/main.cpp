#include <QApplication>
#include <QScreen>

#include "Draw.h"
#include "PokedexWidget.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // These names decide where your settings are saved, so changing them would reset the app
    app.setApplicationName("PokedexWidget");
    app.setOrganizationName("PokedexWidget");
    loadFonts();

    PokedexWidget widget;

    // Put it in the bottom-right corner of the screen
    const QRect screen = QApplication::primaryScreen()->availableGeometry();
    widget.move(screen.right() - widget.width() - 10, screen.bottom() - widget.height() - 10);
    widget.show();
    return app.exec();
}
