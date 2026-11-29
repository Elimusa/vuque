#include "Icons.h"

#include <QHash>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace {

struct SvgDef {
    const char *body;
    bool filled;
};

const QHash<QString, SvgDef> &iconDefinitions()
{
    static const QHash<QString, SvgDef> defs = {
        {QStringLiteral("brand"),        SvgDef{R"(<circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="2.4"/><path d="M12 3v6.6" stroke-linecap="round"/>)", false}},
        {QStringLiteral("plus"),         SvgDef{R"(<path d="M12 5v14M5 12h14"/>)", false}},
        {QStringLiteral("folder"),       SvgDef{R"(<path d="M3 7.2A2.2 2.2 0 0 1 5.2 5h3.3l2 2.2H18.8A2.2 2.2 0 0 1 21 9.4v7.4a2.2 2.2 0 0 1-2.2 2.2H5.2A2.2 2.2 0 0 1 3 16.8Z"/>)", false}},
        {QStringLiteral("close"),        SvgDef{R"(<path d="M6 6l12 12M18 6L6 18"/>)", false}},
        {QStringLiteral("pencil"),       SvgDef{R"(<path d="M4 20l1-4L16.5 4.5a2.1 2.1 0 0 1 3 3L8 19l-4 1Z"/><path d="M14.5 6.5l3 3"/>)", false}},
        {QStringLiteral("win-minimize"), SvgDef{R"(<path d="M5 12h14"/>)", false}},
        {QStringLiteral("win-maximize"), SvgDef{R"(<rect x="5" y="5" width="14" height="14" rx="1"/>)", false}},
        {QStringLiteral("win-restore"),  SvgDef{R"(<path d="M8 8V5h11v11h-3"/><path d="M5 8h11v11H5Z"/>)", false}},
        {QStringLiteral("search"),       SvgDef{R"(<circle cx="11" cy="11" r="6.5"/><path d="M16 16l4.5 4.5"/>)", false}},
        {QStringLiteral("info"),         SvgDef{R"(<circle cx="12" cy="12" r="9"/><path d="M12 11v5.5M12 7.6v.6"/>)", false}},
        {QStringLiteral("shuffle"),      SvgDef{R"(<path d="M16 4h4v4"/><path d="M20 4l-5.5 5.5"/><path d="M16 20h4v-4"/><path d="M4 4l16 16"/><path d="M4 20l4.5-4.5"/>)", false}},
        {QStringLiteral("prev"),         SvgDef{R"(<path d="M7 5.5a1 1 0 0 1 1 1v11a1 1 0 0 1-2 0v-11a1 1 0 0 1 1-1Z"/><path d="M19 6.3v11.4a1 1 0 0 1-1.54.84l-8.4-5.7a1 1 0 0 1 0-1.68l8.4-5.7A1 1 0 0 1 19 6.3Z"/>)", true}},
        {QStringLiteral("play"),         SvgDef{R"(<path d="M8.5 5.8v12.4a1 1 0 0 0 1.53.85l9.6-6.2a1 1 0 0 0 0-1.7l-9.6-6.2a1 1 0 0 0-1.53.85Z"/>)", true}},
        {QStringLiteral("pause"),        SvgDef{R"(<rect x="7.5" y="5.5" width="3.4" height="13" rx="1.2"/><rect x="13.1" y="5.5" width="3.4" height="13" rx="1.2"/>)", true}},
        {QStringLiteral("next"),         SvgDef{R"(<path d="M17 5.5a1 1 0 0 0-1 1v11a1 1 0 0 0 2 0v-11a1 1 0 0 0-1-1Z"/><path d="M5 6.3v11.4a1 1 0 0 0 1.54.84l8.4-5.7a1 1 0 0 0 0-1.68l-8.4-5.7A1 1 0 0 0 5 6.3Z"/>)", true}},
        {QStringLiteral("repeat"),       SvgDef{R"(<path d="M17 3l3 3-3 3"/><path d="M20 6H8a4 4 0 0 0-4 4v1"/><path d="M7 21l-3-3 3-3"/><path d="M4 18h12a4 4 0 0 0 4-4v-1"/>)", false}},
        {QStringLiteral("repeat-one"),   SvgDef{R"(<path d="M17 3l3 3-3 3"/><path d="M20 6H10a4 4 0 0 0-4 4v1"/><path d="M7 21l-3-3 3-3"/><path d="M4 18h10a4 4 0 0 0 4-4v-1"/><path d="M11.5 9.5l2-1v6"/><path d="M10.5 15h3"/>)", false}},
        {QStringLiteral("repeat-off"),   SvgDef{R"(<path d="M17 3l3 3-3 3"/><path d="M20 6H8a4 4 0 0 0-4 4v1"/><path d="M7 21l-3-3 3-3"/><path d="M4 18h12a4 4 0 0 0 4-4v-1"/><path d="M5 5l14 14"/>)", false}},
        {QStringLiteral("volume"),       SvgDef{R"(<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M15.5 8.5a5 5 0 0 1 0 7"/><path d="M18.5 6a9 9 0 0 1 0 12"/>)", false}},
        {QStringLiteral("volume-low"),   SvgDef{R"(<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M15.5 9.5a4 4 0 0 1 0 5"/>)", false}},
        {QStringLiteral("mute"),         SvgDef{R"(<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M16 9.5l5 5M21 9.5l-5 5"/>)", false}},
        {QStringLiteral("left"),         SvgDef{R"(<path d="M15 5l-7 7 7 7"/>)", false}},
        {QStringLiteral("right"),        SvgDef{R"(<path d="M9 5l7 7-7 7"/>)", false}},
        {QStringLiteral("check"),        SvgDef{R"(<path d="M20 6 9 17l-5-5"/>)", false}},
        {QStringLiteral("list"),         SvgDef{R"(<path d="M4 6h16M4 12h16M4 18h10"/>)", false}},
        {QStringLiteral("music"),        SvgDef{R"(<path d="M9 17.5V6.2a1 1 0 0 1 .8-1l8-1.7a1 1 0 0 1 1.2 1v10.5"/><circle cx="6.5" cy="17.5" r="2.5"/><circle cx="16.5" cy="15" r="2.5"/>)", false}},
        {QStringLiteral("gear"),         SvgDef{R"(<circle cx="12" cy="12" r="3.1"/><path d="M19.4 15a1.7 1.7 0 0 0 .34 1.87l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.7 1.7 0 0 0-1.87-.34 1.7 1.7 0 0 0-1 1.55V21a2 2 0 1 1-4 0v-.09a1.7 1.7 0 0 0-1-1.55 1.7 1.7 0 0 0-1.87.34l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.7 1.7 0 0 0 .34-1.87 1.7 1.7 0 0 0-1.55-1H3a2 2 0 1 1 0-4h.09a1.7 1.7 0 0 0 1.55-1 1.7 1.7 0 0 0-.34-1.87l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.7 1.7 0 0 0 1.87.34h.09a1.7 1.7 0 0 0 1-1.55V3a2 2 0 1 1 4 0v.09a1.7 1.7 0 0 0 1 1.55 1.7 1.7 0 0 0 1.87-.34l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.7 1.7 0 0 0-.34 1.87v.09a1.7 1.7 0 0 0 1.55 1H21a2 2 0 1 1 0 4h-.09a1.7 1.7 0 0 0-1.55 1Z"/>)", false}},
    };
    return defs;
}

SvgDef definition(const QString &name)
{
    static const SvgDef fallback{R"(<circle cx="12" cy="12" r="9"/>)", false};
    return iconDefinitions().value(name, fallback);
}

} // namespace

namespace Icons {

QIcon icon(const QString &name, const QString &color)
{
    static QHash<QString, QIcon> cache;
    const QString key = name + color;
    const auto it = cache.constFind(key);
    if (it != cache.constEnd()) {
        return it.value();
    }

    const SvgDef def = definition(name);
    const QString paint = def.filled
        ? QStringLiteral("fill=\"%1\" stroke=\"none\"")
            .arg(color)
        : QStringLiteral("fill=\"none\" stroke=\"%1\" stroke-width=\"1.8\" stroke-linecap=\"round\" stroke-linejoin=\"round\"")
            .arg(color);

    const QString svg = QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\" %1>%2</svg>")
                            .arg(paint, QString::fromLatin1(def.body));

    QSvgRenderer renderer(svg.toUtf8());
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    renderer.render(&painter);
    painter.end();

    QIcon result(pixmap);
    result.addPixmap(pixmap, QIcon::Disabled);
    cache.insert(key, result);
    return result;
}

} // namespace Icons
