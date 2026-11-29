#include "Platform.h"

#include <QPoint>
#include <QRect>
#include <QWidget>
#include <QtGlobal>

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

namespace Platform {

bool handleNativeEvent(QWidget *window, const QByteArray &eventType, void *message, qintptr *result)
{
    Q_UNUSED(eventType);

#if defined(Q_OS_WIN)
    if (!window || !message || !result || window->isMaximized()) {
        return false;
    }
    auto *msg = static_cast<MSG *>(message);
    if (msg->message != WM_NCHITTEST) {
        return false;
    }

    const QPoint global(static_cast<short>(LOWORD(msg->lParam)), static_cast<short>(HIWORD(msg->lParam)));
    const QRect r = window->frameGeometry();
    const int margin = 8;
    const bool left = qAbs(global.x() - r.left()) <= margin;
    const bool right = qAbs(global.x() - r.right()) <= margin;
    const bool top = qAbs(global.y() - r.top()) <= margin;
    const bool bottom = qAbs(global.y() - r.bottom()) <= margin;

    if (top && left) *result = HTTOPLEFT;
    else if (top && right) *result = HTTOPRIGHT;
    else if (bottom && left) *result = HTBOTTOMLEFT;
    else if (bottom && right) *result = HTBOTTOMRIGHT;
    else if (left) *result = HTLEFT;
    else if (right) *result = HTRIGHT;
    else if (top) *result = HTTOP;
    else if (bottom) *result = HTBOTTOM;
    else return false;
    return true;
#else
    Q_UNUSED(window);
    Q_UNUSED(message);
    Q_UNUSED(result);
    return false;
#endif
}

} // namespace Platform
