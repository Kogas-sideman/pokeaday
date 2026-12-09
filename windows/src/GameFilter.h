#pragma once

#include <QDialog>
#include <QSet>
#include <QMap>
#include <QPushButton>
#include "PokemonData.h"

class GameFilter : public QDialog {
    Q_OBJECT

public:
    explicit GameFilter(const QSet<QString>& currentSelection, QWidget* parent = nullptr);
    QSet<QString> selectedGames() const;

    static QSet<QString> loadSavedGames();
    static void saveGames(const QSet<QString>& games);

private:
    QSet<QString> m_selected;
    QMap<QString, QPushButton*> m_buttons;

    void buildUI();
    void updateButtonStates();
    void toggleGame(const QString& game);
    void toggleGen(const QStringList& games);
    void selectAll();
    void clearAll();
};
