// Checks search: the same rules as the old app's list, and the list model the screens use.
#include <QtTest>

#include "DexData.h"
#include "DexList.h"

class DexListTest : public QObject {
    Q_OBJECT
    QVector<Pokemon> dex;

    QVector<int> ids(const QVector<int>& positions) {
        QVector<int> out;
        for (int p : positions) out << dex[p].id;
        return out;
    }

private slots:
    void initTestCase() { dex = loadDex(); }

    void startsWithFirst() {
        const QVector<int> found = ids(search(dex, "char"));
        QCOMPARE(found.mid(0, 3), (QVector<int>{4, 5, 6}));
        // everything that starts with "char" comes before anything that only has it in the middle
        bool middle = false;
        for (int id : found) {
            const bool starts = dex[id - 1].name.toLower().startsWith("char");
            if (!starts) middle = true;
            else QVERIFY2(!middle, qPrintable(dex[id - 1].name));
        }
    }

    void number() {
        QCOMPARE(ids(search(dex, "25")), QVector<int>{25});
        QCOMPARE(ids(search(dex, "#25")), QVector<int>{25});
    }

    void type() { QVERIFY(ids(search(dex, "fairy")).contains(35)); QVERIFY(ids(search(dex, "fairy")).contains(700)); }

    void accent() { QVERIFY(ids(search(dex, "flabebe")).contains(669)); }

    void caseAndSpaces() { QCOMPARE(ids(search(dex, "  PIKA ")).first(), 25); }

    void emptyIsEveryone() {
        DexList list(dex);
        QCOMPARE(list.rowCount(), 1025);
        const QModelIndex first = list.index(0);
        QCOMPARE(list.data(first, DexList::IdRole).toInt(), 1);
        QCOMPARE(list.data(first, DexList::NameRole).toString(), QString("Bulbasaur"));
        QCOMPARE(list.data(first, DexList::NumberRole).toString(), QString("#0001"));
        QCOMPARE(list.data(first, DexList::TypesRole).toStringList(), (QStringList{"grass", "poison"}));
        QVERIFY(list.data(first, DexList::PictureRole).toString().endsWith(".png"));
    }

    void fastTyping() {
        DexList list(dex);
        QSignalSpy reset(&list, &QAbstractItemModel::modelReset);
        const QString word = "charizardcharizardcharizard";
        for (int i = 0; i < 200; i++) list.setQuery(word.left(i % word.size() + 1));
        const QString last = word.left(199 % word.size() + 1);
        QCOMPARE(list.query(), last);
        QCOMPARE(list.rowCount(), int(search(dex, last).size()));
        QVERIFY(reset.count() > 0);
    }

    void generations() {
        DexList list(dex);
        QCOMPARE(list.firstOfGeneration(1), 0);
        QCOMPARE(list.firstOfGeneration(2), 151);
        QCOMPARE(list.firstOfGeneration(9), 905);
        QCOMPARE(list.firstOfGeneration(10), -1);
    }
};

QTEST_MAIN(DexListTest)
#include "tst_dexlist.moc"
