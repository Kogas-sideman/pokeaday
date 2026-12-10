#include "AppSetup.h"

#include <QCoreApplication>

#include <QFontDatabase>
#include <QtQml>

#include "AppSettings.h"
#include "CryPlayer.h"
#include "DexList.h"
#include "DexState.h"
#include "FileStore.h"
#include "Pictures.h"
#include "Tracker.h"
#include "TrainerProfile.h"

void loadAppFonts() {
    for (const char* file : {":/fonts/JetBrainsMono-SemiBold.ttf", ":/fonts/JetBrainsMono-Bold.ttf",
                             ":/fonts/JetBrainsMono-ExtraBold.ttf"})
        QFontDatabase::addApplicationFont(file);
}

QUrl mainScreen() {
    return QUrl("qrc:/Pokedex/Main.qml");
}

static QHash<QString, QObject*>& registered() {
    static QHash<QString, QObject*> objects;
    return objects;
}

QObject* appObject(const QString& name) {
    return registered().value(name);
}

// Lets QML find it as "name", and keeps it for appObject()
template <typename T>
static T* share(const char* name, T* object) {
    registered()[name] = object;
    qmlRegisterSingletonInstance("Pokedex", 1, 0, name, object);
    return object;
}

void registerAppObjects(QObject* owner, bool tv) {
    QCoreApplication::setApplicationVersion(POKEDEX_VERSION);
    share("Pictures", new Pictures(owner));
    auto* appStore = new QSettings(owner);
    auto* settings = new AppSettings(*appStore, owner);
    settings->setTv(tv);
    // The seen list lives under its own name, where the old app kept it
    // (in the default format, so tests that point settings at a throwaway folder don't touch your real list)
    auto* tracker = new Tracker(*new QSettings(QSettings::defaultFormat(), QSettings::UserScope, "PokeADay", "DexTracker", owner), owner);
    share("Settings", settings);
    share("Tracker", tracker);
    auto* trainer = share("Trainer", new TrainerProfile(*appStore, owner));
    auto* dex = share("Dex", new DexState(*settings, *tracker, *trainer, owner));
    share("DexList", new DexList(dex->dex(), owner));
    auto* cries = share("Cries", new CryPlayer(*settings, *new FileStore(FileStore::Cries, owner), owner));
    QObject::connect(dex, &DexState::changed, cries, [dex, cries] {
        cries->setCurrent(dex->pokemon()["forms"].toList().value(dex->form()).toMap()["key"].toInt(), dex->id());
    });
}
