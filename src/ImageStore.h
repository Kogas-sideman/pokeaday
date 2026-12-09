// ImageStore.h - gets pictures from the internet once, then keeps them on this PC.
//
// To stay safe, it only ever talks to one place, over HTTPS: PokeAPI's pictures on GitHub.
// It doesn't follow links to other sites, and anything too big or that isn't a picture is thrown away.
#pragma once

#include <QCache>
#include <QElapsedTimer>
#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPixmap>
#include <QSet>
#include <QStringList>

class ImageStore : public QObject {
    Q_OBJECT

public:
    explicit ImageStore(QObject* parent = nullptr);

    // The picture, as big as fits in a square of this size. If it isn't here yet, this returns an
    // empty one and starts the download. arrived() says when it's worth asking again.
    QPixmap picture(const QString& path, int size, double screenScale);

    // The file itself, for animations. Empty if it isn't here yet.
    QString file(const QString& path);

    bool failed(const QString& path) const { return m_failed.contains(path); }

signals:
    void arrived();

private:
    QNetworkAccessManager m_network;
    QStringList m_waiting;                      // what to download, newest last
    QSet<QString> m_downloading;
    QHash<QString, QElapsedTimer> m_failed;     // and how long ago, so we can try again
    QCache<QString, QPixmap> m_ready;           // recently used pictures, already the right size

    QString localPath(const QString& path) const;
    void request(const QString& path);
    void startNext();
    bool save(const QString& path, const QByteArray& bytes);
    void markFailed(const QString& path);
};
