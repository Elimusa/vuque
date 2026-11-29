#include "Platform.h"

namespace Platform {

Kind current()
{
#if defined(Q_OS_WIN)
    return Kind::Windows;
#elif defined(Q_OS_MACOS)
    return Kind::MacOS;
#elif defined(Q_OS_LINUX)
    return Kind::Linux;
#else
    return Kind::Unknown;
#endif
}

QString name()
{
    switch (current()) {
    case Kind::Windows:
        return QStringLiteral("windows-x86-64");
    case Kind::Linux:
        return QStringLiteral("linux");
    case Kind::MacOS:
        return QStringLiteral("macos");
    default:
        return QStringLiteral("unknown");
    }
}

} // namespace Platform
