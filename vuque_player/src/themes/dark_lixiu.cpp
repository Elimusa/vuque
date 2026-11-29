#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkLixiu()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-lixiu"), QStringLiteral("利休"), R"VARS(
        --bg:#121016;
        --text:#ecebe9;--text-bright:#ffffff;--text-2:#cbc9d0;--muted:#96919e;--muted-2:##7f7b8a;
        --line:rgba(136,142,126,.10);--line-soft:rgba(136,142,126,.06);--line-strong:rgba(136,142,126,.17);
        --hover:rgba(136,142,126,.09);
        --control:rgba(136,142,126,.045);--chip-bg:rgba(136,142,126,.055);--ghost-bg:rgba(136,142,126,.045);
        --page-bg:rgba(136,142,126,.035);--table-bg:rgba(136,142,126,.022);
        --tag-bg:rgba(136,142,126,.055);--tag-border:rgba(136,142,126,.11);
        --row-border:rgba(136,142,126,.045);
        --shell-grad-a:rgba(28,24,34,.86);--shell-grad-b:rgba(17,14,22,.9);
        --sidebar-grad-a:rgba(136,142,126,.05);--sidebar-grad-b:rgba(136,142,126,.015);
        --player-grad-a:rgba(136,142,126,.045);--player-grad-b:rgba(136,142,126,.012);
        --header-bg:rgba(30,26,38,.97);
        --detail-grad-a:rgba(136,142,126,.05);--detail-grad-b:rgba(136,142,126,.015);
        --lyrics-bg:rgba(136,142,126,.02);--modal-bg:rgba(9,7,13,.7);
        --panel-solid:#1a1622;--modal-panel-a:#1a1622;--modal-panel-b:#100d16;
        --field-bg:rgba(136,142,126,.05);
        --scrollbar:rgba(136,142,126,.13);--slider-track:rgba(136,142,126,.12);
        --glow-b:rgba(136,142,126,.14);--glow-c:rgba(137,91,138,.16);
        --dot:rgba(136,142,126,.15);
        --accent:#888e7e;--accent-deep:#5c6253;--accent-end:#a8b09a;--accent-hot:#484d40;--accent-light:#b6bcaa;
        --accent-soft-text:#b6bcaa;--accent-on:##12160f;
    )VARS");
}

} // namespace Theme
