#include "GameFilter.h"
#include "Draw.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSettings>
#include <QApplication>

GameFilter::GameFilter(const QSet<QString>& currentSelection, QWidget* parent)
    : QDialog(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
    , m_selected(currentSelection)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(300, 460);
    buildUI();
}

QSet<QString> GameFilter::selectedGames() const {
    return m_selected;
}

QSet<QString> GameFilter::loadSavedGames() {
    QSettings settings("PokedexWidget", "GameFilter");
    const QStringList all = GameData::allGames();
    const QStringList saved = settings.value("selectedGames").toStringList();
    if (saved.isEmpty()) return QSet<QString>(all.begin(), all.end());

    // Turn on games that were added to the app after you last saved, so they aren't hidden
    QSet<QString> games(saved.begin(), saved.end());
    const QStringList known = settings.value("knownGames").toStringList();
    const QStringList newest = {"brilliant-diamond", "shining-pearl", "legends-za"};
    for (const QString& game : all) {
        if (known.isEmpty() ? newest.contains(game) : !known.contains(game)) games.insert(game);
    }
    return games;
}

void GameFilter::saveGames(const QSet<QString>& games) {
    QSettings settings("PokedexWidget", "GameFilter");
    settings.setValue("selectedGames", QStringList(games.begin(), games.end()));
    settings.setValue("knownGames", GameData::allGames());
}

void GameFilter::buildUI() {
    // Main container with dark background
    auto* container = new QWidget(this);
    container->setStyleSheet(
        "QWidget#filterContainer {"
        "  background-color: rgba(12,12,12,245);"
        "  border: 1px solid #222;"
        "  border-radius: 8px;"
        "}"
    );
    container->setObjectName("filterContainer");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(container);

    auto* containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);

    // Header
    auto* header = new QWidget();
    header->setStyleSheet("background: #111; border-bottom: 1px solid #1a1a1a;");
    header->setFixedHeight(36);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(12, 0, 12, 0);

    auto* titleLabel = new QLabel("⚙ GAME FILTER");
    titleLabel->setStyleSheet("color: #c0392b; font-size: 10px; font-weight: 800; letter-spacing: 2px; font-family: 'JetBrains Mono', 'Consolas', monospace;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    auto* closeBtn = new QPushButton("✕");
    closeBtn->setFixedSize(22, 22);
    closeBtn->setStyleSheet(
        "QPushButton { background: #1a1a1a; border: 1px solid #2a2a2a; color: #555; font-size: 10px; border-radius: 3px; }"
        "QPushButton:hover { border-color: #444; color: #999; }"
    );
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    headerLayout->addWidget(closeBtn);
    containerLayout->addWidget(header);

    // Scrollable body
    auto* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { width: 4px; background: #0c0c0c; }"
        "QScrollBar::handle:vertical { background: #2a2a2a; border-radius: 2px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
    );

    auto* body = new QWidget();
    body->setStyleSheet("background: #0c0c0c;");
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(12, 8, 12, 8);
    bodyLayout->setSpacing(8);

    auto names = GameData::displayNames();
    auto colors = GameData::gameColors();

    for (auto& [gen, games] : GameData::gameGroups()) {
        // Gen header
        auto* genHeader = new QHBoxLayout();
        auto* genLabel = new QLabel(gen);
        genLabel->setStyleSheet("color: #aaa; font-size: 11px; font-weight: 700; letter-spacing: 1.5px; font-family: 'JetBrains Mono', 'Consolas', monospace;");
        genHeader->addWidget(genLabel);
        genHeader->addStretch();

        auto* genToggle = new QPushButton("TOGGLE");
        genToggle->setFixedHeight(16);
        genToggle->setStyleSheet(
            "QPushButton { background: transparent; border: 1px solid #1a1a1a; color: #888; font-size: 9px; padding: 0 5px; font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 2px; }"
            "QPushButton:hover { border-color: #333; color: #555; }"
        );
        connect(genToggle, &QPushButton::clicked, this, [this, games]() { toggleGen(games); });
        genHeader->addWidget(genToggle);
        bodyLayout->addLayout(genHeader);

        // Game chips
        // Use a grid-like flow
        auto* chipContainer = new QWidget();
        auto* chipGrid = new QVBoxLayout(chipContainer);
        chipGrid->setContentsMargins(0, 0, 0, 4);
        chipGrid->setSpacing(4);

        QHBoxLayout* currentRow = new QHBoxLayout();
        currentRow->setSpacing(4);
        int rowWidth = 0;

        for (auto& g : games) {
            auto* btn = new QPushButton(names.value(g, g));
            btn->setFixedHeight(20);
            btn->setCursor(Qt::PointingHandCursor);

            QColor gc = colors.value(g, QColor("#888"));
            QString gcHex = readable(gc).name();          // light enough to read on black

            btn->setProperty("gameKey", g);
            btn->setProperty("gameColor", gcHex);

            btn->setStyleSheet(
                QString(
                    "QPushButton { background: #0c0c0c; border: 1px solid #222; color: #777;"
                    "  font-size: 10px; font-weight: 600; padding: 0 7px;"
                    "  font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 2px; }"
                    "QPushButton:hover { border-color: %1; color: %1; }"
                ).arg(gcHex)
            );

            m_buttons[g] = btn;
            connect(btn, &QPushButton::clicked, this, [this, g]() { toggleGame(g); });

            int estWidth = names.value(g, g).length() * 7 + 18;
            if (rowWidth + estWidth > 270 && rowWidth > 0) {
                currentRow->addStretch();
                chipGrid->addLayout(currentRow);
                currentRow = new QHBoxLayout();
                currentRow->setSpacing(4);
                rowWidth = 0;
            }
            currentRow->addWidget(btn);
            rowWidth += estWidth;
        }
        currentRow->addStretch();
        chipGrid->addLayout(currentRow);
        bodyLayout->addWidget(chipContainer);
    }

    bodyLayout->addStretch();
    scrollArea->setWidget(body);
    containerLayout->addWidget(scrollArea, 1);

    // Count label
    auto* countLabel = new QLabel();
    countLabel->setObjectName("countLabel");
    countLabel->setAlignment(Qt::AlignCenter);
    countLabel->setStyleSheet("color: #888; font-size: 10px; padding: 4px 0; font-family: 'JetBrains Mono', 'Consolas', monospace;");
    containerLayout->addWidget(countLabel);

    // Footer
    auto* footer = new QWidget();
    footer->setStyleSheet("background: #0f0f0f; border-top: 1px solid #1a1a1a;");
    footer->setFixedHeight(40);
    auto* footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(12, 6, 12, 6);
    footerLayout->setSpacing(6);

    auto makeFooterBtn = [](const QString& text, const QString& style) {
        auto* btn = new QPushButton(text);
        btn->setStyleSheet(style);
        btn->setFixedHeight(26);
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };

    auto* allOnBtn = makeFooterBtn("ALL ON",
        "QPushButton { background: transparent; border: 1px solid #222; color: #aaa; font-size: 10px; font-weight: 700; letter-spacing: 1px; font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 3px; }"
        "QPushButton:hover { border-color: #444; color: #888; }");
    connect(allOnBtn, &QPushButton::clicked, this, &GameFilter::selectAll);
    footerLayout->addWidget(allOnBtn);

    auto* allOffBtn = makeFooterBtn("ALL OFF",
        "QPushButton { background: transparent; border: 1px solid #222; color: #aaa; font-size: 10px; font-weight: 700; letter-spacing: 1px; font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 3px; }"
        "QPushButton:hover { border-color: #444; color: #888; }");
    connect(allOffBtn, &QPushButton::clicked, this, &GameFilter::clearAll);
    footerLayout->addWidget(allOffBtn);

    auto* applyBtn = makeFooterBtn("APPLY",
        "QPushButton { background: rgba(192,57,43,0.13); border: 1px solid rgba(192,57,43,0.33); color: #e0453a; font-size: 10px; font-weight: 700; letter-spacing: 1px; font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 3px; }"
        "QPushButton:hover { background: rgba(192,57,43,0.2); }");
    connect(applyBtn, &QPushButton::clicked, this, &QDialog::accept);
    footerLayout->addWidget(applyBtn);

    containerLayout->addWidget(footer);

    updateButtonStates();
}

