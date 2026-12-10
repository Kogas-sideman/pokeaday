#include "Tracker.h"

#include <QStringList>

Tracker::Tracker(QSettings& store, QObject* parent) : QObject(parent), m_store(store) {
    for (const QString& id : store.value("seenIds").toStringList()) m_seen.insert(id.toInt());
}

void Tracker::markSeen(int id) {
    if (m_seen.contains(id)) return;
    m_seen.insert(id);
    QStringList list;
    for (int seen : m_seen) list << QString::number(seen);
    m_store.setValue("seenIds", list);
    emit seenChanged();
}
