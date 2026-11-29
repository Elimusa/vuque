# Vuque Player 技术栈与架构设计

> 版本：v1.0　日期：2026-11-29
> 关联文档：[需求文档](../requirements/vuque-player-requirements.md)、[开发指南](../../vuque_player/readme.md)

---

## 1. 总体架构

```
┌───────────────────────────────────────────────────────┐
│                    VuquePlayer.exe                    │
│                                                       │
│  main.cpp ──► MainWindow（功能层：界面/交互/状态）      │
│                 │        │             │              │
│          PlayerCore   AppStorage   Platform 兼容层     │
│          (播放封装)   (配置/索引)   (原生窗口/运行时)   │
│                 │                      │              │
│            libVLC 3.x            Windows/Linux/macOS   │
│                                                       │
│  Theme / Icons / CustomWidgets：跨平台基础组件          │
└───────────────────────────────────────────────────────┘
```

分层职责：

| 层级 | 模块 | 文件 | 职责 |
|---|---|---|---|
| L0 平台兼容层 | Platform | [src/platform/Platform.h](../../vuque_player/src/platform/Platform.h) + `Platform_*.cpp` | 隔离操作系统原生窗口消息、系统能力探测、未来运行时路径差异；功能层只依赖此接口 |
| L1 播放核心 | PlayerCore | [PlayerCore.h](../../vuque_player/src/PlayerCore.h) / .cpp | libVLC 的薄封装：play/pause/seek/音量/结束事件，隔离解码细节 |
| L1 持久化 | AppStorage | [AppStorage.h](../../vuque_player/src/AppStorage.h) / .cpp | 配置与曲库索引的 JSON 读写，路径使用 `QStandardPaths` |
| L1 主题系统 | Theme | [Theme.h](../../vuque_player/src/Theme.h) / .cpp | 调色板（深/浅 × 6 强调色）与 QSS token 模板生成 |
| L1 基础组件 | Icons / CustomWidgets | `Icons.*` / `CustomWidgets.*` | SVG 图标库、渐变滑杆 / EQ 动画 / 封面等自绘控件 |
| L2 功能层 | MainWindow | [MainWindow.h](../../vuque_player/src/MainWindow.h) / .cpp | 曲库、列表、播放控制、详情/歌词、主题切换、toast、快捷键；不直接包含平台 SDK 头文件 |
| L3 程序入口 | main | [main.cpp](../../vuque_player/src/main.cpp) | QApplication 初始化、创建主窗口 |
| 原型层 | demo | `demo/` | HTML 高保真原型，先于 Qt 验证视觉与交互 |

---

## 2. 技术栈选型与理由

### 2.1 解码核心：libVLC（而非自研解码 / BASS / miniaudio）

- **格式覆盖零成本**：VLC 自带全套解码插件（MP3/FLAC/WAV/M4A…），避免逐格式引入第三方库。
- **API 面小**：本项目只用到 media / media_player / event 几组 C API，封装成本低于引入 phonon/multimedia。
- **成熟稳定**：进度、音量、事件通知均有成熟语义；`libvlc_media_player_set_position` 等接口满足 seek 需求。
- **代价与对策**：VLC 运行时 DLL + `plugins/` 需要随包分发（体积大）；事件回调在 VLC 内部线程触发 → 统一经 `QMetaObject::invokeMethod(Qt::QueuedConnection)` 转回 Qt 主线程（见 §3.2）。

### 2.2 界面：Qt 6.8.3 Widgets（而非 QML / Web 前端）

- 纯本地工具型应用，界面以表格/列表/按钮为主，Widgets 足够且无 QML 的 JS 引擎与场景图开销。
- 单进程、无浏览器内核依赖，绿色版分发体积可控。
- QSS 支持完整的样式 token 化（配合 Theme 模块实现主题切换）。
- 自绘需求（渐变滑杆、EQ 动画、唱片封面）通过自定义控件重写 `paintEvent` 实现。

### 2.3 工具链：LLVM/Clang MinGW 17 + CMake + Ninja

- Clang MinGW 兼容 GCC 生态（`dlltool` 可用），编译诊断优于 GCC，且规避 MSVC 与 Qt ABI 的额外配置。
- Ninja 提供秒级增量构建；CMake `CMAKE_AUTOMOC` 自动处理 Qt moc，新增 `Q_OBJECT` 类零手工步骤。
- 构建环境固定在 `C:\devkits\clang`（详见开发指南），不入库、不污染项目目录。

