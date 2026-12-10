// DexList.h - the list of every Pokemon, and searching it. The search list on screen shows this.
#pragma once

#include <QAbstractListModel>

#include "DexData.h"

// Positions in "dex" that match the text: names that start with it first, then names that have it
// anywhere, numbers ("25" or "#25") and types ("fairy"). "e" also finds "é". Empty text finds everyone.
QVector<int> search(const QVector<Pokemon>& dex, const QString& text);

class DexList : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)

public:
    enum Role { IdRole = Qt::UserRole + 1, NameRole, NumberRole, TypesRole, PictureRole };

    explicit DexList(const QVector<Pokemon>& dex, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString query() const { return m_query; }
    void setQuery(const QString& query);

    // The row of the first Pokemon from that generation (1 to 9) or later, or -1 if there isn't one
    Q_INVOKABLE int firstOfGeneration(int generation) const;

signals:
    void queryChanged();

private:
    QVector<Pokemon> m_dex;             // a cheap copy: Qt shares the data instead of copying it
    QString m_query;
    QVector<int> m_rows;                // positions in m_dex, in the order they're listed
};
