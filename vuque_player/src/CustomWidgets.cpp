#include "CustomWidgets.h"

#include "Theme.h"

#include <QConicalGradient>
#include <QEnterEvent>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QPropertyAnimation>
#include <QTimer>

namespace {
QColor hsl(int h, int s, int l)
{
    return QColor::fromHslF((h % 360) / 360.0, s / 100.0, l / 100.0);
}
} // namespace

GradientSlider::GradientSlider(Qt::Orientation orientation, QWidget *parent)
    : QSlider(orientation, parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_Hover, true);
}

bool GradientSlider::event(QEvent *event)
{
    if (event->type() == QEvent::HoverEnter) {
        m_hover = true;
        update();
    } else if (event->type() == QEvent::HoverLeave) {
        m_hover = false;
        update();
    }
    return QSlider::event(event);
}

void GradientSlider::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool horizontal = orientation() == Qt::Horizontal;
    const QRect rect = this->rect().adjusted(1, 1, -1, -1);
    const int trackHeight = 6;
    QRectF track;
    if (horizontal) {
        const int y = rect.center().y() - trackHeight / 2;
        track = QRectF(rect.left(), y, rect.width(), trackHeight);
    } else {
        const int x = rect.center().x() - trackHeight / 2;
        track = QRectF(x, rect.top(), trackHeight, rect.height());
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::palette().sliderTrack);
    painter.drawRoundedRect(track, trackHeight / 2.0, trackHeight / 2.0);

    const int range = maximum() - minimum();
    const qreal ratio = range > 0 ? qreal(value() - minimum()) / range : 0.0;
    QRectF filled = track;
    if (horizontal) {
        filled.setWidth(track.width() * ratio);
    } else {
        filled.setHeight(track.height() * ratio);
        filled.moveBottom(track.bottom());
    }

    QLinearGradient gradient(track.topLeft(), horizontal ? track.topRight() : track.bottomLeft());
    gradient.setColorAt(0, Theme::palette().accentBase);
    gradient.setColorAt(1, Theme::palette().accentEnd);
    painter.setBrush(gradient);
    painter.drawRoundedRect(filled, trackHeight / 2.0, trackHeight / 2.0);

    QPointF thumbPos;
    if (horizontal) {
        thumbPos = QPointF(track.left() + track.width() * ratio, track.center().y());
    } else {
        thumbPos = QPointF(track.center().x(), track.bottom() - track.height() * ratio);
    }
    const qreal radius = m_hover ? 7.5 : 6.5;
    painter.setBrush(QColor(QStringLiteral("#ffffff")));
    painter.drawEllipse(thumbPos, radius, radius);
}

CoverArt::CoverArt(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    m_spin = new QPropertyAnimation(this, "angle", this);
    m_spin->setDuration(9000);
    m_spin->setStartValue(0);
    m_spin->setEndValue(360);
    m_spin->setLoopCount(-1);
}

void CoverArt::setAngle(qreal value)
{
    m_angle = value;
    update();
}

void CoverArt::setPlaying(bool playing)
{
    m_playing = playing;
    if (playing) {
        if (m_spin->state() == QPropertyAnimation::Paused) {
            m_spin->resume();
        } else if (m_spin->state() != QPropertyAnimation::Running) {
            m_spin->start();
        }
    } else if (m_spin->state() == QPropertyAnimation::Running) {
        m_spin->pause();
    }
    update();
}

