#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightSonglv()
{
    return parseTheme(Mode::Light, QStringLiteral("light-songlv"), QStringLiteral("松绿"), R"VARS(
        --bg:#e8e6e1;
        --text:#212824;--text-bright:#101511;--text-2:#3f4a43;--muted:##5e6961;--muted-2:##5f6862;
        --line:rgba(30,50,42,.15);--line-soft:rgba(30,50,42,.09);--line-strong:rgba(30,50,42,.2);
        --hover:rgba(30,50,42,.09);
        --control:rgba(30,50,42,.05);--chip-bg:rgba(30,50,42,.055);--ghost-bg:rgba(30,50,42,.05);
        --page-bg:rgba(30,50,42,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(30,50,42,.063);--tag-border:rgba(30,50,42,.11);
        --row-border:rgba(30,50,42,.08);
        --shell-grad-a:rgba(255,255,255,.9);--shell-grad-b:rgba(246,247,245,.86);
        --sidebar-grad-a:rgba(30,50,42,.03);--sidebar-grad-b:rgba(30,50,42,.008);
        --player-grad-a:rgba(30,50,42,.04);--player-grad-b:rgba(30,50,42,.012);
        --header-bg:rgba(246,247,245,.97);
        --detail-grad-a:rgba(255,255,255,.94);--detail-grad-b:rgba(245,246,243,.95);
        --lyrics-bg:rgba(20,40,30,.055);--modal-bg:rgba(40,52,46,.45);
        --panel-solid:#fdfdfc;--modal-panel-a:#fdfdfc;--modal-panel-b:#eff0ec;
        --field-bg:rgba(30,50,42,.05);
        --scrollbar:rgba(30,50,42,.24);--slider-track:rgba(20,40,30,.15);
        --glow-b:rgba(46,92,70,.12);--glow-c:rgba(74,144,194,.1);
        --dot:rgba(30,50,42,.1);
        --accent:#2e5c46;--accent-deep:#1c3a2b;--accent-end:#3f7d5e;--accent-hot:#1c3a2b;--accent-light:#3f7d5e;
        --accent-soft-text:#1c3a2b;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
