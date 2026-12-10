#include "CryPlayer.h"

#include "AppSettings.h"
#include "FileStore.h"

CryPlayer::CryPlayer(AppSettings& settings, FileStore& store, QObject* parent)
    : QObject(parent), m_settings(settings), m_store(store) {
    m_player.setAudioOutput(&m_output);
    m_output.setVolume(float(settings.cryVolume()));
    connect(&settings, &AppSettings::cryVolumeChanged, this, [this] { m_output.setVolume(float(m_settings.cryVolume())); });
    connect(&settings, &AppSettings::oldCriesChanged, this, &CryPlayer::checkAvailable);
    connect(&store, &FileStore::arrived, this, [this](const QString& path) {
        checkAvailable();
        if (path != m_waitingFor) return;
        m_waitingFor.clear();
        const QString file = m_store.localFile(path);
        if (!file.isEmpty()) {
            m_player.setSource(QUrl::fromLocalFile(file));
            m_player.play();
        } else if (m_store.failed(path)) {
            play(m_waitingKey, m_waitingSpecies);   // that one can't be had: try the next one
        }
    });
}

QString CryPlayer::cryPath(int key, bool old) {
    return QString("%1/%2.ogg").arg(old ? "legacy" : "latest").arg(key);
}

QStringList CryPlayer::choices(int key, int species) const {
    QStringList list;
    if (m_settings.oldCries()) list << cryPath(key, true);
    list << cryPath(key, false);
    if (species > 0 && species != key) {
        if (m_settings.oldCries()) list << cryPath(species, true);
        list << cryPath(species, false);
    }
    return list;
}

QString CryPlayer::pathFor(int key, int species) const {
    for (const QString& path : choices(key, species))
        if (!m_store.failed(path)) return path;
    return QString();
}

void CryPlayer::play(int key, int species) {
    const QString path = pathFor(key, species);
    if (path.isEmpty()) return;                     // nothing to play right now
    m_lastPath = path;
    m_player.stop();                                // a new cry replaces the last one
    const QString file = m_store.localFile(path);
    if (file.isEmpty()) {
        m_waitingFor = path;                        // plays when it arrives, or tries the next one
        m_waitingKey = key;
        m_waitingSpecies = species;
        return;
    }
    m_waitingFor.clear();
    m_player.setSource(QUrl::fromLocalFile(file));
    m_player.play();
}

void CryPlayer::setCurrent(int key, int species) {
    m_current = key;
    m_currentSpecies = species;
    checkAvailable();
}

void CryPlayer::checkAvailable() {
    const bool now = m_current == 0 || !pathFor(m_current, m_currentSpecies).isEmpty();
    if (now == m_available) return;
    m_available = now;
    emit availableChanged();
}