void CoverArt::setInteractive(bool on)
{
    if (m_interactive == on) {
        return;
    }
    m_interactive = on;
    setCursor(on ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (!on) {
        m_hover = false;
    }
    update();
}

void CoverArt::setShowPlayButton(bool on)
{
    if (m_showPlayButton == on) {
        return;
    }
    m_showPlayButton = on;
    update();
}

void CoverArt::setHue(int hue)
{
    m_hue = hue % 360;
    update();
}

void CoverArt::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);

    QLinearGradient bg(box.topLeft(), box.bottomRight());
    bg.setColorAt(0, QColor(hsl(m_hue, 78, 62)));
    bg.setColorAt(1, QColor(hsl((m_hue + 48) % 360, 70, 34)));
    painter.setPen(Qt::NoPen);
    painter.setBrush(bg);
    painter.drawRoundedRect(box, m_radius, m_radius);

    const qreal inset = box.width() * 0.10;
    const QRectF discRect = box.adjusted(inset, inset, -inset, -inset);
    const QPointF center = discRect.center();

    painter.save();
    painter.translate(center);
    painter.rotate(m_angle);
    painter.translate(-center);

    QRadialGradient disc(center, discRect.width() / 2);
    disc.setColorAt(0, QColor(hsl(m_hue, 78, 62)));
    disc.setColorAt(1, QColor(hsl((m_hue + 48) % 360, 70, 34)));
    painter.setBrush(disc);
    painter.drawEllipse(discRect);

    painter.setPen(QColor(0, 0, 0, 70));
    for (qreal r = 3; r < discRect.width() / 2 - 2; r += 3.5) {
        painter.drawEllipse(center, r, r);
    }

    QConicalGradient shine(center, 45);
    shine.setColorAt(0, QColor(255, 255, 255, 90));
    shine.setColorAt(0.5, QColor(255, 255, 255, 0));
    shine.setColorAt(1, QColor(255, 255, 255, 70));
    painter.setPen(Qt::NoPen);
    painter.setBrush(shine);
    painter.drawEllipse(discRect);

    painter.restore();

    const qreal hole = box.width() * 0.11;
    painter.setBrush(QColor(QStringLiteral("#0a0a10")));
    painter.drawEllipse(center, hole, hole);
    painter.setPen(QColor(255, 255, 255, 70));
    painter.drawEllipse(center, hole, hole);

    // 交互模式：暂停时封面变成播放按钮，播放中悬停显示暂停按钮
    if (m_interactive && m_showPlayButton && (!m_playing || m_hover)) {
        const qreal r = box.width() * 0.28;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(10, 10, 16, 190));
        painter.drawEllipse(center, r, r);
        painter.setPen(QColor(255, 255, 255, 60));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, r, r);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 235));
        if (m_playing) {
            // 暂停：两条竖杠
            const qreal barW = r * 0.22;
            const qreal barH = r * 0.86;
            const qreal gap = r * 0.26;
            painter.drawRoundedRect(QRectF(center.x() - gap / 2 - barW, center.y() - barH / 2, barW, barH), 2, 2);
            painter.drawRoundedRect(QRectF(center.x() + gap / 2, center.y() - barH / 2, barW, barH), 2, 2);
        } else {
            // 播放：三角形
            const qreal h = r * 1.05;
            const qreal w = h * 0.92;
            QPolygonF tri;
            tri << QPointF(center.x() - w * 0.34, center.y() - h / 2);
            tri << QPointF(center.x() - w * 0.34, center.y() + h / 2);
            tri << QPointF(center.x() + w * 0.46, center.y());
            painter.drawPolygon(tri);
        }
    }
}

void CoverArt::mousePressEvent(QMouseEvent *event)
{
    if (m_interactive && m_showPlayButton && event->button() == Qt::LeftButton) {
        emit playToggled();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void CoverArt::enterEvent(QEnterEvent *event)
{
    m_hover = true;
    update();
    QWidget::enterEvent(event);
}

void CoverArt::leaveEvent(QEvent *event)
{
    m_hover = false;
    update();
    QWidget::leaveEvent(event);
}

EqualizerBar::EqualizerBar(QWidget *parent)
    : QWidget(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(120);
    connect(m_timer, &QTimer::timeout, this, [this] {
        m_phase = (m_phase + 1) % 24;
        update();
    });
}

void EqualizerBar::setLive(bool live)
{
    if (live == m_live) {
        return;
    }
    m_live = live;
    if (live) {
        m_timer->start();
    } else {
        m_timer->stop();
    }
    update();
}

void EqualizerBar::paintEvent(QPaintEvent *)
{
    if (!m_live) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QLinearGradient gradient(0, height(), 0, 0);
    gradient.setColorAt(0, Theme::palette().accentBase);
    gradient.setColorAt(1, Theme::palette().accentLight);
    painter.setBrush(gradient);
    painter.setPen(Qt::NoPen);

    const int barWidth = 3;
    const int gap = 2;
    const int totalWidth = 4 * barWidth + 3 * gap;
    int x = (width() - totalWidth) / 2;
    const int heights[4] = {6, 11, 4, 9};
    for (int i = 0; i < 4; ++i) {
        const int phase = (m_phase + i * 5) % 24;
        const int wave = qAbs(11 - phase);
        const int h = 4 + (heights[i] - 4) * (wave / 11.0);
        const int y = height() - h;
        painter.drawRoundedRect(QRectF(x, y, barWidth, h), 1.5, 1.5);
        x += barWidth + gap;
    }
}
