#include "Pictures.h"

Pictures::Pictures(QObject* parent) : QObject(parent), m_store(FileStore::Pictures), m_items(FileStore::Items) {
    for (FileStore* store : {&m_store, &m_items})
        connect(store, &FileStore::arrived, this, [this] {
            m_revision++;
            emit revisionChanged();
        });
}

QUrl Pictures::url(const QString& path) {
    const QString file = m_store.localFile(path);
    return file.isEmpty() ? QUrl() : QUrl::fromLocalFile(file);
}

QUrl Pictures::itemUrl(const QString& name) {
    const QString file = m_items.localFile(name + ".png");
    return file.isEmpty() ? QUrl() : QUrl::fromLocalFile(file);
}
