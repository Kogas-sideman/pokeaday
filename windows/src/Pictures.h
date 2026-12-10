// Pictures.h - lets the screens show downloaded pictures.
//
// In QML:  source: Pictures.revision, Pictures.url("other/official-artwork/6.png")
// Reading "revision" first means the picture is asked for again whenever a download arrives.
#pragma once

#include <QObject>
#include <QUrl>

#include "FileStore.h"

class Pictures : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

public:
    explicit Pictures(QObject* parent = nullptr);

    int revision() const { return m_revision; }

    // The picture on this computer, or an empty address if it isn't here yet
    Q_INVOKABLE QUrl url(const QString& path);

signals:
    void revisionChanged();

private:
    FileStore m_store;
    int m_revision = 0;
};
