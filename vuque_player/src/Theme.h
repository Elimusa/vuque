#pragma once

#include "themes/ThemeSpec.h"

namespace Theme {

// 注册表（themes/registry.cpp），按菜单顺序排列。
const QList<ThemeSpec> &registeredThemes();

Mode currentMode();                // 当前生效的深色/浅色模式
ModeSetting currentModeSetting();  // 用户选择的模式（含跟随系统）
QString currentThemeId();
QString currentThemeName();
QString darkThemeId();
QString lightThemeId();
QString defaultThemeId(Mode mode);

bool isSystemDark();
void setSystemDark(bool dark);
bool detectSystemDark();

const ThemeSpec &palette();        // 当前生效的整套配色，供 QSS 与自绘控件共用
const QList<ThemeSpec> &themes();
QList<ThemeSpec> themesFor(Mode mode);
const ThemeSpec *themeById(const QString &id);
bool isThemeId(const QString &id, Mode mode);

void configure(ModeSetting setting, const QString &darkId, const QString &lightId);
void setModeSetting(ModeSetting setting);
void setThemeId(Mode mode, const QString &id);

QString styleSheet();

} // namespace Theme
