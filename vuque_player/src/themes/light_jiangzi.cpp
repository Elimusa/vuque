#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightJiangzi()
{
    return parseTheme(Mode::Light, QStringLiteral("light-jiangzi"), QStringLiteral("绛紫"), R"VARS(
        --bg:#f0e2b6;
        --text:#2b2226;--text-bright:#170f13;--text-2:#503f48;--muted:##735e68;--muted-2:##6f5f67;
        --line:rgba(107,44,74,.16);--line-soft:rgba(107,44,74,.10);--line-strong:rgba(107,44,74,.21);
        --hover:rgba(107,44,74,.10);
        --control:rgba(107,44,74,.06);--chip-bg:rgba(107,44,74,.065);--ghost-bg:rgba(107,44,74,.06);
        --page-bg:rgba(107,44,74,.05);--table-bg:rgba(255,255,255,.35);
        --tag-bg:rgba(107,44,74,.07);--tag-border:rgba(107,44,74,.13);
        --row-border:rgba(107,44,74,.09);
        --shell-grad-a:rgba(255,255,252,.9);--shell-grad-b:rgba(252,247,240,.85);
        --sidebar-grad-a:rgba(107,44,74,.04);--sidebar-grad-b:rgba(107,44,74,.01);
        --player-grad-a:rgba(107,44,74,.05);--player-grad-b:rgba(107,44,74,.015);
        --header-bg:rgba(252,248,240,.97);
        --detail-grad-a:rgba(255,255,252,.94);--detail-grad-b:rgba(250,244,234,.95);
        --lyrics-bg:rgba(60,20,40,.06);--modal-bg:rgba(60,34,44,.5);
        --panel-solid:#fffcf5;--modal-panel-a:#fffcf5;--modal-panel-b:#f4ecd8;
        --field-bg:rgba(107,44,74,.06);
        --scrollbar:rgba(107,44,74,.28);--slider-track:rgba(60,30,45,.18);
        --glow-b:rgba(107,44,74,.12);--glow-c:rgba(212,175,55,.16);
        --dot:rgba(107,44,74,.12);
        --accent:#6b2c4a;--accent-deep:#451c30;--accent-end:#8f4464;--accent-hot:#451c30;--accent-light:#8f4464;
        --accent-soft-text:#451c30;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
