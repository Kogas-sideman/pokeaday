#include "ShinySparkle.h"
#include "Draw.h"

static const int FRAMES = 30;

ShinySparkle::ShinySparkle(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
    m_timer.setInterval(50);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (++m_frame > FRAMES) {
            m_timer.stop();
            hide();
        }
        update();
    });
}

void ShinySparkle::play() {
    m_frame = 0;
    show();
    raise();
    m_timer.start();
}

void ShinySparkle::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double progress = double(m_frame) / FRAMES;
    const double alpha = progress < 0.3 ? progress / 0.3 : 1 - (progress - 0.3) / 0.7;
    p.fillRect(rect(), withAlpha(Color::gold, alpha / 4));

    struct Star { double x, y, size, delay; };
    static const Star stars[] = {
        {0.2, 0.3, 9, 0.0}, {0.7, 0.2, 12, 0.1}, {0.5, 0.15, 15, 0.05}, {0.3, 0.7, 10, 0.15},
        {0.8, 0.6, 8, 0.08}, {0.15, 0.5, 9, 0.2}, {0.6, 0.8, 12, 0.12}, {0.85, 0.4, 10, 0.18},
    };
    for (const Star& s : stars) {
        double part = qBound(0.0, (progress - s.delay) / 0.5, 1.0);     // each one grows, then shrinks
        double size = s.size * (part < 0.5 ? part * 2 : 2 - part * 2);
        if (size >= 1) drawIcon(p, Icon::Star, QRectF(s.x * width() - size, s.y * height() - size, size * 2, size * 2), withAlpha(Color::gold, alpha));
    }
    if (progress > 0.15 && progress < 0.7) {
        double textAlpha = progress < 0.3 ? (progress - 0.15) / 0.15 : (0.7 - progress) / 0.4;
        drawText(p, rect().translated(2, 2), "SHINY!", pokeFont(Text::Large, 4), withAlpha(Qt::black, textAlpha), Qt::AlignCenter);
        drawText(p, rect(), "SHINY!", pokeFont(Text::Large, 4), withAlpha(Color::gold, textAlpha), Qt::AlignCenter);
    }
}
