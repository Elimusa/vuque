#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkTianlan()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-tianlan"), QStringLiteral("天蓝"), R"VARS(
        --bg:#210f08;
        --text:#eef0f3;--text-bright:#ffffff;--text-2:#cccfd8;--muted:#99a0ad;--muted-2:#78808e;
        --line:rgba(74,144,194,.11);--line-soft:rgba(74,144,194,.07);--line-strong:rgba(74,144,194,.18);
        --hover:rgba(74,144,194,.10);
        --control:rgba(74,144,194,.05);--chip-bg:rgba(74,144,194,.06);--ghost-bg:rgba(74,144,194,.05);
        --page-bg:rgba(74,144,194,.04);--table-bg:rgba(74,144,194,.03);
        --tag-bg:rgba(74,144,194,.06);--tag-border:rgba(74,144,194,.12);
        --row-border:rgba(74,144,194,.05);
        --shell-grad-a:rgba(46,24,14,.86);--shell-grad-b:rgba(29,14,9,.9);
        --sidebar-grad-a:rgba(74,144,194,.05);--sidebar-grad-b:rgba(74,144,194,.015);
        --player-grad-a:rgba(74,144,194,.045);--player-grad-b:rgba(74,144,194,.012);
        --header-bg:rgba(51,26,16,.97);
        --detail-grad-a:rgba(74,144,194,.05);--detail-grad-b:rgba(74,144,194,.015);
        --lyrics-bg:rgba(74,144,194,.03);--modal-bg:rgba(15,7,5,.7);
        --panel-solid:#2a1510;--modal-panel-a:#2a1510;--modal-panel-b:#1a0d08;
        --field-bg:rgba(74,144,194,.05);
        --scrollbar:rgba(74,144,194,.14);--slider-track:rgba(74,144,194,.13);
        --glow-b:rgba(74,144,194,.16);--glow-c:rgba(158,59,46,.16);
        --dot:rgba(74,144,194,.15);
        --accent:#4a90c2;--accent-deep:#2a6a99;--accent-end:#7fb6e0;--accent-hot:#1f527a;--accent-light:#a9cdea;
        --accent-soft-text:#a9cdea;--accent-on:##0a1620;
    )VARS");
}

} // namespace Theme
