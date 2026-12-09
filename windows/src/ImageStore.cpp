#include "ImageStore.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

static const QString SPRITES = "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/";
static const qint64 MAX_BYTES = 8 * 1024 * 1024;        // the biggest real one is far smaller
static const int MAX_SIDE = 2048;                       // in pixels
static const int AT_ONCE = 6;
static const int MAX_WAITING = 40;                      // so scrolling fast doesn't queue up hundreds
static const int RETRY_MS = 15000;

ImageStore::ImageStore(QObject* parent) : QObject(parent), m_ready(64 * 1024) {     // 64 MB, counted in KB
    m_network.setTransferTimeout(15000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);             // don't follow links elsewhere
}

// "other/home/25.png" -> "C:/Users/.../pictures/other_home_25.png"
QString ImageStore::localPath(const QString& path) const {
    // Only plain names. Nothing like ".." that could point to another folder.
    static const QRegularExpression safe("\\A[A-Za-z0-9_-]+(/[A-Za-z0-9_-]+)*\\.(png|gif)\\z");
    if (!safe.match(path).hasMatch()) return QString();
    static const QString folder = [] {
        QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/pictures";
        QDir().mkpath(dir);
        return dir;
    }();
    return folder + "/" + QString(path).replace('/', '_');
}

QString ImageStore::file(const QString& path) {
    QString local = localPath(path);
    if (local.isEmpty()) return QString();
    if (QFile::exists(local)) return local;
    request(path);
    return QString();
}

// ===================== DOWNLOADING =====================

void ImageStore::request(const QString& path) {
    if (m_downloading.contains(path)) return;
    auto failed = m_failed.constFind(path);
    if (failed != m_failed.constEnd() && failed->elapsed() < RETRY_MS) return;
    m_waiting.removeAll(path);
    m_waiting << path;                                  // what's on screen now goes first
    while (m_waiting.size() > MAX_WAITING) m_waiting.removeFirst();
    startNext();
}

void ImageStore::startNext() {
    while (m_downloading.size() < AT_ONCE && !m_waiting.isEmpty()) {
        QString path = m_waiting.takeLast();
        m_downloading.insert(path);
        QNetworkRequest request(QUrl(SPRITES + path));
        request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);      // more dependable for many small files
        QNetworkReply* reply = m_network.get(request);
        connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64) {
            if (received > MAX_BYTES) reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, path] {
            reply->deleteLater();
            m_downloading.remove(path);
            int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (reply->error() == QNetworkReply::NoError && status == 200 && save(path, reply->readAll())) {
                m_failed.remove(path);
            } else {
                markFailed(path);
            }
            emit arrived();
            startNext();
        });
    }
}

// Keeps a download, but only if it really is a PNG or GIF of a sensible size
bool ImageStore::save(const QString& path, const QByteArray& bytes) {
    QBuffer buffer;
    buffer.setData(bytes);
    QImageReader reader(&buffer, path.endsWith(".gif") ? "gif" : "png");
    QSize size = reader.size();
    if (!size.isValid() || size.width() > MAX_SIDE || size.height() > MAX_SIDE || reader.read().isNull()) return false;
    QSaveFile out(localPath(path));                     // can't leave half a file behind
    return out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() && out.commit();
}

void ImageStore::markFailed(const QString& path) {
    m_failed[path].start();
    QTimer::singleShot(RETRY_MS + 100, this, &ImageStore::arrived);     // drawing again tries again
}

// ===================== RESIZING =====================

// Cuts off the empty border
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

QPixmap ImageStore::picture(const QString& path, int size, double screenScale) {
    if (path.isEmpty() || size < 1) return QPixmap();
    const QString name = QString("%1@%2x%3").arg(path).arg(size).arg(screenScale);
    if (QPixmap* ready = m_ready.object(name)) return *ready;
    const QString local = file(path);
    if (local.isEmpty()) return QPixmap();
    QImage image = QImage(local).convertToFormat(QImage::Format_ARGB32);
    if (image.isNull()) {                               // damaged: download it again
        QFile::remove(local);
        markFailed(path);
        return QPixmap();
    }
    image = trimmed(image);

    // Pixel art only gets bigger by whole numbers, so the pixels stay sharp and square
    const int biggest = qMax(image.width(), image.height());
    const int room = qMax(1, qRound(size * screenScale));
    const bool isPixelArt = !path.startsWith("other/");
    QSize wanted = image.size().scaled(room, room, Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
    Qt::TransformationMode mode = Qt::SmoothTransformation;
    if (isPixelArt && biggest <= room) {
        wanted = image.size() * qMax(1, qMin(room / biggest, qRound(3 * screenScale)));
        mode = Qt::FastTransformation;
    }
    QPixmap result = QPixmap::fromImage(image.scaled(wanted, Qt::IgnoreAspectRatio, mode));
    result.setDevicePixelRatio(screenScale);
    m_ready.insert(name, new QPixmap(result), qMax(1, result.width() * result.height() / 256));
    return result;
}