void GameFilter::toggleGame(const QString& game) {
    if (m_selected.contains(game)) m_selected.remove(game);
    else m_selected.insert(game);
    updateButtonStates();
}

void GameFilter::toggleGen(const QStringList& games) {
    bool allOn = true;
    for (auto& g : games) {
        if (!m_selected.contains(g)) { allOn = false; break; }
    }
    for (auto& g : games) {
        if (allOn) m_selected.remove(g);
        else m_selected.insert(g);
    }
    updateButtonStates();
}

void GameFilter::selectAll() {
    for (auto& g : GameData::allGames()) m_selected.insert(g);
    updateButtonStates();
}

void GameFilter::clearAll() {
    m_selected.clear();
    updateButtonStates();
}

void GameFilter::updateButtonStates() {
    for (auto it = m_buttons.begin(); it != m_buttons.end(); ++it) {
        bool on = m_selected.contains(it.key());
        QString gc = it.value()->property("gameColor").toString();

        if (on) {
            it.value()->setStyleSheet(
                QString(
                    "QPushButton { background: rgba(%1,%2,%3,0.12); border: 1px solid %4; color: %4;"
                    "  font-size: 10px; font-weight: 600; padding: 0 7px;"
                    "  font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 2px; }"
                ).arg(QColor(gc).red()).arg(QColor(gc).green()).arg(QColor(gc).blue()).arg(gc)
            );
        } else {
            it.value()->setStyleSheet(
                QString(
                    "QPushButton { background: #0c0c0c; border: 1px solid #222; color: #777;"
                    "  font-size: 10px; font-weight: 600; padding: 0 7px;"
                    "  font-family: 'JetBrains Mono', 'Consolas', monospace; border-radius: 2px; }"
                    "QPushButton:hover { border-color: %1; color: %1; }"
                ).arg(gc)
            );
        }
    }

    // Update count
    auto* countLabel = findChild<QLabel*>("countLabel");
    if (countLabel) {
        countLabel->setText(QString("%1 game%2 selected")
            .arg(m_selected.size())
            .arg(m_selected.size() != 1 ? "s" : ""));
    }
}
