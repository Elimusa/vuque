#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkFuzi()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-fuzi"), QStringLiteral("撫子"), R"VARS(
        --bg:#1e1211;
        --text:#f1e9e9;--text-bright:#fffaf8;--text-2:#dbc8c9;--muted:#a58e91;--muted-2:##8e7c7f;
        --line:rgba(220,123,138,.11);--line-soft:rgba(220,123,138,.07);--line-strong:rgba(220,123,138,.18);
        --hover:rgba(220,123,138,.10);
        --control:rgba(220,123,138,.05);--chip-bg:rgba(220,123,138,.06);--ghost-bg:rgba(220,123,138,.05);
        --page-bg:rgba(220,123,138,.04);--table-bg:rgba(220,123,138,.03);
        --tag-bg:rgba(220,123,138,.06);--tag-border:rgba(220,123,138,.12);
        --row-border:rgba(220,123,138,.05);
        --shell-grad-a:rgba(42,24,26,.86);--shell-grad-b:rgba(26,15,16,.9);
        --sidebar-grad-a:rgba(220,123,138,.05);--sidebar-grad-b:rgba(220,123,138,.015);
        --player-grad-a:rgba(220,123,138,.045);--player-grad-b:rgba(220,123,138,.012);
        --header-bg:rgba(47,27,29,.97);
        --detail-grad-a:rgba(220,123,138,.05);--detail-grad-b:rgba(220,123,138,.015);
        --lyrics-bg:rgba(220,123,138,.03);--modal-bg:rgba(17,9,10,.7);
        --panel-solid:#261517;--modal-panel-a:#261517;--modal-panel-b:#180d0f;
        --field-bg:rgba(220,123,138,.05);
        --scrollbar:rgba(220,123,138,.14);--slider-track:rgba(220,123,138,.13);
        --glow-b:rgba(220,123,138,.16);--glow-c:rgba(67,47,47,.35);
        --dot:rgba(220,123,138,.15);
        --accent:#dc7b8a;--accent-deep:#a04a5e;--accent-end:#eb9fae;--accent-hot:#7c3848;--accent-light:#f2b7c4;
        --accent-soft-text:#f2b7c4;--accent-on:#2b1218;
    )VARS");
}

} // namespace Theme