### 2.4 libVLC SDK 策略：自生成最小 SDK

VLC 安装目录不带开发头文件，因此本机生成了一份**最小兼容 SDK**（`C:\devkits\clang\libvlc-sdk`）：

- 头文件仅保留项目用到的 `libvlc.h` / `libvlc_media.h` / `libvlc_media_player.h`；
- 用 `x86_64-w64-mingw32-dlltool -d libvlc.def -D libvlc.dll` 从运行时 DLL 生成导入库 `liblibvlc.a`；
- 需要新 API 时：头文件补声明 + `libvlc.def` 追加导出 + 重新 dlltool（命令见开发指南 §2.4）。

**选型理由**：避免下载完整的 libVLC 源码构建产物（数百 MB），同时保持「只链接触到的符号」，二进制更小。

### 2.5 持久化：JSON 文件（而非 SQLite / 注册表）

- 数据规模小（目录列表 + 歌曲索引 + 主题偏好），JSON 可读、可手改、易调试。
- 写入 `%APPDATA%\vuque`，符合 Windows 规范，卸载不残留程序目录。
- 由 [AppStorage](../../vuque_player/src/AppStorage.h) 统一封装读写，界面层不直接接触文件 IO。

---

## 3. 关键实现决策

### 3.1 状态机集中在 MainWindow

播放状态（`m_playing`、`m_repeat`、`m_shuffle`、`m_volumeValue`、`m_seeking`）、浏览状态（`m_page`、`m_query`、`m_plFilter`、`m_viewMode`）全部收敛在 MainWindow，渲染通过 `refreshTable/refreshPlayer/refreshDetail/refreshLyricsStage` 一组函数单向刷新。**不做双向绑定框架**——状态源唯一，UI 只是投影。平台相关状态不进入 MainWindow。

### 3.2 跨线程事件：VLC 回调 → Qt 主线程

`onEndReached` 等事件发生在 VLC 内部线程，直接操作 UI 会崩溃。PlayerCore 订阅事件后用 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 把回调转发到主线程槽函数，保证线程边界清晰。

### 3.3 中文路径：UTF-8 全链路

`playFile()` 使用 `toUtf8()` 把路径传给 libVLC（VLC 内部按 UTF-8 处理），禁止改回本地 8 位编码（GBK），这是中文路径可播放的关键。

### 3.4 Seek 状态机

拖动进度条时 `onSeekStarted` 置 `m_seeking=true` 暂停「定时器 → setPosition 显示」的回写，`onSeekReleased` 才真正调用 `setPosition`。避免拖动过程中画面抖动与 seek 风暴。

### 3.5 主题系统：数据驱动 + QSS 模板注入

主题按「主题模式（深色/浅色）× 成套配色」组织，主题与模式绑定（每套配色只为一个模式调校，见主题需求文档）。实现采用**数据驱动**结构，目标：新增主题只加文件、注册一行，不改任何控件代码：

```text
src/
├── Theme.h/.cpp        主题服务：注册字典（id → 主题数据）、按 id 切换、
│                       把选中主题的数据注入 QSS 模板并供自绘控件读取
└── themes/
    ├── ThemeSpec.h     主题数据结构（id、显示名、适用模式 + 整套颜色常量：
    │                   背景/面板/文字/强调色/弹层/滚动条…）
    ├── dark_xxx.cpp    一个主题 = 一个文件 = 一份常量数据（工厂函数填充 ThemeSpec）
    ├── dark_yyy.cpp
    ├── light_xxx.cpp
    └── registry.cpp    注册表：把各主题文件登记进字典（每主题一行）
```

- **唯一颜色源**：ThemeSpec 是全部颜色的唯一定义处；QSS 管界面骨架，自绘控件（委托、封面、滑杆、EQ）读同一份 Spec，杜绝两处维护；
- **QSS 模板**：样式骨架带 `@token` 占位符，由选中的 Spec 注入取值；
- **对比度校验**：只对 Spec 数据表校验一遍（程序化检查 + 视觉评审），保证每组组合达标；
- **demo 同构**：demo 每主题一个 css 变量文件（`css/themes/`），通过 `data-theme` 切换，文件划分与客户端一一对应。

原「单 Palette + 6 强调色注入」方案（Theme.cpp `buildDark/buildLight/kAccents`）将被此结构替代。

### 3.6 原型驱动的 UI 开发流程

