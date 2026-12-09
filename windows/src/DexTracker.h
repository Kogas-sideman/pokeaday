#pragma once

#include <QWidget>
#include <QSet>
#include <QMap>
#include <QLabel>
#include <QScrollArea>
#include <QGridLayout>
#include <QSettings>
#include <QEvent>

class ImageStore;

// ===================== DEX TRACKER DATA =====================

class DexTrackerData {
public:
    static QSet<int> loadSeen() {
        QSettings settings("PokeADay", "DexTracker");
        QStringList list = settings.value("seenIds").toStringList();
        QSet<int> seen;
        for (auto& s : list) seen.insert(s.toInt());
        return seen;
    }

    static void saveSeen(const QSet<int>& seen) {
        QSettings settings("PokeADay", "DexTracker");
        QStringList list;
        for (int id : seen) list << QString::number(id);
        settings.setValue("seenIds", list);
    }

    static void markSeen(int id) {
        auto seen = loadSeen();
        seen.insert(id);
        saveSeen(seen);
    }
};

// ===================== DEX TRACKER PANEL =====================

class DexTrackerPanel : public QWidget {
    Q_OBJECT

public:
    DexTrackerPanel(ImageStore* images, QWidget* parent);
    void refresh();

signals:
    void pokemonClicked(int id);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    QSet<int> m_seen;
    QLabel* m_progressLabel;
    QWidget* m_progressBar;
    QWidget* m_gridWidget;
    QGridLayout* m_gridLayout;
    QScrollArea* m_scrollArea;
    ImageStore* m_images;
    QMap<int, QLabel*> m_cells;

    void buildUI();
    void showSprites();             // fills in the ones that have been downloaded

    static const int TOTAL = 1025;
    static const int COLS = 10;
    static const int CELL_SIZE = 28;
};
