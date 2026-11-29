#pragma once

#include <QByteArray>
#include <QColor>
#include <QString>

namespace Theme {

enum class Mode { Dark, Light };
enum class ModeSetting { Dark, Light, System };

// 每个主题一份完整配色：QSS 模板与自绘控件都从这里取值，不允许控件内写死颜色。
struct ThemeSpec {
    QString id;
    QString name;
    Mode mode = Mode::Dark;

    // 背景与光晕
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

    // 强调色
    QColor accentBase;
    QColor accentDeep;
    QColor accentEnd;
    QColor accentHot;
    QColor accentLight;
    QColor accentHover;
    QColor accentDeepHover;
    QColor accentHotHover;
    QColor accentTagText;
    QColor accentOn;
    QColor buttonA;
    QColor buttonB;
    QColor buttonAHover;
    QColor buttonBHover;

    // 面板、线条、控件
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
    QColor toastOn;
    QColor toastBorder;
    QColor scrollbar;
    QColor sliderTrack;
    QColor fieldBg;
    QColor iconDefault;
};

// 兼容旧调用点：Palette 即当前生效的 ThemeSpec。
using Palette = ThemeSpec;

QColor withAlpha(const QColor &color, int alpha);

// 由主题的 CSS 变量串（与 demo/css/themes/*.css 同构）填充常量数据。
ThemeSpec parseTheme(Mode mode, const QString &id, const QString &name, const QByteArray &vars);

} // namespace Theme
