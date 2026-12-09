#include "DexTracker.h"
#include "ImageStore.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

// Match the main widget's style constants exactly
namespace TStyle {
    const QColor bg         = QColor(13, 13, 13);
    const QColor surface    = QColor(17, 17, 17);
    const QColor surfaceDark= QColor(10, 10, 10);
    const QColor border     = QColor(34, 34, 34);
    const QColor borderLight= QColor(26, 26, 26);
    const QColor accent     = QColor(192, 57, 43);
    const QColor textWhite  = QColor(238, 238, 238);
    const QColor textGray   = QColor(136, 136, 136);
    const QColor textDim    = QColor(110, 110, 116);
    const QColor textDark   = QColor(120, 120, 126);
    const QColor led1       = QColor(93, 173, 226);
    const QColor led2       = QColor(36, 113, 163);

    const QString fontFamily = "'JetBrains Mono', 'Consolas', 'Courier New', monospace";
}

// ===================== PANEL =====================

DexTrackerPanel::DexTrackerPanel(ImageStore* images, QWidget* parent)
    : QWidget(parent)
    , m_images(images)
{
    buildUI();
    connect(m_images, &ImageStore::arrived, this, [this] { if (isVisible()) showSprites(); });
}

void DexTrackerPanel::buildUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    setStyleSheet(QString("background: %1;").arg(TStyle::bg.name()));

    // ── HEADER (matches main widget header exactly) ──
    auto* header = new QWidget();
    header->setFixedHeight(36);
    header->setStyleSheet(QString("background: %1; border-bottom: 1px solid %2;")
        .arg(TStyle::surface.name(), TStyle::borderLight.name()));
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(12, 0, 8, 0);

    // LED dot — same as main header
    auto* led = new QWidget();
    led->setFixedSize(10, 10);
    led->setStyleSheet(QString(
        "background: qradialgradient(cx:0.35, cy:0.35, radius:0.5, fx:0.35, fy:0.35, stop:0 %1, stop:1 %2);"
        "border-radius: 5px; border: 1.5px solid %3;"
    ).arg(TStyle::led1.name(), TStyle::led2.name(), TStyle::led2.darker().name()));
    headerLayout->addWidget(led);

    auto* titleLabel = new QLabel("DEX TRACKER");
    titleLabel->setStyleSheet(QString("color: %1; font-size: 10px; font-weight: 800; letter-spacing: 2.5px; font-family: %2;")
        .arg(TStyle::accent.name(), TStyle::fontFamily));
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    m_progressLabel = new QLabel("0 / 1025");
    m_progressLabel->setStyleSheet(QString("color: %1; font-size: 11px; font-weight: 700; font-family: %2;")
        .arg(TStyle::textDim.name(), TStyle::fontFamily));
    headerLayout->addWidget(m_progressLabel);

    auto* closeBtn = new QPushButton("✕");
    closeBtn->setFixedSize(22, 22);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(
        QString("QPushButton { background: #1a1a1a; border: 1px solid #2a2a2a; color: #555; font-size: 10px; border-radius: 3px; font-family: %1; }"
        "QPushButton:hover { border-color: #444; color: #999; }").arg(TStyle::fontFamily));
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
    headerLayout->addWidget(closeBtn);

    mainLayout->addWidget(header);

    // ── PROGRESS BAR ──
    auto* progressBarBg = new QWidget();
    progressBarBg->setFixedHeight(6);
    progressBarBg->setStyleSheet(QString("background: %1; border-bottom: 1px solid %2;")
        .arg(TStyle::surfaceDark.name(), TStyle::borderLight.name()));
    auto* progressBarLayout = new QHBoxLayout(progressBarBg);
    progressBarLayout->setContentsMargins(0, 0, 0, 0);

    m_progressBar = new QWidget();
    m_progressBar->setFixedHeight(4);
    m_progressBar->setStyleSheet(QString("background: %1;").arg(TStyle::accent.name()));
    m_progressBar->setFixedWidth(0);
    progressBarLayout->addWidget(m_progressBar);
    progressBarLayout->addStretch();

    mainLayout->addWidget(progressBarBg);

    // ── SCROLL AREA WITH GRID ──
    m_scrollArea = new QScrollArea();
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(
        QString("QScrollArea { background: %1; border: none; }"
        "QScrollBar:vertical { width: 4px; background: %1; }"
        "QScrollBar::handle:vertical { background: %2; border-radius: 2px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }")
        .arg(TStyle::bg.name(), TStyle::border.name()));

    m_gridWidget = new QWidget();
    m_gridWidget->setStyleSheet(QString("background: %1;").arg(TStyle::bg.name()));
    m_gridLayout = new QGridLayout(m_gridWidget);
    m_gridLayout->setContentsMargins(6, 6, 6, 6);
    m_gridLayout->setSpacing(2);

    // Create all 1025 cells
    for (int i = 0; i < TOTAL; i++) {
        int id = i + 1;
        auto* cell = new QLabel();
        cell->setFixedSize(CELL_SIZE, CELL_SIZE);
        cell->setAlignment(Qt::AlignCenter);
        cell->setStyleSheet(
            QString("background: %1; border: 1px solid %2; border-radius: 2px;"
            "color: %3; font-size: 6px; font-weight: 700; font-family: %4;")
            .arg(TStyle::surface.name(), TStyle::borderLight.name(),
                 TStyle::textDark.name(), TStyle::fontFamily));
        cell->setText(QString::number(id));
        cell->setCursor(Qt::PointingHandCursor);
        cell->setProperty("pokemonId", id);
        cell->installEventFilter(this);

        m_gridLayout->addWidget(cell, i / COLS, i % COLS);
        m_cells[id] = cell;
    }

    m_scrollArea->setWidget(m_gridWidget);
    mainLayout->addWidget(m_scrollArea, 1);

    // ── FOOTER (matches main widget footer) ──
    auto* footer = new QWidget();
    footer->setFixedHeight(28);
    footer->setStyleSheet(QString("background: #0f0f0f; border-top: 1px solid %1;")
        .arg(TStyle::borderLight.name()));
    auto* footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(12, 0, 12, 0);

    auto* footerLabel = new QLabel("DAILY POKÉMON ONLY");
    footerLabel->setStyleSheet(QString("color: %1; font-size: 10px; font-weight: 700; letter-spacing: 1.5px; font-family: %2;")
        .arg(TStyle::textDark.name(), TStyle::fontFamily));
    footerLayout->addWidget(footerLabel);
    footerLayout->addStretch();

    auto* pulseDot = new QWidget();
    pulseDot->setFixedSize(5, 5);
    pulseDot->setStyleSheet(QString("background: %1; border-radius: 2px;").arg(TStyle::accent.name()));
    footerLayout->addWidget(pulseDot);

    mainLayout->addWidget(footer);
}

