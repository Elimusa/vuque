#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightXina()
{
    return parseTheme(Mode::Light, QStringLiteral("light-xina"), QStringLiteral("锡纳"), R"VARS(
        --bg:#f6f2ed;
        --text:#28211c;--text-bright:#140f0b;--text-2:#4d4136;--muted:#75655a;--muted-2:##796c60;
        --line:rgba(138,90,43,.14);--line-soft:rgba(138,90,43,.08);--line-strong:rgba(138,90,43,.19);
        --hover:rgba(138,90,43,.09);
        --control:rgba(138,90,43,.05);--chip-bg:rgba(138,90,43,.055);--ghost-bg:rgba(138,90,43,.05);
        --page-bg:rgba(138,90,43,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(138,90,43,.063);--tag-border:rgba(138,90,43,.11);
        --row-border:rgba(138,90,43,.08);
        --shell-grad-a:rgba(255,255,253,.92);--shell-grad-b:rgba(251,247,241,.88);
        --sidebar-grad-a:rgba(138,90,43,.03);--sidebar-grad-b:rgba(138,90,43,.008);
        --player-grad-a:rgba(138,90,43,.04);--player-grad-b:rgba(138,90,43,.012);
        --header-bg:rgba(252,248,243,.97);
        --detail-grad-a:rgba(255,255,253,.95);--detail-grad-b:rgba(249,244,238,.96);
        --lyrics-bg:rgba(50,32,14,.055);--modal-bg:rgba(50,38,24,.45);
        --panel-solid:#fffefb;--modal-panel-a:#fffefb;--modal-panel-b:#f1ebe4;
        --field-bg:rgba(138,90,43,.05);
        --scrollbar:rgba(138,90,43,.24);--slider-track:rgba(50,32,14,.15);
        --glow-b:rgba(138,90,43,.12);--glow-c:rgba(212,175,55,.1);
        --dot:rgba(138,90,43,.1);
        --accent:#8a5a2b;--accent-deep:#6a441f;--accent-end:#a8763e;--accent-hot:#523314;--accent-light:#a8763e;
        --accent-soft-text:#6a441f;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
