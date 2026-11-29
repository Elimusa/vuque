#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

class QWidget;

namespace Platform {

enum class Kind {
    Windows,
    Linux,
    MacOS,
    Unknown
};

Kind current();
QString name();

// 平台相关的原生窗口消息处理。
// 返回 true 表示事件已被平台层消费，功能层不需要继续处理。
bool handleNativeEvent(QWidget *window, const QByteArray &eventType, void *message, qintptr *result);

} // namespace Platform
