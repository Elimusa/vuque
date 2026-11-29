#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightPulan()
{
    return parseTheme(Mode::Light, QStringLiteral("light-pulan"), QStringLiteral("普蓝"), R"VARS(
        --bg:#f5f3ef;
        --text:#1f252b;--text-bright:#0e1319;--text-2:#3c4750;--muted:#5f6b74;--muted-2:##666f76;
        --line:rgba(0,49,83,.14);--line-soft:rgba(0,49,83,.08);--line-strong:rgba(0,49,83,.19);
        --hover:rgba(0,49,83,.09);
        --control:rgba(0,49,83,.05);--chip-bg:rgba(0,49,83,.055);--ghost-bg:rgba(0,49,83,.05);
        --page-bg:rgba(0,49,83,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(0,49,83,.063);--tag-border:rgba(0,49,83,.11);
        --row-border:rgba(0,49,83,.08);
        --shell-grad-a:rgba(255,255,255,.92);--shell-grad-b:rgba(250,251,252,.88);
        --sidebar-grad-a:rgba(0,49,83,.03);--sidebar-grad-b:rgba(0,49,83,.008);
        --player-grad-a:rgba(0,49,83,.04);--player-grad-b:rgba(0,49,83,.012);
        --header-bg:rgba(251,251,249,.97);
        --detail-grad-a:rgba(255,255,255,.95);--detail-grad-b:rgba(246,248,250,.96);
        --lyrics-bg:rgba(10,30,50,.055);--modal-bg:rgba(24,38,52,.45);
        --panel-solid:#fefdfb;--modal-panel-a:#fefdfb;--modal-panel-b:#edeff1;
        --field-bg:rgba(0,49,83,.05);
        --scrollbar:rgba(0,49,83,.24);--slider-track:rgba(10,30,50,.15);
        --glow-b:rgba(0,49,83,.12);--glow-c:rgba(49,140,231,.1);
        --dot:rgba(0,49,83,.1);
        --accent:#003153;--accent-deep:#001a2e;--accent-end:#1d5a8c;--accent-hot:#00121f;--accent-light:#2a6a99;
        --accent-soft-text:#001a2e;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
