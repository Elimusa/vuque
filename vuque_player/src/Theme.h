#pragma once

#include <QColor>
#include <QList>
#include <QString>

namespace Theme {

enum class Mode { Dark, Light };

struct AccentSpec {
    const char *id;
    const char *label;
    QColor base;
    QColor deep;
    QColor end;
    QColor hot;
    QColor light;
};

struct Palette {
    // 背景
    QColor bgBase;
    QColor glowA;
    QColor glowB;
    QColor glowC;
    QColor dot;

    // 文本
    QColor textPrimary;
    QColor textBright;
    QColor textSoft;
    QColor textMuted;
    QColor textFaint;

    // 强调色衍生
    QColor accentBase;
    QColor accentDeep;
    QColor accentEnd;
    QColor accentHot;
    QColor accentLight;
    QColor accentHover;
    QColor accentDeepHover;
    QColor accentHotHover;
    QColor accentTagText;

    // 面板
    QColor shellGradA;
    QColor shellGradB;
    QColor line;
    QColor lineSoft;
    QColor lineStrong;
    QColor rowBorder;
    QColor hover;
    QColor control;
    QColor chipBg;
    QColor ghostBg;
    QColor pageBg;
    QColor tableBg;
    QColor tagBg;
    QColor tagBorder;
    QColor playerGradA;
    QColor playerGradB;
    QColor sidebarGradA;
    QColor sidebarGradB;
    QColor headerBg;
    QColor detailGradA;
    QColor detailGradB;
    QColor lyricsBg;
    QColor modalBg;
    QColor panelSolid;
    QColor modalPanelA;
    QColor modalPanelB;
    QColor toastBg;
    QColor toastBorder;
    QColor scrollbar;
    QColor sliderTrack;
    QColor iconDefault;
};

Mode currentMode();
QString currentAccentId();
const Palette &palette();
void setTheme(Mode mode, const QString &accentId);
QString styleSheet();
const QList<AccentSpec> &accents();
QColor withAlpha(const QColor &color, int alpha);

} // namespace Theme
