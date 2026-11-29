#include "ThemeSpec.h"

#include <QHash>

namespace Theme {

QColor withAlpha(const QColor &color, int alpha)
{
    QColor copy = color;
    copy.setAlpha(alpha);
    return copy;
}

namespace {

double channel(const QString &text)
{
    bool ok = false;
    const double value = text.trimmed().toDouble(&ok);
    return ok ? value : 0.0;
}

QColor parseColor(const QString &value)
{
    const QString v = value.trimmed();
    if (v.startsWith(QLatin1Char('#'))) {
        return QColor(v);
    }
    if (v.startsWith(QLatin1String("rgba(")) && v.endsWith(QLatin1Char(')'))) {
        const QStringList parts = v.mid(5, v.size() - 6).split(QLatin1Char(','));
        if (parts.size() == 4) {
            return QColor(parts.at(0).toInt(), parts.at(1).toInt(), parts.at(2).toInt(),
                          qRound(channel(parts.at(3)) * 255.0));
        }
    }
    if (v.startsWith(QLatin1String("rgb(")) && v.endsWith(QLatin1Char(')'))) {
        const QStringList parts = v.mid(4, v.size() - 5).split(QLatin1Char(','));
        if (parts.size() == 3) {
            return QColor(parts.at(0).toInt(), parts.at(1).toInt(), parts.at(2).toInt());
        }
    }
    return QColor();
}

} // namespace

ThemeSpec parseTheme(Mode mode, const QString &id, const QString &name, const QByteArray &vars)
{
    QHash<QString, QString> map;
    for (const QByteArray &line : vars.split(';')) {
        const int pos = line.indexOf(':');
        if (pos <= 0) {
            continue;
        }
        map.insert(QString::fromUtf8(line.left(pos)).trimmed(),
                   QString::fromUtf8(line.mid(pos + 1)).trimmed());
    }
    const auto c = [&map](const char *key) {
        return parseColor(map.value(QStringLiteral("--") + QString::fromLatin1(key)));
    };

    ThemeSpec s;
    s.id = id;
    s.name = name;
    s.mode = mode;

    s.bgBase = c("bg");
    s.glowB = c("glow-b");
    s.glowC = c("glow-c");
    s.dot = c("dot");

    s.textPrimary = c("text");
    s.textBright = c("text-bright");
    s.textSoft = c("text-2");
    s.textMuted = c("muted");
    s.textFaint = c("muted-2");
    s.iconDefault = s.textSoft;

    s.accentBase = c("accent");
    s.accentDeep = c("accent-deep");
    s.accentEnd = c("accent-end");
    s.accentHot = c("accent-hot");
    s.accentLight = c("accent-light");
    s.accentTagText = c("accent-soft-text");
    s.accentOn = c("accent-on");
    if (!s.accentOn.isValid()) {
        s.accentOn = QColor(QStringLiteral("#ffffff"));
    }
    s.glowA = withAlpha(s.accentBase, 76);
    s.accentHover = s.accentBase.lighter(112);
    s.accentDeepHover = s.accentDeep.lighter(112);
    s.accentHotHover = s.accentHot.lighter(112);

    // 强调色按钮文字需达到 4.5:1：深色组的亮色渐变配深色前景，浅色组的深色渐变配白色前景。
    s.buttonA = s.accentBase;
    s.buttonB = mode == Mode::Dark ? s.accentEnd : s.accentDeep;
    s.buttonAHover = s.buttonA.lighter(112);
    s.buttonBHover = s.buttonB.lighter(112);

    s.shellGradA = c("shell-grad-a");
    s.shellGradB = c("shell-grad-b");
    s.line = c("line");
    s.lineSoft = c("line-soft");
    s.lineStrong = c("line-strong");
    s.rowBorder = c("row-border");
    s.hover = c("hover");
    s.control = c("control");
    s.chipBg = c("chip-bg");
    s.ghostBg = c("ghost-bg");
    s.pageBg = c("page-bg");
    s.tableBg = c("table-bg");
    s.tagBg = c("tag-bg");
    s.tagBorder = c("tag-border");
    s.playerGradA = c("player-grad-a");
    s.playerGradB = c("player-grad-b");
    s.sidebarGradA = c("sidebar-grad-a");
    s.sidebarGradB = c("sidebar-grad-b");
    s.headerBg = c("header-bg");
    s.detailGradA = c("detail-grad-a");
    s.detailGradB = c("detail-grad-b");
    s.lyricsBg = c("lyrics-bg");
    s.modalBg = c("modal-bg");
    s.panelSolid = c("panel-solid");
    s.modalPanelA = c("modal-panel-a");
    s.modalPanelB = c("modal-panel-b");
    s.toastBg = c("toast-bg");
    if (!s.toastBg.isValid()) {
        s.toastBg = QColor(24, 24, 34, 240);
    }
    // toast 前景按背景亮度反色：深色底用白，浅色底用近黑。
    const double toastLightness = (s.toastBg.red() * 0.299 + s.toastBg.green() * 0.587 + s.toastBg.blue() * 0.114) / 255.0;
    s.toastOn = toastLightness > 0.5 ? QColor(24, 24, 30) : QColor(255, 255, 255);
    s.toastBorder = c("toast-border");
    if (!s.toastBorder.isValid()) {
        s.toastBorder = QColor(255, 255, 255, 31);
    }
    s.scrollbar = c("scrollbar");
    s.sliderTrack = c("slider-track");
    s.fieldBg = c("field-bg");
    return s;
}

} // namespace Theme
