# 任务：跨平台构建与分发（xp02）

> 迭代：xp02　状态：平台分层已完成，兼容项按清单推进　创建：2026-11-29  
> 目标：让 Windows / Linux / macOS 共享同一套功能层；平台差异集中在 `src/platform/`，各平台能力逐项完成、验证并勾选。

---

## 1. 兼容性清单

符号说明：√ 已完成；○ 计划中或未开始。

| 兼容项 | Windows x86-64 | Linux x86-64 | macOS x86-64 / Apple Silicon |
|---|---|---|---|
| CMake 构建 | √ 已验证 | ○ 配置已就绪，待实机验证 | ○ 配置已就绪，待实机验证 |
| libVLC 依赖定位 | √ 最小 SDK | ○ `pkg-config libvlc` 已就绪，待实机验证 | ○ `pkg-config libvlc` 已就绪，待实机验证 |
| 播放 / 曲库 / 详情 / 歌词 | √ 已验证 | ○ 功能层通用，待实机验证 | ○ 功能层通用，待实机验证 |
| 主题 / 交互 | √ 已验证 | ○ 待实机验证 | ○ 待实机验证 |
| 平台适配入口 | √ `Platform_win.cpp` | √ `Platform_linux.cpp` | √ `Platform_mac.cpp` |
| 原生窗口适配（拖动 / 边缘缩放 / 阴影） | √ 已实现 | ○ 待补 X11/Wayland | ○ 待补 Cocoa |
| 打包分发 | √ ZIP / Inno Setup | ○ 待补 tar / deb / AppImage | ○ 待补 `.app` / `macdeployqt` |

---

## 2. 已完成

- √ **平台接口**：`src/platform/Platform.h` 提供 `current()`、`name()`、`handleNativeEvent()`。
- √ **Windows 平台实现**：`Platform_win.cpp` 承接 `WM_NCHITTEST` 八向缩放逻辑，MainWindow 不再包含 Windows SDK 头文件。
- √ **Linux 适配入口**：`Platform_linux.cpp` 已就位，可用于实现 X11/Wayland 原生窗口能力。
- √ **macOS 适配入口**：`Platform_mac.cpp` 已就位，可用于实现 Cocoa 原生窗口能力。
- √ **CMake 平台化**：`RC` 仅 Windows 启用；平台源文件按系统选择；非 Windows 用 `pkg-config libvlc`。
- √ **文档同步**：架构文档、开发指南、需求 NFR-7 已使用兼容性清单口径。

---

## 3. 待推进的兼容项

- ○ **Linux 原生窗口适配**：在 `Platform_linux.cpp` 中补全无边框拖动、边缘缩放、窗口阴影等行为。
- ○ **macOS 原生窗口适配**：在 `Platform_mac.cpp` 中补全 Cocoa 无边框窗口行为。
- ○ **Linux 分发**：补 tar / deb / AppImage 方案，并处理 libVLC 插件路径。
- ○ **macOS 分发**：补 `.app bundle`、`macdeployqt`、rpath、签名与 Gatekeeper 说明。
- ○ **Linux / macOS 实机验证**：在目标平台完成构建、运行、中文路径播放与功能一致性验证。

---

## 4. 验收清单

### 已完成验证

- √ Windows x86-64 构建通过。
- √ Windows x86-64 启动冒烟通过。
- √ 功能层不包含 Windows SDK 头文件与 `WM_*` 常量。
- √ Linux/macOS 平台适配入口已预留，CMake 可按平台选择源文件。

### 各平台 PR 验收

- ○ Linux 上可按指南构建并运行。
- ○ macOS 上可按指南构建并运行。
- ○ 分发包在干净系统上可运行，中文路径播放正常。
- ○ 播放列表、播放控制、主题、歌词在对应平台行为一致。

---

## 5. 贡献边界

1. 平台能力优先在 `src/platform/` 内实现。
2. 若必须修改功能层，需在 PR 中说明原因，并同步 `demo/` 与 `rdoc/` 文档。
3. 平台实现应保持 `Platform::handleNativeEvent()` 的接口语义：返回 `true` 表示事件已消费。
4. 新平台适配不应改变已验证平台的业务行为。
