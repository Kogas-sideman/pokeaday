// CryPlayer.h - plays a Pokemon's cry. QML sees this as "Cries", like Cries.play(6).
//
// Cries come from PokeAPI, downloaded the first time and kept after that. It tries, in order:
// the old Game Boy cry (if picked in the settings), the form's own cry, then the Pokemon's.
// Forms like Alcremie's flavors have no cry of their own, so they end up with Alcremie's.
#pragma once

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QUrl>

class AppSettings;
class FileStore;

class CryPlayer : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)       // for the Pokemon on screen

public:
    CryPlayer(AppSettings& settings, FileStore& store, QObject* parent = nullptr);

    // "latest/6.ogg", or "legacy/6.ogg" for the old one. "key" is the form's number, like 6 or 10034.
    static QString cryPath(int key, bool old);

    bool available() const { return m_available; }
    void setCurrent(int key, int species);          // the form on screen, for "available"

    // Plays it, stopping any cry that's still going. If it isn't downloaded yet, it plays when it arrives.
    // "key" is the form's number, "species" the Pokemon's (6 for every Charizard).
    Q_INVOKABLE void play(int key, int species);

    // For the tests
    QString lastPath() const { return m_lastPath; }
    QUrl playerSource() const { return m_player.source(); }
    float volume() const { return m_output.volume(); }

signals:
    void availableChanged();

private:
    QStringList choices(int key, int species) const;    // every cry it could use, best first
    QString pathFor(int key, int species) const;        // the best one that hasn't failed, or ""
    void checkAvailable();

    AppSettings& m_settings;
    FileStore& m_store;
    QMediaPlayer m_player;
    QAudioOutput m_output;
    QString m_lastPath;
    QString m_waitingFor;                           // asked to play, still downloading
    int m_waitingKey = 0, m_waitingSpecies = 0;
    int m_current = 0, m_currentSpecies = 0;
    bool m_available = true;
};
