// ShinySparkle.h - the golden flash over the picture on shiny days.
#pragma once

#include <QTimer>
#include <QWidget>

class ShinySparkle : public QWidget {
    Q_OBJECT

public:
    explicit ShinySparkle(QWidget* parent = nullptr);
    void play();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int m_frame = 0;
    QTimer m_timer;
};
