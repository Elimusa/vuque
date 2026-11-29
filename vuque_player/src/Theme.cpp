#include "Theme.h"

#include <QFile>
#include <QGuiApplication>
#include <QHash>

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#include <QStyleHints>
#elif defined(Q_OS_WIN)
#include <QSettings>
#endif

#include <algorithm>

namespace {

QString hex(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

QString rgba(const QColor &c, int alpha)
{
    return QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(c.red())
        .arg(c.green())
        .arg(c.blue())
        .arg(QString::number(alpha / 255.0, 'f', 3));
}

struct ThemeState {
    Theme::ModeSetting modeSetting = Theme::ModeSetting::System;
    bool systemDark = false;
    QString darkId = QStringLiteral("dark-tianqing");
    QString lightId = QStringLiteral("light-guanlv");
};

ThemeState &state()
{
    static ThemeState s;
    return s;
}

} // namespace

namespace Theme {

Mode currentMode()
{
    const ThemeState &s = state();
    switch (s.modeSetting) {
    case ModeSetting::Dark:
        return Mode::Dark;
    case ModeSetting::Light:
        return Mode::Light;
    case ModeSetting::System:
        return s.systemDark ? Mode::Dark : Mode::Light;
    }
    return Mode::Light;
}

ModeSetting currentModeSetting()
{
    return state().modeSetting;
}

QString currentThemeId()
{
    return currentMode() == Mode::Dark ? state().darkId : state().lightId;
}

QString currentThemeName()
{
    const ThemeSpec *spec = themeById(currentThemeId());
    return spec ? spec->name : QString();
}

QString darkThemeId()
{
    return state().darkId;
}

QString lightThemeId()
{
    return state().lightId;
}

QString defaultThemeId(Mode mode)
{
    return mode == Mode::Dark ? QStringLiteral("dark-tianqing") : QStringLiteral("light-guanlv");
}

bool isSystemDark()
{
    return state().systemDark;
}

void setSystemDark(bool dark)
{
    state().systemDark = dark;
}

bool detectSystemDark()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#elif defined(Q_OS_WIN)
    QSettings settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                       QSettings::NativeFormat);
    return settings.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#else
    return false;
#endif
}

const QList<ThemeSpec> &themes()
{
    return registeredThemes();
}

QList<ThemeSpec> themesFor(Mode mode)
{
    QList<ThemeSpec> result;
    for (const ThemeSpec &spec : registeredThemes()) {
        if (spec.mode == mode) {
            result.append(spec);
        }
    }
    return result;
}

const ThemeSpec *themeById(const QString &id)
{
    for (const ThemeSpec &spec : registeredThemes()) {
        if (spec.id == id) {
            return &spec;
        }
    }
    return nullptr;
}

bool isThemeId(const QString &id, Mode mode)
{
    const ThemeSpec *spec = themeById(id);
    return spec && spec->mode == mode;
}

void configure(ModeSetting setting, const QString &darkId, const QString &lightId)
{
    ThemeState &s = state();
    if (setting == ModeSetting::Dark || setting == ModeSetting::Light || setting == ModeSetting::System) {
        s.modeSetting = setting;
    } else {
        s.modeSetting = ModeSetting::System;
    }
    s.darkId = isThemeId(darkId, Mode::Dark) ? darkId : defaultThemeId(Mode::Dark);
    s.lightId = isThemeId(lightId, Mode::Light) ? lightId : defaultThemeId(Mode::Light);
}

void setModeSetting(ModeSetting setting)
{
    state().modeSetting = setting;
}

void setThemeId(Mode mode, const QString &id)
{
    if (!isThemeId(id, mode)) {
        return;
    }
    if (mode == Mode::Dark) {
        state().darkId = id;
    } else {
        state().lightId = id;
    }
}

const ThemeSpec &palette()
{
    const ThemeSpec *spec = themeById(currentThemeId());
    if (!spec) {
        spec = &registeredThemes().first();
    }
    return *spec;
}

