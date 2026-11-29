#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightGuanlv()
{
    return parseTheme(Mode::Light, QStringLiteral("light-guanlv"), QStringLiteral("官绿"), R"VARS(
        --bg:#f5f2e8;
        --text:#24291f;--text-bright:#12160e;--text-2:#454d3c;--muted:##686f5e;--muted-2:##6a6f61;
        --line:rgba(42,80,50,.14);--line-soft:rgba(42,80,50,.08);--line-strong:rgba(42,80,50,.19);
        --hover:rgba(42,80,50,.09);
        --control:rgba(42,80,50,.05);--chip-bg:rgba(42,80,50,.055);--ghost-bg:rgba(42,80,50,.05);
        --page-bg:rgba(42,80,50,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(42,80,50,.063);--tag-border:rgba(42,80,50,.11);
        --row-border:rgba(42,80,50,.08);
        --shell-grad-a:rgba(255,255,253,.92);--shell-grad-b:rgba(251,250,244,.88);
        --sidebar-grad-a:rgba(42,80,50,.03);--sidebar-grad-b:rgba(42,80,50,.008);
        --player-grad-a:rgba(42,80,50,.04);--player-grad-b:rgba(42,80,50,.012);
        --header-bg:rgba(250,249,243,.97);
        --detail-grad-a:rgba(255,255,253,.95);--detail-grad-b:rgba(249,248,240,.96);
        --lyrics-bg:rgba(30,50,30,.055);--modal-bg:rgba(40,52,42,.45);
        --panel-solid:#fefdf8;--modal-panel-a:#fefdf8;--modal-panel-b:#f0efe4;
        --field-bg:rgba(42,80,50,.05);
        --scrollbar:rgba(42,80,50,.24);--slider-track:rgba(30,50,30,.15);
        --glow-b:rgba(42,110,63,.12);--glow-c:rgba(167,180,120,.14);
        --dot:rgba(42,80,50,.1);
        --accent:#2a6e3f;--accent-deep:#1a4a29;--accent-end:#3f8f57;--accent-hot:#1a4a29;--accent-light:#3f8f57;
        --accent-soft-text:#1a4a29;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
