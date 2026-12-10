#include "AppSettings.h"

#include "Regions.h"

// Anything out of range goes back to a sensible value, so a broken settings file can't break the app
static QString knownRegion(const QString& region) { return regionNames().contains(region) ? region : QString(); }
static int knownStyle(int style) { return style >= 0 && style <= 2 ? style : 0; }
static int knownMode(int mode) { return mode >= AppSettings::Windowed && mode <= AppSettings::Fullscreen ? mode : 0; }

AppSettings::AppSettings(QSettings& store, QObject* parent) : QObject(parent), m_store(store) {
    m_region = knownRegion(store.value("region").toString());
    m_artStyle = knownStyle(store.value("style", 0).toInt());           // the old app's name for it
    m_movingSprites = store.value("movingSprites", true).toBool();
    m_criesOn = store.value("criesOn", true).toBool();
    m_cryVolume = qBound(0.0, store.value("cryVolume", 0.6).toDouble(), 1.0);
    m_oldCries = store.value("oldCries", false).toBool();
    m_windowMode = knownMode(store.value("windowMode", 0).toInt());
    m_alwaysOnTop = store.value("alwaysOnTop", false).toBool();
    const QRect window = store.value("window").toRect();
    if (window.width() >= 320 && window.height() >= 180) m_window = window;
}

void AppSettings::setWindowGeometry(int x, int y, int width, int height) {
    const QRect window(x, y, width, height);
    if (width < 320 || height < 180 || window == m_window) return;
    m_window = window;
    m_store.setValue("window", window);
    emit windowGeometryChanged();
}

QStringList AppSettings::regions() const { return regionNames(); }

void AppSettings::setRegion(const QString& region) {
    const QString known = knownRegion(region);
    if (known == m_region) return;
    m_region = known;
    m_store.setValue("region", known);
    emit regionChanged();
}

void AppSettings::setArtStyle(int style) {
    style = knownStyle(style);
    if (style == m_artStyle) return;
    m_artStyle = style;
    m_store.setValue("style", style);
    emit artStyleChanged();
}

void AppSettings::setMovingSprites(bool moving) {
    if (moving == m_movingSprites) return;
    m_movingSprites = moving;
    m_store.setValue("movingSprites", moving);
    emit movingSpritesChanged();
}

void AppSettings::setCriesOn(bool on) {
    if (on == m_criesOn) return;
    m_criesOn = on;
    m_store.setValue("criesOn", on);
    emit criesOnChanged();
}

void AppSettings::setCryVolume(double volume) {
    volume = qBound(0.0, volume, 1.0);
    if (qFuzzyCompare(volume + 1, m_cryVolume + 1)) return;
    m_cryVolume = volume;
    m_store.setValue("cryVolume", volume);
    emit cryVolumeChanged();
}

void AppSettings::setOldCries(bool old) {
    if (old == m_oldCries) return;
    m_oldCries = old;
    m_store.setValue("oldCries", old);
    emit oldCriesChanged();
}

void AppSettings::setWindowMode(int mode) {
    mode = knownMode(mode);
    if (mode == m_windowMode) return;
    m_windowMode = mode;
    m_store.setValue("windowMode", mode);
    emit windowModeChanged();
}

void AppSettings::setAlwaysOnTop(bool onTop) {
    if (onTop == m_alwaysOnTop) return;
    m_alwaysOnTop = onTop;
    m_store.setValue("alwaysOnTop", onTop);
    emit alwaysOnTopChanged();
}
