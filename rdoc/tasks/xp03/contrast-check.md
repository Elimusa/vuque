# xp03 主题对比度检查清单

> 检查对象：`vuque_player/src/themes/*.cpp` 的 ThemeSpec 常量数据（客户端与 `demo/css/themes/*.css` 一一对应）。
> 检查方式：`python vuque_player/scripts/check_theme_contrast.py`（纯 Python 标准库，退出码 0 表示全部通过）。
> 标准：正文/次要文字/按钮文字/标签文字 ≥ 4.5:1；图形（强调色绘制）≥ 3:1，依据 WCAG 2.1。

## 检查结果

| 主题 | 正文/背景 | 强调按钮文字 | 强调图形/背景 | 强调标签文字 |
| --- | ---: | ---: | ---: | ---: |
| dark-tianqing 天青 | 4.57 | 9.52 | 10.66 | 13.16 |
| dark-tenghuang 藤黄 | 4.58 | 11.57 | 12.93 | 14.86 |
| dark-fuzi 撫子 | 4.64 | 6.02 | 6.30 | 10.27 |
| dark-lixiu 利休 | 4.59 | 5.42 | 5.59 | 9.11 |
| dark-falan 法兰 | 4.57 | 5.31 | 5.70 | 9.99 |
| dark-fahong 法红 | 4.56 | 4.60 | 4.20 | 6.73 |
| dark-tianlan 天蓝 | 4.64 | 5.28 | 5.33 | 10.39 |
| dark-anjin 暗金 | 4.62 | 6.26 | 6.43 | 9.96 |
| light-guanlv 官绿 | 4.62 | 6.18 | 5.51 | 10.03 |
| light-jiangzi 绛紫 | 4.61 | 10.08 | 7.80 | 14.02 |
| light-guzi 古紫 | 4.63 | 5.35 | 4.84 | 7.63 |
| light-huaran 花染 | 4.61 | 5.32 | 4.93 | 7.88 |
| light-pulan 普蓝 | 4.62 | 13.43 | 12.11 | 17.40 |
| light-xina 锡纳 | 4.57 | 5.87 | 5.27 | 8.47 |
| light-songlv 松绿 | 4.59 | 7.68 | 6.16 | 12.21 |
| light-zhuanhong 砖红 | 4.56 | 6.73 | 5.43 | 9.22 |

全部 16 套主题通过；脚本同时校验每个主题的最差正文色（含次要文字 muted / muted-2）与按钮渐变两端。

## 为达标所做的调校

- 次要文字色（muted / muted-2）：深色组提亮、浅色组压暗，使最小正文对比度从 2.80 提升到 4.56 以上；
- 强调按钮前景 `--accent-on`：深色组改用深色前景，浅色组保持白色，按钮背景渐变改用 `--btn-a`（强调色）→ `--btn-b`（深色组 accent-end / 浅色组 accent-deep），保证渐变两端均 ≥ 4.5:1；
- 客户端 QSS 使用同一组 `buttonA/buttonB/accentOn` 令牌，demo CSS 同步增加 `--btn-a/--btn-b`，避免两端观感漂移。

## 交互状态目检

- demo 已在 8 套主题下逐项验证列表/详情/歌词模式、菜单交互与持久化（见本迭代 P5）；
- 客户端已对 16 套主题逐一采集 7 个状态：默认、表格行悬停、行选中、播放高亮、聚焦、添加按钮悬停、设置按钮悬停，共 112 项，全部通过像素差异校验；另对播放高亮色做主题一致性校验，16/16 通过；
- 复现方式：`powershell -File vuque_player/scripts/capture-theme-states.ps1 -ThemeId <id> -Mode dark|light -OutDir <目录> -KeepConfig`，再用 `analyze-theme-states.ps1`、`check-highlight-color.ps1`、`make-theme-sheet.ps1` 分析或拼图；
- 目检中发现并修复：`#trackTable` 保留了 Qt 默认行选中（系统蓝色），盖住了 `TrackDelegate` 用主题强调色绘制的播放/选中高亮。现改为 `NoSelection`，由 `m_selectedIndex` / `m_currentIndex` 完全管理高亮，16 套主题的高亮色已确认随主题变化。
