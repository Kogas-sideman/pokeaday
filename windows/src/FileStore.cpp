#include "FileStore.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

static const qint64 MAX_BYTES = 8 * 1024 * 1024;        // the biggest real one is far smaller
static const int MAX_SIDE = 2048;                       // in pixels
static const int AT_ONCE = 6;
static const int MAX_WAITING = 40;                      // so scrolling fast doesn't queue up hundreds
static const int RETRY_MS = 15000;

FileStore::FileStore(Kind kind, QObject* parent) : QObject(parent), m_kind(kind) {
    const char* base = kind == Pictures ? "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/"
                     : kind == Items    ? "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/items/"
                                        : "https://raw.githubusercontent.com/PokeAPI/cries/main/cries/pokemon/";
    m_base = QUrl(base);
    // Pictures go in "sprites", not "pictures": the old app kept untrimmed ones there
    m_folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
               + (kind == Pictures ? "/sprites" : kind == Items ? "/items" : "/cries");
    QDir().mkpath(m_folder);
    m_network.setTransferTimeout(15000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);             // don't follow links elsewhere
}

bool FileStore::safePath(Kind kind, const QString& path) {
    static const QRegularExpression picture("\\A[A-Za-z0-9_-]+(/[A-Za-z0-9_-]+)*\\.(png|gif)\\z");
    static const QRegularExpression cry("\\A(latest|legacy)/[0-9]+\\.ogg\\z");
    static const QRegularExpression item("\\A[a-z0-9-]+\\.png\\z");
    return (kind == Pictures ? picture : kind == Items ? item : cry).match(path).hasMatch();
}

bool FileStore::looksRight(Kind kind, const QByteArray& start) {
    if (kind == Cries) return start.startsWith("OggS");
    if (kind == Items) return start.startsWith("\x89PNG");
    return start.startsWith("\x89PNG") || start.startsWith("GIF8");
}

// Cuts off the empty border, so the Pokemon fills its frame
static QImage trimmed(const QImage& picture) {
    int left = picture.width(), top = picture.height(), right = -1, bottom = -1;
    for (int y = 0; y < picture.height(); y++) {
        const QRgb* row = reinterpret_cast<const QRgb*>(picture.constScanLine(y));
        for (int x = 0; x < picture.width(); x++) {
            if (qAlpha(row[x]) <= 8) continue;
            left = qMin(left, x);
            right = qMax(right, x);
            top = qMin(top, y);
            bottom = y;
        }
    }
    return right < 0 ? picture : picture.copy(left, top, right - left + 1, bottom - top + 1);
}

QByteArray FileStore::prepared(Kind kind, const QString& path, const QByteArray& bytes) {
    if (bytes.size() > MAX_BYTES || !looksRight(kind, bytes.left(8))) return QByteArray();
    if (kind == Cries) return bytes;

    QBuffer buffer;
    buffer.setData(bytes);
    QImageReader reader(&buffer, path.endsWith(".gif") ? "gif" : "png");
    const QSize size = reader.size();
    if (!size.isValid() || size.width() > MAX_SIDE || size.height() > MAX_SIDE) return QByteArray();
    const QImage image = reader.read();
    if (image.isNull()) return QByteArray();
    if (path.endsWith(".gif") || kind == Items) return bytes;   // moving pictures and ball icons are kept as they are

    QByteArray out;
    QBuffer saved(&out);
    trimmed(image.convertToFormat(QImage::Format_ARGB32)).save(&saved, "PNG");
    return out;
}

// "other/home/25.png" -> ".../pictures/other_home_25.png"
QString FileStore::localPath(const QString& path) const {
    return m_folder + "/" + QString(path).replace('/', '_');
}

QString FileStore::localFile(const QString& path) {
    if (!safePath(m_kind, path)) return QString();
    const QString local = localPath(path);
    if (QFile::exists(local)) return local;
    request(path);
    return QString();
}

bool FileStore::failed(const QString& path) const {
    auto found = m_failed.constFind(path);
    return found != m_failed.constEnd() && found->elapsed() < RETRY_MS;
}

void FileStore::request(const QString& path) {
    if (m_downloading.contains(path) || failed(path)) return;
    m_waiting.removeAll(path);
    m_waiting << path;                                  // what's on screen now goes first
    while (m_waiting.size() > MAX_WAITING) m_waiting.removeFirst();
    startNext();
}

void FileStore::startNext() {
    while (m_downloading.size() < AT_ONCE && !m_waiting.isEmpty()) {
        const QString path = m_waiting.takeLast();
        m_downloading.insert(path);
        QNetworkRequest request(m_base.resolved(QUrl(path)));
        request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);      // more dependable for many small files
        QNetworkReply* reply = m_network.get(request);
        connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64) {
            if (received > MAX_BYTES) reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, path] {
            reply->deleteLater();
            m_downloading.remove(path);
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray keep = reply->error() == QNetworkReply::NoError && status == 200
                                        ? prepared(m_kind, path, reply->readAll()) : QByteArray();
            QSaveFile out(localPath(path));             // can't leave half a file behind
            if (!keep.isEmpty() && out.open(QIODevice::WriteOnly) && out.write(keep) == keep.size() && out.commit()) {
                m_failed.remove(path);
                emit arrived(path);
            } else {
                markFailed(path);
            }
            startNext();
        });
    }
}

void FileStore::markFailed(const QString& path) {
    m_failed[path].start();
    emit arrived(path);                                         // so screens can show a placeholder
    QTimer::singleShot(RETRY_MS + 100, this, [this, path] { emit arrived(path); });     // then try again
}
