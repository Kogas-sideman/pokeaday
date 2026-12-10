// AppSettings.h - every setting in one place. Each one is saved the moment it changes.
// QML sees this as "Settings", like Settings.region or Settings.movingSprites.
#pragma once

#include <QObject>
#include <QRect>
#include <QSettings>
#include <QStringList>

class AppSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString region READ region WRITE setRegion NOTIFY regionChanged)                 // "" means all
    Q_PROPERTY(int artStyle READ artStyle WRITE setArtStyle NOTIFY artStyleChanged)             // 0 ART, 1 PIXEL, 2 3D
    Q_PROPERTY(bool movingSprites READ movingSprites WRITE setMovingSprites NOTIFY movingSpritesChanged)
    Q_PROPERTY(bool criesOn READ criesOn WRITE setCriesOn NOTIFY criesOnChanged)
    Q_PROPERTY(double cryVolume READ cryVolume WRITE setCryVolume NOTIFY cryVolumeChanged)     // 0 to 1
    Q_PROPERTY(bool oldCries READ oldCries WRITE setOldCries NOTIFY oldCriesChanged)            // the Game Boy ones
    Q_PROPERTY(int windowMode READ windowMode WRITE setWindowMode NOTIFY windowModeChanged)     // see WindowMode
    Q_PROPERTY(bool alwaysOnTop READ alwaysOnTop WRITE setAlwaysOnTop NOTIFY alwaysOnTopChanged)
    Q_PROPERTY(QStringList regions READ regions CONSTANT)
    Q_PROPERTY(bool tv READ tv CONSTANT)          // started with --tv: full screen, not saved
    // Where the window was and how big, so it opens there next time. A width of 0 means nothing's saved.
    Q_PROPERTY(int windowX READ windowX NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowY READ windowY NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowWidth READ windowWidth NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowHeight READ windowHeight NOTIFY windowGeometryChanged)

public:
    enum WindowMode { Windowed, Borderless, Fullscreen };

    // "store" is where they're saved. The app uses the normal place; the tests use a file.
    explicit AppSettings(QSettings& store, QObject* parent = nullptr);

    QString region() const { return m_region; }
    int artStyle() const { return m_artStyle; }
    bool movingSprites() const { return m_movingSprites; }
    bool criesOn() const { return m_criesOn; }
    double cryVolume() const { return m_cryVolume; }
    bool oldCries() const { return m_oldCries; }
    int windowMode() const { return m_windowMode; }
    bool alwaysOnTop() const { return m_alwaysOnTop; }
    QStringList regions() const;
    bool tv() const { return m_tv; }
    int windowX() const { return m_window.x(); }
    int windowY() const { return m_window.y(); }
    int windowWidth() const { return m_window.width(); }
    int windowHeight() const { return m_window.height(); }
    // Anything smaller than 320 x 180 isn't kept
    Q_INVOKABLE void setWindowGeometry(int x, int y, int width, int height);
    void setTv(bool tv) { m_tv = tv; }            // only before the screens load

    void setRegion(const QString& region);
    void setArtStyle(int style);
    void setMovingSprites(bool moving);
    void setCriesOn(bool on);
    void setCryVolume(double volume);
    void setOldCries(bool old);
    void setWindowMode(int mode);
    void setAlwaysOnTop(bool onTop);

signals:
    void regionChanged();
    void artStyleChanged();
    void movingSpritesChanged();
    void criesOnChanged();
    void cryVolumeChanged();
    void oldCriesChanged();
    void windowModeChanged();
    void alwaysOnTopChanged();
    void windowGeometryChanged();

private:
    QSettings& m_store;
    QString m_region;
    int m_artStyle = 0;
    bool m_movingSprites = true;
    bool m_criesOn = true;
    double m_cryVolume = 0.6;
    bool m_oldCries = false;
    int m_windowMode = Windowed;
    bool m_alwaysOnTop = false;
    bool m_tv = false;
    QRect m_window = QRect(0, 0, 0, 0);
};
