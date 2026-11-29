#pragma once

#include <QSlider>
#include <QWidget>

class QEnterEvent;

class QPropertyAnimation;
class QTimer;

class GradientSlider : public QSlider
{
    Q_OBJECT
public:
    explicit GradientSlider(Qt::Orientation orientation, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool event(QEvent *event) override;

private:
    bool m_hover = false;
};

class CoverArt : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal angle READ angle WRITE setAngle)
public:
    explicit CoverArt(QWidget *parent = nullptr);

    qreal angle() const { return m_angle; }
    void setAngle(qreal value);

    void setPlaying(bool playing);
    bool isPlaying() const { return m_playing; }
    void setHue(int hue);
    void setRoundRadius(int radius) { m_radius = radius; }

    // 交互模式：封面叠加播放/暂停按钮，点击触发 playToggled
    void setInteractive(bool on);
    bool isInteractive() const { return m_interactive; }
    // 是否叠加播放按钮（没有选中歌曲时置 false）
    void setShowPlayButton(bool on);

signals:
    void playToggled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    qreal m_angle = 0;
    int m_hue = 250;
    int m_radius = 16;
    bool m_playing = false;
    bool m_interactive = false;
    bool m_showPlayButton = false;
    bool m_hover = false;
    QPropertyAnimation *m_spin = nullptr;
};

class EqualizerBar : public QWidget
{
    Q_OBJECT
public:
    explicit EqualizerBar(QWidget *parent = nullptr);

    void setLive(bool live);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_live = false;
    QTimer *m_timer = nullptr;
    int m_phase = 0;
};