`demo/` 是 Qt 界面的高保真预览（同一套交互语义、同一份主题 token、toast/快捷键行为逐项对齐）。规则：**交互先在 demo 验证 → 再同步到 Qt**，避免在 C++ 侧反复试错。例如「播放列表聚合目录」的需求已先在 demo 完成验证（见需求文档 FR-7.x），Qt 端尚未同步。

### 3.7 提示与确认体系

操作反馈统一走 toast（底部浮层、自动消失）；破坏性操作（移除目录等）一律模态弹窗二次确认。快捷键全局拦截（空格/←→/`/`），保证播放控制不因焦点在输入框而失效。

### 3.8 平台兼容层与兼容清单

项目以 Windows / Linux / macOS 为兼容目标。功能层保持跨平台，操作系统差异统一收敛到 `src/platform/`。当前完成度按清单推进：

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

平台兼容层约定：

1. **功能层只依赖 `Platform.h`**：MainWindow 不直接 `#include <windows.h>`，不写 `WM_*`、`NSWindow`、`X11` 等原生类型。
2. **平台实现按文件隔离**：
   - `Platform_win.cpp`：Windows 实现，当前包含无边框窗口八向缩放的 `WM_NCHITTEST` 处理。
   - `Platform_linux.cpp`：Linux 适配入口，可补 X11/Wayland 原生窗口行为。
   - `Platform_mac.cpp`：macOS 适配入口，可补 Cocoa 原生窗口行为。
3. **CMake 按平台选择源文件**：`enable_language(RC)` 和 `VuquePlayer.rc` 仅 Windows 启用；非 Windows 用 `pkg-config libvlc` 定位依赖。
4. **平台实现不改变业务语义**：平台层只处理操作系统差异，不得改动播放列表、播放状态、歌词高亮、主题 token 等业务行为。
5. **PR 边界**：新增平台能力优先修改 `src/platform/` 与对应构建/打包脚本；若必须改功能层，需说明原因并同步 demo 与文档。

---

## 4. 构建与部署架构

```
源码 → CMake+Ninja → VuquePlayer.exe
                        │
        ┌───────────────┼────────────────┐
   windeployqt      Clang MinGW 运行时    libVLC 运行时
   (Qt DLL/插件)   libc++/libunwind/    libvlc.dll
                    libwinpthread       libvlccore.dll + plugins/
                        │
              └─► 绿色版 ZIP / Inno Setup 安装包
```

- **运行时三件套缺一不可**：Qt（windeployqt 部署）、Clang MinGW 三个 DLL（手动复制）、VLC 运行时（DLL+插件目录）。缺失会报 `0xC0000135` 或无法解码。
- **平台边界**：当前 Windows x86-64 的构建、运行与打包已完成验证；Linux/macOS 的构建配置和功能层已就绪，原生窗口行为与分发方式按 §3.8 兼容清单逐项推进。CMake 已提供 `pkg-config libvlc` 路径，不要求改动功能层。
- **plugins 可瘦身**：只保留 `codecs/demux/audio_output` 等子目录，但可能牺牲部分格式。
- **打包脚本**：[installer.iss](../../vuque_player/installer.iss)（Inno Setup），构建/部署命令与发布检查清单见 [开发指南 §4](../../vuque_player/readme.md)。

---

## 5. 目录结构

```text
vuque/
├── vuque_player/          正式实现（Qt + libVLC）
│   ├── CMakeLists.txt
│   ├── installer.iss      Inno Setup 打包脚本
│   └── src/
│       ├── main.cpp
│       ├── MainWindow.h/.cpp   功能层：界面与状态
│       ├── PlayerCore.h/.cpp   libVLC 封装
│       ├── AppStorage.h/.cpp   配置/索引持久化
│       ├── Theme.h/.cpp        主题调色板与 QSS 模板
│       ├── Icons.h/.cpp        SVG 图标
│       ├── CustomWidgets.h/.cpp 渐变滑杆/EQ/封面控件
│       └── platform/           平台兼容层
│           ├── Platform.h/.cpp           平台接口与识别
│           ├── Platform_win.cpp          Windows 实现（已验证）
│           ├── Platform_linux.cpp        Linux 适配入口
│           └── Platform_mac.cpp          macOS 适配入口
├── demo/                  HTML 高保真原型（index.html + css/style.css + javascripts/script.js）
├── rdoc/
│   ├── requirements/      需求文档
│   ├── architecture/      本文
│   └── tasks/             任务清单（按 xpNN 迭代目录组织）
└── readme.md
```
