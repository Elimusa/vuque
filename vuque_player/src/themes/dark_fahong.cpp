#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkFahong()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-fahong"), QStringLiteral("法红"), R"VARS(
        --bg:#0c0f16;
        --text:#eeeef2;--text-bright:#ffffff;--text-2:#c9cbd6;--muted:#9094a3;--muted-2:##787b8a;
        --line:rgba(227,38,54,.11);--line-soft:rgba(227,38,54,.07);--line-strong:rgba(227,38,54,.18);
        --hover:rgba(227,38,54,.10);
        --control:rgba(227,38,54,.05);--chip-bg:rgba(227,38,54,.06);--ghost-bg:rgba(227,38,54,.05);
        --page-bg:rgba(227,38,54,.04);--table-bg:rgba(227,38,54,.03);
        --tag-bg:rgba(227,38,54,.06);--tag-border:rgba(227,38,54,.12);
        --row-border:rgba(227,38,54,.05);
        --shell-grad-a:rgba(26,26,34,.86);--shell-grad-b:rgba(15,16,22,.9);
        --sidebar-grad-a:rgba(227,38,54,.05);--sidebar-grad-b:rgba(227,38,54,.015);
        --player-grad-a:rgba(227,38,54,.045);--player-grad-b:rgba(227,38,54,.012);
        --header-bg:rgba(28,28,36,.97);
        --detail-grad-a:rgba(227,38,54,.05);--detail-grad-b:rgba(227,38,54,.015);
        --lyrics-bg:rgba(227,38,54,.03);--modal-bg:rgba(8,9,14,.7);
        --panel-solid:#171923;--modal-panel-a:#171923;--modal-panel-b:#0f1018;
        --field-bg:rgba(227,38,54,.05);
        --scrollbar:rgba(227,38,54,.14);--slider-track:rgba(227,38,54,.13);
        --glow-b:rgba(227,38,54,.16);--glow-c:rgba(49,140,231,.12);
        --dot:rgba(227,38,54,.15);
        --accent:#e32636;--accent-deep:#b01b28;--accent-end:#ee6a6a;--accent-hot:#8f141f;--accent-light:#ef8080;
        --accent-soft-text:#ef8080;--accent-on:##000000;
    )VARS");
}

} // namespace Theme
