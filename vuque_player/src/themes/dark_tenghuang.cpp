#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkTenghuang()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-tenghuang"), QStringLiteral("藤黄"), R"VARS(
        --bg:#1c0d0c;
        --text:#f2ede4;--text-bright:#fffaf0;--text-2:#dccfc2;--muted:#a8958a;--muted-2:##8b7a6a;
        --line:rgba(255,209,17,.10);--line-soft:rgba(255,209,17,.07);--line-strong:rgba(255,209,17,.17);
        --hover:rgba(255,209,17,.09);
        --control:rgba(255,209,17,.05);--chip-bg:rgba(255,209,17,.06);--ghost-bg:rgba(255,209,17,.05);
        --page-bg:rgba(255,209,17,.04);--table-bg:rgba(255,209,17,.03);
        --tag-bg:rgba(255,209,17,.06);--tag-border:rgba(255,209,17,.12);
        --row-border:rgba(255,209,17,.05);
        --shell-grad-a:rgba(40,20,18,.86);--shell-grad-b:rgba(24,12,11,.9);
        --sidebar-grad-a:rgba(255,209,17,.05);--sidebar-grad-b:rgba(255,209,17,.015);
        --player-grad-a:rgba(255,209,17,.045);--player-grad-b:rgba(255,209,17,.012);
        --header-bg:rgba(45,22,20,.97);
        --detail-grad-a:rgba(255,209,17,.05);--detail-grad-b:rgba(255,209,17,.015);
        --lyrics-bg:rgba(255,209,17,.03);--modal-bg:rgba(16,7,7,.7);
        --panel-solid:#241110;--modal-panel-a:#241110;--modal-panel-b:#170b0a;
        --field-bg:rgba(255,209,17,.05);
        --scrollbar:rgba(255,209,17,.13);--slider-track:rgba(255,209,17,.12);
        --glow-b:rgba(255,209,17,.16);--glow-c:rgba(195,39,43,.16);
        --dot:rgba(255,209,17,.15);
        --accent:#ffd111;--accent-deep:#8a7a10;--accent-end:#ffe45c;--accent-hot:#6e610c;--accent-light:#ffe98a;
        --accent-soft-text:#ffe98a;--accent-on:#241c05;
    )VARS");
}

} // namespace Theme
