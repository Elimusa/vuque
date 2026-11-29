#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightZhuanhong()
{
    return parseTheme(Mode::Light, QStringLiteral("light-zhuanhong"), QStringLiteral("砖红"), R"VARS(
        --bg:#f1e6cc;
        --text:#2b2118;--text-bright:#171008;--text-2:#51402c;--muted:##77644d;--muted-2:##736451;
        --line:rgba(158,59,46,.15);--line-soft:rgba(158,59,46,.09);--line-strong:rgba(158,59,46,.2);
        --hover:rgba(158,59,46,.1);
        --control:rgba(158,59,46,.06);--chip-bg:rgba(158,59,46,.065);--ghost-bg:rgba(158,59,46,.06);
        --page-bg:rgba(158,59,46,.05);--table-bg:rgba(255,255,255,.3);
        --tag-bg:rgba(158,59,46,.07);--tag-border:rgba(158,59,46,.13);
        --row-border:rgba(158,59,46,.09);
        --shell-grad-a:rgba(255,254,250,.9);--shell-grad-b:rgba(249,241,224,.85);
        --sidebar-grad-a:rgba(158,59,46,.04);--sidebar-grad-b:rgba(158,59,46,.01);
        --player-grad-a:rgba(158,59,46,.05);--player-grad-b:rgba(158,59,46,.015);
        --header-bg:rgba(251,244,230,.97);
        --detail-grad-a:rgba(255,254,250,.94);--detail-grad-b:rgba(247,238,219,.95);
        --lyrics-bg:rgba(60,20,12,.06);--modal-bg:rgba(60,34,24,.5);
        --panel-solid:#fffdf7;--modal-panel-a:#fffdf7;--modal-panel-b:#f0e5cb;
        --field-bg:rgba(158,59,46,.06);
        --scrollbar:rgba(158,59,46,.28);--slider-track:rgba(60,30,18,.18);
        --glow-b:rgba(158,59,46,.12);--glow-c:rgba(74,144,194,.1);
        --dot:rgba(158,59,46,.12);
        --accent:#9e3b2e;--accent-deep:#7c2c21;--accent-end:#c05a44;--accent-hot:#611f16;--accent-light:#c05a44;
        --accent-soft-text:#7c2c21;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
