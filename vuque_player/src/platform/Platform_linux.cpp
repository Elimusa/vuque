#include "Platform.h"

#include <QWidget>

namespace Platform {

// Linux 平台适配入口。
// 当前官方支持范围是 Windows x86-64；Linux 由社区贡献实现。
// 可在此处理 X11/Wayland 下的无边框窗口拖动、边缘缩放、窗口阴影等原生行为。
bool handleNativeEvent(QWidget *window, const QByteArray &eventType, void *message, qintptr *result)
{
    Q_UNUSED(window);
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
    return false;
}

} // namespace Platform
