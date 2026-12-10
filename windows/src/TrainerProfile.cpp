#include "TrainerProfile.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>

static int inRange(const QVariant& value, int count) {
    bool ok = false;
    const int n = value.toInt(&ok);
    return ok && n >= 0 && n < count ? n : 0;
}

TrainerProfile::TrainerProfile(QSettings& store, QObject* parent) : QObject(parent), m_store(store) {
    bool ok = false;
    m_id = store.value("trainer/id").toUInt(&ok);
    if (!ok || m_id == 0) {
        do m_id = QRandomGenerator::system()->generate();
        while (m_id == 0);
        store.setValue("trainer/id", m_id);
    }
    m_start = QDate::fromString(store.value("trainer/start").toString(), Qt::ISODate);
    if (!m_start.isValid()) {
        m_start = QDate::currentDate();
        store.setValue("trainer/start", m_start.toString(Qt::ISODate));
    }
    m_name = store.value("trainer/name").toString().trimmed().left(MaxName);
    m_sprite = inRange(store.value("trainer/sprite"), SpriteCount);
    m_outfit = inRange(store.value("trainer/outfit"), OutfitCount);
    const QString custom = store.value("trainer/customSprite").toString();
    if (!custom.isEmpty() && QFileInfo::exists(custom)) m_custom = QUrl::fromLocalFile(custom);
}

QString TrainerProfile::idText() const {
    return QString("%1").arg(m_id % 100000, 5, 10, QChar('0'));
}

void TrainerProfile::setName(const QString& name) {
    QString tidy = name.simplified().left(MaxName);
    if (!tidy.isEmpty() && tidy.back().isHighSurrogate()) tidy.chop(1);  // don't cut an emoji in half
    if (tidy == m_name) return;
    m_name = tidy;
    m_store.setValue("trainer/name", m_name);
    emit changed();
}

void TrainerProfile::setSprite(int sprite) {
    sprite = sprite >= 0 && sprite < SpriteCount ? sprite : 0;
    if (sprite == m_sprite) return;
    m_sprite = sprite;
    m_store.setValue("trainer/sprite", sprite);
    emit changed();
}

void TrainerProfile::setOutfit(int outfit) {
    outfit = outfit >= 0 && outfit < OutfitCount ? outfit : 0;
    if (outfit == m_outfit) return;
    m_outfit = outfit;
    m_store.setValue("trainer/outfit", outfit);
    emit changed();
}

QString TrainerProfile::importSprite(const QUrl& file) {
    if (!file.isLocalFile()) return tr("Pick a picture on this computer.");
    const QString path = file.toLocalFile();
    const QFileInfo info(path);
    if (!info.isFile()) return tr("Couldn't find that picture.");
    if (info.size() > MaxPictureBytes) return tr("That picture is too big. Keep it under 20 MB.");

    QImageReader reader(path);
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);  // phone photos come out the right way up
    if (reader.format() != "png" && reader.format() != "jpeg") return tr("That isn't a PNG or JPG picture.");
    // Checked before opening it: a small file can still claim to be enormous
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) return tr("Couldn't read that picture.");
    if (size.width() > MaxOpenSide || size.height() > MaxOpenSide || qint64(size.width()) * size.height() > MaxOpenPixels)
        return tr("That picture is too big to open.");
    QImage image = reader.read();
    if (image.isNull()) return tr("Couldn't read that picture.");
    if (image.width() > MaxPicture || image.height() > MaxPicture)
        image = image.scaled(MaxPicture, MaxPicture, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // Saved fresh rather than copied, so only the picture itself comes along
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(folder);
    const QString target = folder + "/trainer-sprite.png";
    QSaveFile out(target);
    if (!out.open(QIODevice::WriteOnly) || !image.save(&out, "PNG") || !out.commit())
        return tr("Couldn't save the picture.");
    saveCustom(target);
    return QString();
}

void TrainerProfile::clearSprite() {
    saveCustom(QString());
}

void TrainerProfile::saveCustom(const QString& path) {
    m_store.setValue("trainer/customSprite", path);
    if (path.isEmpty()) {
        m_custom = QUrl();
    } else {
        // A new number each time, so a picture showing the old one loads the new one
        m_custom = QUrl::fromLocalFile(path);
        m_custom.setQuery(QString("v=%1").arg(++m_customVersion));
    }
    emit changed();
}

void TrainerProfile::setIdForTests(quint32 id) {
    m_id = id;
    m_store.setValue("trainer/id", id);
    emit changed();
}
