#include "Pictures.h"

Pictures::Pictures(QObject* parent) : QObject(parent), m_store(FileStore::Pictures) {
    connect(&m_store, &FileStore::arrived, this, [this] {
        m_revision++;
        emit revisionChanged();
    });
}

QUrl Pictures::url(const QString& path) {
    const QString file = m_store.localFile(path);
    return file.isEmpty() ? QUrl() : QUrl::fromLocalFile(file);
}