void DexTrackerPanel::refresh() {
    m_seen = DexTrackerData::loadSeen();
    int count = m_seen.size();
    m_progressLabel->setText(QString("%1 / %2").arg(count).arg(TOTAL));

    // Update progress bar width
    int barWidth = int((float(count) / TOTAL) * (width() - 2));
    m_progressBar->setFixedWidth(qMax(0, barWidth));

    // Ones you've seen get a red border and a picture. The rest just have their number.
    for (auto it = m_cells.begin(); it != m_cells.end(); ++it) {
        const bool seen = m_seen.contains(it.key());
        it.value()->setText(QString::number(it.key()));         // also clears the picture
        it.value()->setStyleSheet(
            QString("background: %1; border: 1px solid %2; border-radius: 2px;"
            "color: %3; font-size: 8px; font-weight: 700; font-family: %4;")
            .arg(TStyle::surface.name(), (seen ? TStyle::accent : TStyle::borderLight).name(),
                 (seen ? TStyle::textWhite : TStyle::textDim).name(), TStyle::fontFamily));
    }
    showSprites();
}

void DexTrackerPanel::showSprites() {
    for (int id : m_seen) {
        QLabel* cell = m_cells.value(id, nullptr);
        if (!cell || !cell->pixmap().isNull()) continue;
        const QPixmap sprite = m_images->picture(QString("%1.png").arg(id), CELL_SIZE - 2, devicePixelRatioF());
        if (!sprite.isNull()) cell->setPixmap(sprite);
    }
}

// Click on a seen Pokémon to load it
bool DexTrackerPanel::eventFilter(QObject* obj, QEvent* event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        auto* cell = qobject_cast<QLabel*>(obj);
        if (cell) {
            int id = cell->property("pokemonId").toInt();
            if (id > 0 && m_seen.contains(id)) {
                emit pokemonClicked(id);
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}
