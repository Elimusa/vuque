#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkFalan()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-falan"), QStringLiteral("法兰"), R"VARS(
        --bg:#040a14;
        --text:#edf1f6;--text-bright:#ffffff;--text-2:#c6d2e2;--muted:#8d9ab0;--muted-2:#6d7a90;
        --line:rgba(49,140,231,.11);--line-soft:rgba(49,140,231,.07);--line-strong:rgba(49,140,231,.18);
        --hover:rgba(49,140,231,.10);
        --control:rgba(49,140,231,.05);--chip-bg:rgba(49,140,231,.06);--ghost-bg:rgba(49,140,231,.05);
        --page-bg:rgba(49,140,231,.04);--table-bg:rgba(49,140,231,.03);
        --tag-bg:rgba(49,140,231,.06);--tag-border:rgba(49,140,231,.12);
        --row-border:rgba(49,140,231,.05);
        --shell-grad-a:rgba(14,24,40,.86);--shell-grad-b:rgba(7,13,23,.9);
        --sidebar-grad-a:rgba(49,140,231,.05);--sidebar-grad-b:rgba(49,140,231,.015);
        --player-grad-a:rgba(49,140,231,.045);--player-grad-b:rgba(49,140,231,.012);
        --header-bg:rgba(15,26,42,.97);
        --detail-grad-a:rgba(49,140,231,.05);--detail-grad-b:rgba(49,140,231,.015);
        --lyrics-bg:rgba(49,140,231,.03);--modal-bg:rgba(3,7,13,.7);
        --panel-solid:#101a28;--modal-panel-a:#101a28;--modal-panel-b:#0a111c;
        --field-bg:rgba(49,140,231,.05);
        --scrollbar:rgba(49,140,231,.14);--slider-track:rgba(49,140,231,.13);
        --glow-b:rgba(49,140,231,.16);--glow-c:rgba(212,175,55,.1);
        --dot:rgba(49,140,231,.16);
        --accent:#318ce7;--accent-deep:#1d5eb0;--accent-end:#6db1f2;--accent-hot:#154a8c;--accent-light:#9cc8f5;
        --accent-soft-text:#9cc8f5;--accent-on:##061426;
    )VARS");
}

} // namespace Theme
