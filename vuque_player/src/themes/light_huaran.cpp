#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightHuaran()
{
    return parseTheme(Mode::Light, QStringLiteral("light-huaran"), QStringLiteral("花染"), R"VARS(
        --bg:#fef4f4;
        --text:#2b1a20;--text-bright:#170b0f;--text-2:#52333c;--muted:#7c5b64;--muted-2:##836971;
        --line:rgba(160,20,45,.14);--line-soft:rgba(160,20,45,.08);--line-strong:rgba(160,20,45,.19);
        --hover:rgba(160,20,45,.09);
        --control:rgba(160,20,45,.05);--chip-bg:rgba(160,20,45,.055);--ghost-bg:rgba(160,20,45,.05);
        --page-bg:rgba(160,20,45,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(160,20,45,.063);--tag-border:rgba(160,20,45,.11);
        --row-border:rgba(160,20,45,.08);
        --shell-grad-a:rgba(255,255,255,.92);--shell-grad-b:rgba(253,246,248,.88);
        --sidebar-grad-a:rgba(160,20,45,.03);--sidebar-grad-b:rgba(160,20,45,.008);
        --player-grad-a:rgba(160,20,45,.04);--player-grad-b:rgba(160,20,45,.012);
        --header-bg:rgba(253,244,246,.97);
        --detail-grad-a:rgba(255,255,255,.95);--detail-grad-b:rgba(251,244,246,.96);
        --lyrics-bg:rgba(60,20,40,.055);--modal-bg:rgba(60,24,44,.45);
        --panel-solid:#fffbfb;--modal-panel-a:#fffbfb;--modal-panel-b:#f8ecee;
        --field-bg:rgba(160,20,45,.05);
        --scrollbar:rgba(160,20,45,.24);--slider-track:rgba(60,20,40,.15);
        --glow-b:rgba(215,0,58,.1);--glow-c:rgba(248,181,0,.1);
        --dot:rgba(160,20,45,.1);
        --accent:#d7003a;--accent-deep:#a3002d;--accent-end:#e35c7a;--accent-hot:#8f0025;--accent-light:#d93658;
        --accent-soft-text:#a3002d;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
