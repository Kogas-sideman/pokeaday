// FileStore.h - gets files from PokeAPI once, then keeps them on this computer.
// One kind of store for pictures, another for cries, another for item icons (the Poké Balls).
//
// To stay safe, it only ever talks to PokeAPI's files on GitHub, over HTTPS. It doesn't follow links
// to other sites, and it throws away anything too big or that isn't really a picture or a cry.
#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QUrl>

class FileStore : public QObject {
    Q_OBJECT

public:
    enum Kind { Pictures, Cries, Items };

    explicit FileStore(Kind kind, QObject* parent = nullptr);

    // The file on this computer, or "" if it isn't here yet. Then it starts the download,
    // and arrived() says when it's worth asking again.
    QString localFile(const QString& path);

    // True for a little while after a download didn't work. It's tried again after that.
    bool failed(const QString& path) const;

    int waitingCount() const { return int(m_waiting.size()); }
    void setBaseForTests(const QUrl& base) { m_base = base; }

    // Only plain paths like "other/official-artwork/6.png" or "latest/6.ogg". Nothing like ".."
    static bool safePath(Kind kind, const QString& path);
    // Does it start the way a PNG, GIF or Ogg file does?
    static bool looksRight(Kind kind, const QByteArray& start);
    // What gets saved for this download, or nothing if it isn't right. Pictures lose their empty border.
    static QByteArray prepared(Kind kind, const QString& path, const QByteArray& bytes);

signals:
    void arrived(const QString& path);

private:
    QString localPath(const QString& path) const;
    void request(const QString& path);
    void startNext();
    void markFailed(const QString& path);

    Kind m_kind;
    QUrl m_base;
    QString m_folder;
    QNetworkAccessManager m_network;
    QStringList m_waiting;                      // what to download, newest last
    QSet<QString> m_downloading;
    QHash<QString, QElapsedTimer> m_failed;     // and how long ago, so we can try again
};
