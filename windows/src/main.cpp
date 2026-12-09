#include <QApplication>
#include <QGridLayout>
#include <QScreen>

#include "Draw.h"
#include "PokedexWidget.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // These names decide where your settings are saved, so changing them would reset the app
    app.setApplicationName("PokedexWidget");
    app.setOrganizationName("PokedexWidget");
    loadFonts();

    // "PokeADay --tv" fills the whole screen, for a TV. pi/start-tv.sh starts it that way on a Raspberry Pi
    // and sets QT_SCALE_FACTOR, which makes everything bigger to fit the TV.
    if (app.arguments().contains("--tv")) {
        QWidget screen;
        screen.setWindowTitle("Pokédex");
        QPalette black = screen.palette();
        black.setColor(QPalette::Window, Qt::black);
        screen.setPalette(black);
        screen.setAutoFillBackground(true);

        auto* dex = new PokedexWidget(true);
        auto* layout = new QGridLayout(&screen);           // the screen owns the layout, and the layout the Pokedex
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(dex, 0, 0, Qt::AlignCenter);     // in the middle, with black around it
        screen.showFullScreen();
        dex->setFocus();                                    // so the keyboard works right away
        return app.exec();
    }

    PokedexWidget widget;

    // Put it in the bottom-right corner of the screen
    const QRect screen = QApplication::primaryScreen()->availableGeometry();
    widget.move(screen.right() - widget.width() - 10, screen.bottom() - widget.height() - 10);
    widget.show();
    return app.exec();
}
