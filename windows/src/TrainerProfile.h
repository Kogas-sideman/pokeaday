// TrainerProfile.h - you, the trainer: your ID, the day you started, your name and your sprite.
// The ID is made once, the first time the app runs, and decides your deck and your shiny days.
// Everything is saved under "trainer/" in the app's settings.
#pragma once

#include <QDate>
#include <QObject>
#include <QSettings>
#include <QUrl>

class TrainerProfile : public QObject {
    Q_OBJECT
    Q_PROPERTY(quint32 id READ id NOTIFY changed)
    Q_PROPERTY(QString idText READ idText NOTIFY changed)
    Q_PROPERTY(QDate startDate READ startDate NOTIFY changed)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    Q_PROPERTY(int sprite READ sprite WRITE setSprite NOTIFY changed)
    Q_PROPERTY(int outfit READ outfit WRITE setOutfit NOTIFY changed)
    Q_PROPERTY(QUrl customSprite READ customSprite NOTIFY changed)

public:
    static constexpr int MaxName = 12;
    static constexpr int SpriteCount = 10;
    static constexpr int OutfitCount = 6;
    static constexpr int MaxPicture = 512;                  // pictures are saved at most this many pixels a side
    static constexpr qint64 MaxPictureBytes = 20 << 20;     // 20 MB
    static constexpr int MaxOpenSide = 10000;               // anything bigger than this isn't opened at all
    static constexpr qint64 MaxOpenPixels = 50'000'000;     // (about a 50-megapixel photo)

    explicit TrainerProfile(QSettings& store, QObject* parent = nullptr);

    quint32 id() const { return m_id; }
    QString idText() const;  // 5 digits, like "04213"
    QDate startDate() const { return m_start; }
    QString name() const { return m_name; }
    void setName(const QString& name);
    int sprite() const { return m_sprite; }
    void setSprite(int sprite);
    int outfit() const { return m_outfit; }
    void setOutfit(int outfit);
    QUrl customSprite() const { return m_custom; }

    // Copies a PNG or JPG into the app's own folder (shrunk to 512 on its longest side if it's bigger)
    // and uses it as your sprite. Returns "" if it worked, or a short reason it didn't.
    Q_INVOKABLE QString importSprite(const QUrl& file);
    Q_INVOKABLE void clearSprite();

    void setIdForTests(quint32 id);
    QSettings& store() const { return m_store; }  // the app's settings, where your deck is kept too

signals:
    void changed();

private:
    void saveCustom(const QString& path);

    QSettings& m_store;
    quint32 m_id = 0;
    QDate m_start;
    QString m_name;
    int m_sprite = 0;
    int m_outfit = 0;
    QUrl m_custom;
    int m_customVersion = 0;
};
