#include "DexList.h"

// "Flabébé" -> "flabebe", so it's found either way
static QString plain(QString text) {
    return text.toLower().replace(QChar(0xE9), 'e');
}

QVector<int> search(const QVector<Pokemon>& dex, const QString& text) {
    const QString wanted = plain(text.trimmed());
    bool isNumber = false;
    const int number = QString(wanted).remove('#').toInt(&isNumber);
    QVector<int> found, less;           // names with the text in the middle go after ones that start with it
    for (int i = 0; i < dex.size(); i++) {
        const Pokemon& p = dex[i];
        const QString name = plain(p.name);
        if (wanted.isEmpty() || name.startsWith(wanted)) found << i;
        else if (isNumber ? p.id == number : (name.contains(wanted) || p.forms[0].types.contains(wanted))) less << i;
    }
    return found << less;
}

DexList::DexList(const QVector<Pokemon>& dex, QObject* parent) : QAbstractListModel(parent), m_dex(dex) {
    m_rows = search(m_dex, QString());
}

int DexList::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant DexList::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_rows.size()) return QVariant();
    const Pokemon& p = m_dex[m_rows[index.row()]];
    switch (role) {
        case IdRole: return p.id;
        case NameRole: return p.name;
        case NumberRole: return QString("#%1").arg(p.id, 4, 10, QChar('0'));
        case TypesRole: return p.forms[0].types;
        case PictureRole: return p.forms[0].pictures.value("pixel");
    }
    return QVariant();
}

QHash<int, QByteArray> DexList::roleNames() const {
    return {{IdRole, "id"}, {NameRole, "name"}, {NumberRole, "number"}, {TypesRole, "types"}, {PictureRole, "picture"}};
}

void DexList::setQuery(const QString& query) {
    if (query == m_query) return;
    beginResetModel();
    m_query = query;
    m_rows = search(m_dex, query);
    endResetModel();
    emit queryChanged();
}

int DexList::firstOfGeneration(int generation) const {
    static const int starts[] = {1, 152, 252, 387, 494, 650, 722, 810, 906};
    if (generation < 1 || generation > 9) return -1;
    for (int row = 0; row < m_rows.size(); row++)
        if (m_dex[m_rows[row]].id >= starts[generation - 1]) return row;
    return -1;
}
