#include "ThemeSpec.h"

namespace Theme {

ThemeSpec darkAnjin()
{
    return parseTheme(Mode::Dark, QStringLiteral("dark-anjin"), QStringLiteral("暗金"), R"VARS(
        --bg:#14100b;
        --text:#f0ebdf;--text-bright:#fffaf0;--text-2:#d7ccb6;--muted:#a2957d;--muted-2:##877c69;
        --line:rgba(184,145,47,.11);--line-soft:rgba(184,145,47,.07);--line-strong:rgba(184,145,47,.18);
        --hover:rgba(184,145,47,.10);
        --control:rgba(184,145,47,.05);--chip-bg:rgba(184,145,47,.06);--ghost-bg:rgba(184,145,47,.05);
        --page-bg:rgba(184,145,47,.04);--table-bg:rgba(184,145,47,.03);
        --tag-bg:rgba(184,145,47,.06);--tag-border:rgba(184,145,47,.12);
        --row-border:rgba(184,145,47,.05);
        --shell-grad-a:rgba(34,27,17,.86);--shell-grad-b:rgba(20,16,11,.9);
        --sidebar-grad-a:rgba(184,145,47,.05);--sidebar-grad-b:rgba(184,145,47,.015);
        --player-grad-a:rgba(184,145,47,.045);--player-grad-b:rgba(184,145,47,.012);
        --header-bg:rgba(38,30,19,.97);
        --detail-grad-a:rgba(184,145,47,.05);--detail-grad-b:rgba(184,145,47,.015);
        --lyrics-bg:rgba(184,145,47,.03);--modal-bg:rgba(11,9,6,.7);
        --panel-solid:#1f180f;--modal-panel-a:#1f180f;--modal-panel-b:#130f09;
        --field-bg:rgba(184,145,47,.05);
        --scrollbar:rgba(184,145,47,.14);--slider-track:rgba(184,145,47,.13);
        --glow-b:rgba(184,145,47,.16);--glow-c:rgba(158,59,46,.12);
        --dot:rgba(184,145,47,.15);
        --accent:#b8912f;--accent-deep:#8a681c;--accent-end:#d9b04a;--accent-hot:#6e5314;--accent-light:#e0c068;
        --accent-soft-text:#e0c068;--accent-on:##1a1305;
    )VARS");
}

} // namespace Theme
