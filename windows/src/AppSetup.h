// AppSetup.h - what the app and the tests both need before the screens load.
#pragma once

#include <QUrl>

class QObject;

// Adds the JetBrains Mono fonts that are built into the app
void loadAppFonts();

// Where the main screen is, inside the app
QUrl mainScreen();

// Makes the objects the screens talk to (Dex, Settings, Pictures, Tracker, DexList, Cries) and lets QML find them as
// "import Pokedex". They belong to "owner", so they last as long as it does.
void registerAppObjects(QObject* owner, bool tv = false);

// One of the objects registered above, by its QML name ("Dex", "Settings"...), or nullptr
QObject* appObject(const QString& name);
