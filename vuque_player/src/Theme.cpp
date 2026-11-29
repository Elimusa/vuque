#include "Theme.h"

#include <QHash>

#include <algorithm>

namespace {

QString hex(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

QString rgba(const QColor &c, int alpha)
{
    return QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(c.red())
        .arg(c.green())
        .arg(c.blue())
        .arg(QString::number(alpha / 255.0, 'f', 3));
}

} // namespace

namespace Theme {

QColor withAlpha(const QColor &color, int alpha)
{
    QColor copy = color;
    copy.setAlpha(alpha);
    return copy;
}

namespace {

const QList<AccentSpec> kAccents = {
    { "purple", "紫罗兰", QColor(QStringLiteral("#7c5cff")), QColor(QStringLiteral("#4a3ee0")), QColor(QStringLiteral("#25d4e6")), QColor(QStringLiteral("#1f9fbd")), QColor(QStringLiteral("#b9a9ff")) },
    { "cyan", "潮汐青", QColor(QStringLiteral("#25d4e6")), QColor(QStringLiteral("#1f9fbd")), QColor(QStringLiteral("#4fc3ff")), QColor(QStringLiteral("#1f9fbd")), QColor(QStringLiteral("#a8ecf4")) },
    { "pink", "樱花粉", QColor(QStringLiteral("#ff68a6")), QColor(QStringLiteral("#e0448f")), QColor(QStringLiteral("#ff9f6b")), QColor(QStringLiteral("#e0448f")), QColor(QStringLiteral("#ffb3d1")) },
    { "green", "薄荷绿", QColor(QStringLiteral("#34d399")), QColor(QStringLiteral("#0ea471")), QColor(QStringLiteral("#7ce6c9")), QColor(QStringLiteral("#0ea471")), QColor(QStringLiteral("#a7f3d0")) },
    { "orange", "落日橙", QColor(QStringLiteral("#ff9f43")), QColor(QStringLiteral("#e07b1f")), QColor(QStringLiteral("#ffd166")), QColor(QStringLiteral("#e07b1f")), QColor(QStringLiteral("#ffd0a1")) },
    { "blue", "深海蓝", QColor(QStringLiteral("#4f8cff")), QColor(QStringLiteral("#2f5fe0")), QColor(QStringLiteral("#34d3e0")), QColor(QStringLiteral("#2f5fe0")), QColor(QStringLiteral("#a9c4ff")) },
};

const AccentSpec &accentById(const QString &id)
{
    for (const AccentSpec &spec : kAccents) {
        if (id == QLatin1String(spec.id)) {
            return spec;
        }
    }
    return kAccents.first();
}

Palette buildDark(const AccentSpec &a)
{
    Palette p;
    p.bgBase = QColor(QStringLiteral("#06060a"));
    p.glowA = withAlpha(a.base, 76);
    p.glowB = QColor(37, 212, 230, 46);
    p.glowC = QColor(255, 104, 166, 30);
    p.dot = QColor(255, 255, 255, 18);

    p.textPrimary = QColor(QStringLiteral("#eef0f7"));
    p.textBright = QColor(QStringLiteral("#ffffff"));
    p.textSoft = QColor(QStringLiteral("#c7cad8"));
    p.textMuted = QColor(QStringLiteral("#8b90a6"));
    p.textFaint = QColor(QStringLiteral("#6b7089"));

    p.accentBase = a.base;
    p.accentDeep = a.deep;
    p.accentEnd = a.end;
    p.accentHot = a.hot;
    p.accentLight = a.light;
    p.accentHover = a.base.lighter(112);
    p.accentDeepHover = a.deep.lighter(112);
    p.accentHotHover = a.hot.lighter(112);
    p.accentTagText = a.light.lighter(115);

    p.shellGradA = QColor(18, 18, 26, 219);
    p.shellGradB = QColor(10, 10, 16, 230);
    p.line = QColor(255, 255, 255, 23);
    p.lineSoft = QColor(255, 255, 255, 15);
    p.lineStrong = QColor(255, 255, 255, 41);
    p.rowBorder = QColor(255, 255, 255, 11);
    p.hover = QColor(255, 255, 255, 23);
    p.control = QColor(255, 255, 255, 10);
    p.chipBg = QColor(255, 255, 255, 13);
    p.ghostBg = QColor(255, 255, 255, 12);
    p.pageBg = QColor(255, 255, 255, 9);
    p.tableBg = QColor(255, 255, 255, 6);
    p.tagBg = QColor(255, 255, 255, 15);
    p.tagBorder = QColor(255, 255, 255, 26);
    p.playerGradA = QColor(255, 255, 255, 11);
    p.playerGradB = QColor(255, 255, 255, 3);
    p.sidebarGradA = QColor(255, 255, 255, 13);
    p.sidebarGradB = QColor(255, 255, 255, 4);
    p.headerBg = QColor(21, 21, 29, 247);
    p.detailGradA = QColor(255, 255, 255, 13);
    p.detailGradB = QColor(255, 255, 255, 4);
    p.lyricsBg = QColor(255, 255, 255, 5);
    p.modalBg = QColor(4, 4, 8, 179);
    p.panelSolid = QColor(QStringLiteral("#14141d"));
    p.modalPanelA = QColor(QStringLiteral("#14141d"));
    p.modalPanelB = QColor(QStringLiteral("#0d0d14"));
    p.toastBg = QColor(24, 24, 34, 240);
    p.toastBorder = QColor(255, 255, 255, 31);
    p.scrollbar = QColor(255, 255, 255, 31);
    p.sliderTrack = QColor(255, 255, 255, 31);
    p.iconDefault = QColor(QStringLiteral("#c7cad8"));
    return p;
}

Palette buildLight(const AccentSpec &a)
{
    Palette p;
    p.bgBase = QColor(QStringLiteral("#e9ebf3"));
    p.glowA = withAlpha(a.base, 40);
    p.glowB = QColor(37, 212, 230, 26);
    p.glowC = QColor(255, 104, 166, 20);
    p.dot = QColor(20, 24, 40, 26);

    p.textPrimary = QColor(QStringLiteral("#22242f"));
    p.textBright = QColor(QStringLiteral("#0c0d13"));
    p.textSoft = QColor(QStringLiteral("#43465a"));
    p.textMuted = QColor(QStringLiteral("#5d6275"));
    p.textFaint = QColor(QStringLiteral("#7d8296"));

    p.accentBase = a.base;
    p.accentDeep = a.deep;
    p.accentEnd = a.end;
    p.accentHot = a.hot;
    p.accentLight = a.light;
    p.accentHover = a.base.lighter(112);
    p.accentDeepHover = a.deep.lighter(112);
    p.accentHotHover = a.hot.lighter(112);
    p.accentTagText = a.deep;

    p.shellGradA = QColor(255, 255, 255, 235);
    p.shellGradB = QColor(250, 251, 255, 224);
    p.line = QColor(22, 25, 40, 38);
    p.lineSoft = QColor(22, 25, 40, 24);
    p.lineStrong = QColor(22, 25, 40, 51);
    p.rowBorder = QColor(22, 25, 40, 20);
    p.hover = QColor(22, 25, 40, 22);
    p.control = QColor(22, 25, 40, 12);
    p.chipBg = QColor(22, 25, 40, 14);
    p.ghostBg = QColor(22, 25, 40, 13);
    p.pageBg = QColor(22, 25, 40, 11);
    p.tableBg = QColor(255, 255, 255, 110);
    p.tagBg = QColor(22, 25, 40, 16);
    p.tagBorder = QColor(22, 25, 40, 28);
    p.playerGradA = QColor(20, 24, 40, 10);
    p.playerGradB = QColor(20, 24, 40, 3);
    p.sidebarGradA = QColor(20, 24, 40, 8);
    p.sidebarGradB = QColor(20, 24, 40, 2);
    p.headerBg = QColor(248, 249, 252, 247);
    p.detailGradA = QColor(255, 255, 255, 242);
    p.detailGradB = QColor(246, 248, 252, 245);
    p.lyricsBg = QColor(15, 18, 32, 14);
    p.modalBg = QColor(30, 33, 48, 115);
    p.panelSolid = QColor(QStringLiteral("#ffffff"));
    p.modalPanelA = QColor(QStringLiteral("#ffffff"));
    p.modalPanelB = QColor(QStringLiteral("#f2f3f8"));
    p.toastBg = QColor(24, 24, 34, 240);
    p.toastBorder = QColor(22, 25, 40, 40);
    p.scrollbar = QColor(22, 25, 40, 60);
    p.sliderTrack = QColor(16, 20, 36, 38);
    p.iconDefault = QColor(QStringLiteral("#43465a"));
    return p;
}

QString styleSheetTemplate()
{
    return QStringLiteral(R"(
        QLabel { color: @textPrimary; }
        #titleBar { background: @headerBg; border-bottom: 1px solid @lineSoft; }
        #windowTitle { font-size: 12px; color: @textSoft; }
        QToolButton#winBtn, QToolButton#closeBtn { width: 38px; height: 34px; border: 0; border-radius: 0; background: transparent; }
        QToolButton#winBtn:hover { background: @hover; }
        QToolButton#closeBtn:hover { background: #c42b1c; }
        QToolButton#winBtn::menu-indicator, QToolButton#closeBtn::menu-indicator { image: none; width: 0; }
        #shell { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 @shellA,stop:1 @shellB); border: 0; border-radius: 0; }
        #sidebar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 @sidebarA,stop:1 @sidebarB); border-right: 1px solid @lineSoft; }
        .brandName { font-size: 16px; font-weight: 600; }
        .brandSub { font-size: 10px; color: @textMuted; letter-spacing: 1px; }
        #sideTitle { font-size: 11px; color: @textFaint; letter-spacing: 1.4px; }
        #sideCount { font-family: Consolas; font-size: 11px; color: @textSoft; padding: 1px 7px; border-radius: 9px; border: 1px solid @line; background: @control; }
        #playlistList { background: transparent; border: 0; }
        #btnAdd { height: 36px; border-radius: 9px; color: #fff; font-weight: 500; background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accent,stop:1 @accentDeep); }
        #btnAdd:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accentHover,stop:1 @accentDeepHover); }
        #sideFoot { border-top: 1px solid @lineSoft; }
        #topbar, #contextBar { border-bottom: 1px solid @lineSoft; }
        #contextBar { background: @headerBg; }
        #contextCrumb { font-size: 12px; color: @textMuted; }
        #viewTitle { font-size: 15px; font-weight: 600; }
        #chip { font-size: 11px; color: @textSoft; padding: 2px 8px; border-radius: 8px; border: 1px solid @line; background: @chipBg; }
        #search { height: 34px; border-radius: 9px; border: 1px solid @line; background: @control; }
        #search QLineEdit { border: 0; background: transparent; font-size: 13px; color: @textPrimary; }
        #search QLineEdit::placeholder { color: @textFaint; }
        #btnGhost { height: 34px; padding: 0 14px; border-radius: 9px; color: @textSoft; border: 1px solid @line; background: @ghostBg; }
        #btnGhost:hover { background: @hover; color: @textBright; border: 1px solid @lineStrong; }
        #btnGhost:checked { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accent,stop:1 @accentDeep); color: #fff; border: 0; }
        #player { border-bottom: 1px solid @lineSoft; background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 @playerGradA,stop:1 @playerGradB); }
        #npTitle { font-size: 15px; font-weight: 600; }
        #live { font-size: 10px; color: @accentLight; padding: 2px 8px; border-radius: 9px; background: @accentA36; border: 1px solid @accentA71; }
        #npDir, #npFormat, #dot { font-family: Consolas; font-size: 11px; color: @textMuted; }
        QToolButton#iconBtn { width: 34px; height: 34px; border-radius: 17px; border: 0; background: transparent; }
        QToolButton#iconBtn:hover { background: @hover; }
        #playBtn { width: 46px; height: 46px; margin: 0 4px; border-radius: 23px; border: 0; background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accent,stop:0.7 @accentDeep,stop:1 @accentHot); }
        #playBtn:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accentHover,stop:0.7 @accentDeepHover,stop:1 @accentHotHover); }
        #muteBtn { width: 26px; height: 26px; border: 0; background: transparent; }
        #time { font-family: Consolas; font-size: 11px; color: @textMuted; min-width: 42px; qproperty-alignment: AlignCenter; }
        #content { background: transparent; }
        #trackTable { background: @tableBg; border: 1px solid @line; border-radius: 10px; }
        #trackTable::item { border: 0; }
        QHeaderView::section { background: @headerBg; color: @textFaint; border: 0; border-bottom: 1px solid @lineSoft; padding: 8px 12px; font-size: 11px; letter-spacing: 1px; }
        #emptyState { background: transparent; border: 1px dashed @line; border-radius: 10px; }
        #emptyTitle { font-size: 15px; color: @textSoft; }
        #emptyHint { font-size: 12px; color: @textFaint; }
        #pagerInfo { font-size: 12px; color: @textFaint; }
        #pageBtn { min-width: 30px; height: 30px; border-radius: 8px; color: @textSoft; border: 1px solid @line; background: @pageBg; font-family: Consolas; }
        #pageBtn:hover { background: @hover; color: @textBright; }
        #pageBtn:checked { color: #fff; border: 0; background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accent,stop:1 @accentDeep); }
        #pageBtn:disabled { color: @textFaint; background: transparent; border: 1px solid @lineSoft; }
        #pageEllipsis { color: @textFaint; min-width: 24px; font-family: Consolas; qproperty-alignment: AlignCenter; }
        #detailScroll, #detailInner { background: transparent; border: 0; }
        #crumb { font-size: 12px; color: @textMuted; }
        #crumb b { color: @textSoft; }
        #detailBody { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @detailA,stop:1 @detailB); border: 1px solid @accentA41; border-radius: 16px; }
        #detailTitle { font-size: 26px; font-weight: 600; color: @textBright; }
        #detailFile { font-family: Consolas; font-size: 12px; color: @textMuted; }
        #tag { font-size: 11px; color: @textSoft; padding: 4px 10px; border-radius: 11px; border: 1px solid @tagBorder; background: @tagBg; }
        #tagAccent { font-size: 11px; color: @accentTagText; padding: 4px 10px; border-radius: 11px; border: 1px solid @accentA122; background: @accentA51; }
        #facts { border: 1px solid @lineSoft; border-radius: 12px; background: @tableBg; }
        #factLabel { font-size: 11px; color: @textFaint; letter-spacing: 0.4px; }
        #factValue { font-family: Consolas; font-size: 12px; color: @textSoft; }
        #lyrics { background: @lyricsBg; border: 1px solid @accentA33; border-radius: 14px; }
        #lyricsTitle { font-size: 11px; color: @textMuted; letter-spacing: 1px; }
        #lyricsList { background: transparent; border: 0; color: @textMuted; }
        #lyricsList::item { height: 30px; }
        #lyricsList::item:selected { background: transparent; color: @textBright; }
        #lyricsView { background: transparent; }
        #lyricsStage { background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @detailA,stop:1 @detailB); border: 1px solid @accentA41; border-radius: 18px; }
        #lyricsStageList { background: transparent; border: 0; color: @textMuted; }
        #lyricsStageList::item { padding: 6px 12px; border: 0; }
        #lyricsStageList::item:selected { background: transparent; }
        #modal { background: @modalBg; }
        #modalPanel { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 @modalPanelA,stop:1 @modalPanelB); border: 1px solid @line; border-radius: 18px; }
        #modalTitle { font-size: 16px; font-weight: 600; }
        #modalDesc { font-size: 12px; color: @textMuted; }
        #fieldLabel { font-size: 11px; color: @textFaint; }
        #fieldError { font-size: 12px; color: #e5566d; }
        #modalPanel QLineEdit { height: 42px; padding: 0 12px; border-radius: 11px; border: 1px solid @line; background: @chipBg; font-family: Consolas; color: @textPrimary; }
        #btnPrimary { height: 40px; padding: 0 18px; border-radius: 11px; color: #fff; border: 0; background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 @accent,stop:1 @accentDeep); }
        #toast { color: #fff; font-size: 12px; padding: 11px 18px; border-radius: 19px; background: @toastBg; border: 1px solid @toastBorder; }
        #toast QLabel { color: #ffffff; font-size: 12px; background: transparent; border: 0; }
        QScrollBar:vertical { width: 10px; background: transparent; }
        QScrollBar::handle:vertical { background: @scrollbar; border-radius: 5px; margin: 3px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QMenu { background: @panelSolid; border: 1px solid @line; border-radius: 12px; padding: 6px; }
        QMenu::item { color: @textPrimary; padding: 7px 24px 7px 12px; border-radius: 8px; }
        QMenu::item:selected { background: @hover; }
        QMenu::section { color: @textFaint; font-size: 11px; letter-spacing: 1px; padding: 8px 10px 2px; }
        QMenu::separator { height: 1px; background: @lineSoft; margin: 5px 8px; }
        QMenu::indicator { width: 13px; height: 13px; margin-left: 2px; border-radius: 7px; }
        QMenu::indicator:checked { background: @accent; }
        QMenu::indicator:unchecked { border: 1px solid @line; }
        QToolButton#settingsBtn { height: 32px; padding: 0 12px; border-radius: 9px; color: @textSoft; border: 1px solid @line; background: @control; font-size: 12px; }
        QToolButton#settingsBtn:hover { background: @hover; color: @textPrimary; }
        QToolButton#settingsBtn::menu-indicator { image: none; width: 0; }
    )");
}

struct ThemeState {
    Mode mode = Mode::Dark;
    QString accentId = QStringLiteral("purple");
    Palette palette = buildDark(accentById(QStringLiteral("purple")));
};

ThemeState &state()
{
    static ThemeState s;
    return s;
}

} // namespace

Mode currentMode()
{
    return state().mode;
}

QString currentAccentId()
{
    return state().accentId;
}

const Palette &palette()
{
    return state().palette;
}

void setTheme(Mode mode, const QString &accentId)
{
    ThemeState &s = state();
    s.mode = mode;
    s.accentId = accentId;
    const AccentSpec &accent = accentById(accentId);
    s.palette = mode == Mode::Light ? buildLight(accent) : buildDark(accent);
}

QString styleSheet()
{
    const Palette &p = state().palette;
    QHash<QString, QString> tokens;
    tokens[QStringLiteral("@textPrimary")] = hex(p.textPrimary);
    tokens[QStringLiteral("@textBright")] = hex(p.textBright);
    tokens[QStringLiteral("@textSoft")] = hex(p.textSoft);
    tokens[QStringLiteral("@textMuted")] = hex(p.textMuted);
    tokens[QStringLiteral("@textFaint")] = hex(p.textFaint);
    tokens[QStringLiteral("@accent")] = hex(p.accentBase);
    tokens[QStringLiteral("@accentDeep")] = hex(p.accentDeep);
    tokens[QStringLiteral("@accentEnd")] = hex(p.accentEnd);
    tokens[QStringLiteral("@accentHot")] = hex(p.accentHot);
    tokens[QStringLiteral("@accentLight")] = hex(p.accentLight);
    tokens[QStringLiteral("@accentHover")] = hex(p.accentHover);
    tokens[QStringLiteral("@accentDeepHover")] = hex(p.accentDeepHover);
    tokens[QStringLiteral("@accentHotHover")] = hex(p.accentHotHover);
    tokens[QStringLiteral("@accentTagText")] = hex(p.accentTagText);
    tokens[QStringLiteral("@accentA36")] = rgba(p.accentBase, 36);
    tokens[QStringLiteral("@accentA71")] = rgba(p.accentBase, 71);
    tokens[QStringLiteral("@accentA41")] = rgba(p.accentBase, 41);
    tokens[QStringLiteral("@accentA122")] = rgba(p.accentBase, 122);
    tokens[QStringLiteral("@accentA51")] = rgba(p.accentBase, 51);
    tokens[QStringLiteral("@accentA33")] = rgba(p.accentBase, 33);
    tokens[QStringLiteral("@shellA")] = rgba(p.shellGradA, p.shellGradA.alpha());
    tokens[QStringLiteral("@shellB")] = rgba(p.shellGradB, p.shellGradB.alpha());
    tokens[QStringLiteral("@line")] = rgba(p.line, p.line.alpha());
    tokens[QStringLiteral("@lineSoft")] = rgba(p.lineSoft, p.lineSoft.alpha());
    tokens[QStringLiteral("@lineStrong")] = rgba(p.lineStrong, p.lineStrong.alpha());
    tokens[QStringLiteral("@rowBorder")] = rgba(p.rowBorder, p.rowBorder.alpha());
    tokens[QStringLiteral("@hover")] = rgba(p.hover, p.hover.alpha());
    tokens[QStringLiteral("@control")] = rgba(p.control, p.control.alpha());
    tokens[QStringLiteral("@chipBg")] = rgba(p.chipBg, p.chipBg.alpha());
    tokens[QStringLiteral("@ghostBg")] = rgba(p.ghostBg, p.ghostBg.alpha());
    tokens[QStringLiteral("@pageBg")] = rgba(p.pageBg, p.pageBg.alpha());
    tokens[QStringLiteral("@tableBg")] = rgba(p.tableBg, p.tableBg.alpha());
    tokens[QStringLiteral("@tagBg")] = rgba(p.tagBg, p.tagBg.alpha());
    tokens[QStringLiteral("@tagBorder")] = rgba(p.tagBorder, p.tagBorder.alpha());
    tokens[QStringLiteral("@playerGradA")] = rgba(p.playerGradA, p.playerGradA.alpha());
    tokens[QStringLiteral("@playerGradB")] = rgba(p.playerGradB, p.playerGradB.alpha());
    tokens[QStringLiteral("@sidebarA")] = rgba(p.sidebarGradA, p.sidebarGradA.alpha());
    tokens[QStringLiteral("@sidebarB")] = rgba(p.sidebarGradB, p.sidebarGradB.alpha());
    tokens[QStringLiteral("@headerBg")] = rgba(p.headerBg, p.headerBg.alpha());
    tokens[QStringLiteral("@detailA")] = rgba(p.detailGradA, p.detailGradA.alpha());
    tokens[QStringLiteral("@detailB")] = rgba(p.detailGradB, p.detailGradB.alpha());
    tokens[QStringLiteral("@lyricsBg")] = rgba(p.lyricsBg, p.lyricsBg.alpha());
    tokens[QStringLiteral("@modalBg")] = rgba(p.modalBg, p.modalBg.alpha());
    tokens[QStringLiteral("@panelSolid")] = hex(p.panelSolid);
    tokens[QStringLiteral("@modalPanelA")] = hex(p.modalPanelA);
    tokens[QStringLiteral("@modalPanelB")] = hex(p.modalPanelB);
    tokens[QStringLiteral("@toastBg")] = rgba(p.toastBg, p.toastBg.alpha());
    tokens[QStringLiteral("@toastBorder")] = rgba(p.toastBorder, p.toastBorder.alpha());
    tokens[QStringLiteral("@scrollbar")] = rgba(p.scrollbar, p.scrollbar.alpha());

    QString sheet = styleSheetTemplate();
    // 按长度从长到短替换，避免 @line 之类的短令牌先匹配掉 @lineSoft 的公共前缀
    QList<QString> keys = tokens.keys();
    std::sort(keys.begin(), keys.end(), [](const QString &a, const QString &b) { return a.size() > b.size(); });
    for (const QString &key : keys) {
        sheet.replace(key, tokens.value(key));
    }
    return sheet;
}

const QList<AccentSpec> &accents()
{
    return kAccents;
}

} // namespace Theme
