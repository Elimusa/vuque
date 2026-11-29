#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkTianqing()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-tianqing"), QStringLiteral("天青"), R"VARS(
        --bg:#07130c;
        --text:#edf2ee;--text-bright:#ffffff;--text-2:#c7d4c9;--muted:#8ea094;--muted-2:#6e8175;
        --line:rgba(164,201,204,.11);--line-soft:rgba(164,201,204,.07);--line-strong:rgba(164,201,204,.18);
        --hover:rgba(164,201,204,.10);
        --control:rgba(164,201,204,.05);--chip-bg:rgba(164,201,204,.06);--ghost-bg:rgba(164,201,204,.05);
        --page-bg:rgba(164,201,204,.04);--table-bg:rgba(164,201,204,.03);
        --tag-bg:rgba(164,201,204,.06);--tag-border:rgba(164,201,204,.12);
        --row-border:rgba(164,201,204,.05);
        --shell-grad-a:rgba(14,26,19,.86);--shell-grad-b:rgba(7,14,10,.9);
        --sidebar-grad-a:rgba(164,201,204,.05);--sidebar-grad-b:rgba(164,201,204,.015);
        --player-grad-a:rgba(164,201,204,.045);--player-grad-b:rgba(164,201,204,.012);
        --header-bg:rgba(15,28,20,.97);
        --detail-grad-a:rgba(164,201,204,.05);--detail-grad-b:rgba(164,201,204,.015);
        --lyrics-bg:rgba(164,201,204,.03);--modal-bg:rgba(4,10,7,.7);
        --panel-solid:#101d14;--modal-panel-a:#101d14;--modal-panel-b:#0a130d;
        --field-bg:rgba(164,201,204,.05);
        --scrollbar:rgba(164,201,204,.14);--slider-track:rgba(164,201,204,.13);
        --glow-b:rgba(164,201,204,.14);--glow-c:rgba(79,144,194,.1);
        --dot:rgba(164,201,204,.16);
        --accent:#a4c9cc;--accent-deep:#5f93a8;--accent-end:#cfe9ec;--accent-hot:#44758a;--accent-light:#cfe4e6;
        --accent-soft-text:#cfe4e6;--accent-on:#0f2018;
    )VARS");
}

} // namespace Theme
