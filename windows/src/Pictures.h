// Pictures.h - lets the screens show downloaded pictures.
//
// In QML:  source: Pictures.revision, Pictures.url("other/official-artwork/6.png")
//           source: Pictures.revision, Pictures.itemUrl("master-ball")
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
    // An item icon, by name, like "master-ball". Empty until it's here.
    Q_INVOKABLE QUrl itemUrl(const QString& name);

signals:
    void revisionChanged();

private:
    FileStore m_store;
    FileStore m_items;
    int m_revision = 0;
};