QString styleSheet()
{
    QFile file(QStringLiteral(":/resources/theme.qss"));
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    QString sheet = QString::fromUtf8(file.readAll());

    const ThemeSpec &p = palette();
    QHash<QString, QString> tokens;
    tokens[QStringLiteral("@textPrimary")] = hex(p.textPrimary);
    tokens[QStringLiteral("@textBright")] = hex(p.textBright);
    tokens[QStringLiteral("@textSoft")] = hex(p.textSoft);
    tokens[QStringLiteral("@textMuted")] = hex(p.textMuted);
    tokens[QStringLiteral("@textFaint")] = hex(p.textFaint);
    tokens[QStringLiteral("@accent")] = hex(p.accentBase);
    tokens[QStringLiteral("@accentDeep")] = hex(p.accentDeep);
    tokens[QStringLiteral("@accentEnd")] = hex(p.accentEnd);
    tokens[QStringLiteral("@accentHot")] = hex(p.accentHot);
    tokens[QStringLiteral("@accentLight")] = hex(p.accentLight);
    tokens[QStringLiteral("@accentHover")] = hex(p.accentHover);
    tokens[QStringLiteral("@accentDeepHover")] = hex(p.accentDeepHover);
    tokens[QStringLiteral("@accentHotHover")] = hex(p.accentHotHover);
    tokens[QStringLiteral("@accentTagText")] = hex(p.accentTagText);
    tokens[QStringLiteral("@accentOn")] = hex(p.accentOn);
    tokens[QStringLiteral("@buttonA")] = hex(p.buttonA);
    tokens[QStringLiteral("@buttonB")] = hex(p.buttonB);
    tokens[QStringLiteral("@buttonAHover")] = hex(p.buttonAHover);
    tokens[QStringLiteral("@buttonBHover")] = hex(p.buttonBHover);
    tokens[QStringLiteral("@accentA36")] = rgba(p.accentBase, 36);
    tokens[QStringLiteral("@accentA71")] = rgba(p.accentBase, 71);
    tokens[QStringLiteral("@accentA41")] = rgba(p.accentBase, 41);
    tokens[QStringLiteral("@accentA122")] = rgba(p.accentBase, 122);
    tokens[QStringLiteral("@accentA51")] = rgba(p.accentBase, 51);
    tokens[QStringLiteral("@accentA33")] = rgba(p.accentBase, 33);
    tokens[QStringLiteral("@shellA")] = rgba(p.shellGradA, p.shellGradA.alpha());
    tokens[QStringLiteral("@shellB")] = rgba(p.shellGradB, p.shellGradB.alpha());
    tokens[QStringLiteral("@line")] = rgba(p.line, p.line.alpha());
    tokens[QStringLiteral("@lineSoft")] = rgba(p.lineSoft, p.lineSoft.alpha());
    tokens[QStringLiteral("@lineStrong")] = rgba(p.lineStrong, p.lineStrong.alpha());
    tokens[QStringLiteral("@rowBorder")] = rgba(p.rowBorder, p.rowBorder.alpha());
    tokens[QStringLiteral("@hover")] = rgba(p.hover, p.hover.alpha());
    tokens[QStringLiteral("@control")] = rgba(p.control, p.control.alpha());
    tokens[QStringLiteral("@chipBg")] = rgba(p.chipBg, p.chipBg.alpha());
    tokens[QStringLiteral("@ghostBg")] = rgba(p.ghostBg, p.ghostBg.alpha());
    tokens[QStringLiteral("@pageBg")] = rgba(p.pageBg, p.pageBg.alpha());
    tokens[QStringLiteral("@tableBg")] = rgba(p.tableBg, p.tableBg.alpha());
    tokens[QStringLiteral("@tagBg")] = rgba(p.tagBg, p.tagBg.alpha());
    tokens[QStringLiteral("@tagBorder")] = rgba(p.tagBorder, p.tagBorder.alpha());
    tokens[QStringLiteral("@playerGradA")] = rgba(p.playerGradA, p.playerGradA.alpha());
    tokens[QStringLiteral("@playerGradB")] = rgba(p.playerGradB, p.playerGradB.alpha());
    tokens[QStringLiteral("@sidebarA")] = rgba(p.sidebarGradA, p.sidebarGradA.alpha());
    tokens[QStringLiteral("@sidebarB")] = rgba(p.sidebarGradB, p.sidebarGradB.alpha());
    tokens[QStringLiteral("@headerBg")] = rgba(p.headerBg, p.headerBg.alpha());
    tokens[QStringLiteral("@detailA")] = rgba(p.detailGradA, p.detailGradA.alpha());
    tokens[QStringLiteral("@detailB")] = rgba(p.detailGradB, p.detailGradB.alpha());
    tokens[QStringLiteral("@lyricsBg")] = rgba(p.lyricsBg, p.lyricsBg.alpha());
    tokens[QStringLiteral("@modalBg")] = rgba(p.modalBg, p.modalBg.alpha());
    tokens[QStringLiteral("@panelSolid")] = hex(p.panelSolid);
    tokens[QStringLiteral("@modalPanelA")] = hex(p.modalPanelA);
    tokens[QStringLiteral("@modalPanelB")] = hex(p.modalPanelB);
    tokens[QStringLiteral("@toastBg")] = rgba(p.toastBg, p.toastBg.alpha());
    tokens[QStringLiteral("@toastOn")] = hex(p.toastOn);
    tokens[QStringLiteral("@toastBorder")] = rgba(p.toastBorder, p.toastBorder.alpha());
    tokens[QStringLiteral("@scrollbar")] = rgba(p.scrollbar, p.scrollbar.alpha());
    tokens[QStringLiteral("@fieldBg")] = rgba(p.fieldBg, p.fieldBg.alpha());
    // 歌词管理删除按钮：危险态取自当前主题强调色，避免跨主题硬编码。
    tokens[QStringLiteral("@dangerSoft")] = rgba(p.accentHot, 51);
    tokens[QStringLiteral("@danger")] = hex(p.accentHot);

    // 长令牌先替换，避免 @accent 截断 @accentOn、@line 截断 @lineSoft。
    QList<QString> keys = tokens.keys();
    std::sort(keys.begin(), keys.end(), [](const QString &a, const QString &b) { return a.size() > b.size(); });
    for (const QString &key : keys) {
        sheet.replace(key, tokens.value(key));
    }
    return sheet;
}

} // namespace Theme
