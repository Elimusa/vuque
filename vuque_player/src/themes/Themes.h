#pragma once

#include "ThemeSpec.h"

// 每个主题一个工厂函数（对应一个 .cpp 常量数据文件）。
namespace Theme {

ThemeSpec darkTianqing();
ThemeSpec darkTenghuang();
ThemeSpec darkFuzi();
ThemeSpec darkLixiu();
ThemeSpec darkFalan();
ThemeSpec darkFahong();
ThemeSpec darkTianlan();
ThemeSpec darkAnjin();

ThemeSpec lightGuanlv();
ThemeSpec lightJiangzi();
ThemeSpec lightGuzi();
ThemeSpec lightHuaran();
ThemeSpec lightPulan();
ThemeSpec lightXina();
ThemeSpec lightSonglv();
ThemeSpec lightZhuanhong();

} // namespace Theme
