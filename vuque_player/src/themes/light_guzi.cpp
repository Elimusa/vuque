#include "ThemeSpec.h"

namespace Theme {

ThemeSpec lightGuzi()
{
    return parseTheme(Mode::Light, QStringLiteral("light-guzi"), QStringLiteral("古紫"), R"VARS(
        --bg:#f8f2f6;
        --text:#271f2a;--text-bright:#140e18;--text-2:#4a3f52;--muted:#6f6178;--muted-2:##756a7c;
        --line:rgba(137,91,138,.14);--line-soft:rgba(137,91,138,.08);--line-strong:rgba(137,91,138,.19);
        --hover:rgba(137,91,138,.09);
        --control:rgba(137,91,138,.05);--chip-bg:rgba(137,91,138,.055);--ghost-bg:rgba(137,91,138,.05);
        --page-bg:rgba(137,91,138,.043);--table-bg:rgba(255,255,255,.4);
        --tag-bg:rgba(137,91,138,.063);--tag-border:rgba(137,91,138,.11);
        --row-border:rgba(137,91,138,.08);
        --shell-grad-a:rgba(255,255,255,.92);--shell-grad-b:rgba(251,247,252,.88);
        --sidebar-grad-a:rgba(137,91,138,.03);--sidebar-grad-b:rgba(137,91,138,.008);
        --player-grad-a:rgba(137,91,138,.04);--player-grad-b:rgba(137,91,138,.012);
        --header-bg:rgba(251,247,252,.97);
        --detail-grad-a:rgba(255,255,255,.95);--detail-grad-b:rgba(249,244,250,.96);
        --lyrics-bg:rgba(50,30,60,.055);--modal-bg:rgba(50,34,58,.45);
        --panel-solid:#fdfbfe;--modal-panel-a:#fdfbfe;--modal-panel-b:#f1ebf4;
        --field-bg:rgba(137,91,138,.05);
        --scrollbar:rgba(137,91,138,.24);--slider-track:rgba(50,30,60,.15);
        --glow-b:rgba(137,91,138,.12);--glow-c:rgba(248,181,0,.08);
        --dot:rgba(137,91,138,.1);
        --accent:#895b8a;--accent-deep:#6a4470;--accent-end:#a678a8;--accent-hot:#55375c;--accent-light:#a678a8;
        --accent-soft-text:#6a4470;--accent-on:#ffffff;
    )VARS");
}

} // namespace Theme
