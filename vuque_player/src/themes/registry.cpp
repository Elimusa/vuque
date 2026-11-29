#include "Themes.h"

namespace Theme {

// 注册字典：新增主题只需在此登记一行，并在 Themes.h/CMakeLists.txt 加对应声明与文件。
const QList<ThemeSpec> &registeredThemes()
{
    static const QList<ThemeSpec> themes = {
        darkTianqing(), darkTenghuang(), darkFuzi(), darkLixiu(),
        darkFalan(), darkFahong(), darkTianlan(), darkAnjin(),
        lightGuanlv(), lightJiangzi(), lightGuzi(), lightHuaran(),
        lightPulan(), lightXina(), lightSonglv(), lightZhuanhong(),
    };
    return themes;
}

} // namespace Theme
