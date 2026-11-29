# Vuque Player 开发指南

项目技术栈：`C++17` + `Qt 6.8.3` + `libVLC`（Windows 官方工具链：LLVM/Clang MinGW）。解码核心来自 VLC，界面使用 Qt Widgets。

> 兼容目标：Windows / Linux / macOS。功能层保持跨平台，平台差异统一收敛到 `src/platform/`；当前完成度见 [兼容性清单](#5-平台兼容清单)。

---

## 1. 环境准备

开发环境**不要求固定在某个目录**。下表是本项目 Windows x86-64 官方工具链的推荐配置（开发机上的实际位置），其他开发者装到任意路径后，通过环境变量或 CMake 参数指过去即可。

| 组件 | 推荐版本 | 参考安装位置 |
|---|---|---|
| CMake | 4.4.5 | 任意，加入 PATH 即可 |
| LLVM/Clang MinGW | 17.0.6 | 任意，加入 PATH 即可 |
| Qt（llvm-mingw 构建） | 6.8.3 | 任意，如 `D:\Qt\6.8.3\mingw_64` |
| Ninja | 1.13.2 | 任意，加入 PATH 即可 |
| libVLC 最小 SDK | 3.x | 任意，如 `D:\dev\libvlc-sdk` |

VLC 运行时（最终用户不需要装，仅开发/打包用）提供 `libvlc.dll`、`libvlccore.dll` 和 `plugins`。由于 VLC 安装目录不含开发 SDK，需自备一份最小 SDK：

```text
<libvlc-sdk>/
├── include/vlc/libvlc.h
├── include/vlc/libvlc_media.h
├── include/vlc/libvlc_media_player.h
├── libvlc.def
└── lib/liblibvlc.a       （由 libvlc.dll 生成，覆盖项目用到的全部 API）
```

### 1.1 路径配置（两种方式）

**方式 A — 用打包脚本（推荐）**：脚本会自动套用内置默认值，其他路径设置环境变量覆盖即可：

```powershell
$env:VUQUE_QT_ROOT    = "D:\Qt\6.8.3\mingw_64"
$env:VUQUE_MINGW_BIN  = "D:\Qt\Tools\llvm-mingw1706_64\bin"
$env:VUQUE_VLC_ROOT   = "C:\Program Files\VideoLAN\VLC"
$env:VUQUE_LIBVLC_SDK = "D:\dev\libvlc-sdk"
```

**方式 B — 手动 cmake**：用 `CMAKE_PREFIX_PATH` 和 `LIBVLC_ROOT` 参数指定，`CC`/`CXX` 指向 clang：

```powershell
$env:PATH = "D:\Qt\6.8.3\mingw_64\bin;D:\Qt\Tools\llvm-mingw1706_64\bin;$env:PATH"
$env:CC = "x86_64-w64-mingw32-clang.exe"
$env:CXX = "x86_64-w64-mingw32-clang++.exe"
cmake -S . -B build-release -G Ninja `
  -DCMAKE_PREFIX_PATH="D:\Qt\6.8.3\mingw_64" `
  -DLIBVLC_ROOT="D:\dev\libvlc-sdk"
```

---

## 2. 开发

### 2.1 目录结构

```text
vuque_player/
├── CMakeLists.txt
├── installer.iss                          Inno Setup 安装包脚本
├── releases/                              最终产物（绿色 ZIP / 安装包）
├── scripts/                               各平台构建/打包入口（一平台一脚本）
│   ├── x86_64_installer_build.ps1          Windows x86-64（推荐）
│   ├── x86_64_installer_build.sh           Linux x86-64（构建入口，打包待补）
│   └── arm64_installer_build.sh            macOS Apple Silicon（构建入口，打包待补）
└── src/
    ├── main.cpp                           程序入口
    ├── PlayerCore.h/.cpp                  libVLC 封装：播放、暂停、跳转、音量、结束事件
    ├── MainWindow.h/.cpp                  Qt 界面：列表/详情/歌词三态、播放控制
    └── platform/                          平台兼容层（系统差异都收敛在这里）
        ├── Platform.h / Platform.cpp
        ├── Platform_win.cpp / Platform_linux.cpp / Platform_mac.cpp
```

### 2.2 配置与构建

先执行第 1 节的环境配置，然后：

```powershell
cd C:\Users\ace\workspace\vuque\vuque_player
cmake -S . -B build -G Ninja `
  -DCMAKE_PREFIX_PATH="C:\devkits\clang\Qt\6.8.3\llvm-mingw_64" `
  -DLIBVLC_ROOT="C:\devkits\clang\libvlc-sdk"
cmake --build build
```

生成的可执行文件：`build\VuquePlayer.exe`。

### 2.3 运行

运行时需要 VLC 的 DLL 和插件目录：

```powershell
$env:PATH += ";C:\Program Files\VideoLAN\VLC"
.\build\VuquePlayer.exe
```

也可以把 `libvlc.dll`、`libvlccore.dll` 和 `plugins` 复制到 exe 同目录。

### 2.4 常见修改点

- **增加支持的音频扩展名**：修改 `src/MainWindow.cpp` 中的 `kAudioFilters` 和 `isAudioFile()`。
- **增加界面控件**：在 `MainWindow` 构造函数中创建控件并用 `connect` 绑定槽函数。
- **调整播放核心行为**：修改 `src/PlayerCore.cpp`，例如音量范围、事件订阅等。
- 若使用了本项目封装之外的 libVLC API，需向 `C:\devkits\clang\libvlc-sdk\include\vlc` 的头文件补充声明，并在 `libvlc.def` 中追加导出函数名后重新生成导入库：

  ```powershell
  & "C:\devkits\clang\Qt\Tools\llvm-mingw1706_64\bin\x86_64-w64-mingw32-dlltool.exe" `
    -d C:\devkits\clang\libvlc-sdk\libvlc.def `
    -l C:\devkits\clang\libvlc-sdk\lib\liblibvlc.a -D libvlc.dll
  ```

- Qt 的 `moc` 由 CMake 的 `CMAKE_AUTOMOC` 自动处理，新增 `Q_OBJECT` 类无需手动运行 moc。

---

## 3. 调试

### 3.1 构建 Debug 版本

```powershell
cmake -S . -B build-debug -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH="C:\devkits\clang\Qt\6.8.3\llvm-mingw_64" `
  -DLIBVLC_ROOT="C:\devkits\clang\libvlc-sdk"
cmake --build build-debug
```

### 3.2 使用 Qt Creator

1. 打开 `CMakeLists.txt` 作为项目。
2. 在“项目”模式中选择 Kit，指向 `C:\devkits\clang\Qt\6.8.3\llvm-mingw_64`。
3. 按 `F5` 启动调试，可正常设置断点、查看变量。

### 3.3 命令行调试

本机无 Visual Studio，使用 gdb（LLVM MinGW 工具链自带）配合 PowerShell：

```powershell
& "C:\devkits\clang\Qt\Tools\llvm-mingw1706_64\bin\x86_64-w64-mingw32-gdb.exe" --args .\build\VuquePlayer.exe
```

### 3.4 调试技巧与常见问题

- **查看 libVLC 解码日志**：在 `PlayerCore.cpp` 中临时把

  ```cpp
  m_instance = libvlc_new(0, nullptr);
  ```

  改为

  ```cpp
  const char *args[] = {"--verbose=2"};
  m_instance = libvlc_new(1, args);
  ```

  运行时会在控制台输出详细的格式探测与解码信息。

- **线程说明**：VLC 的结束事件回调发生在 VLC 内部线程，代码中通过 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 转回 Qt 主线程，避免跨线程直接操作界面。

- **报错 `找不到 libvlc.dll`**：检查 `PATH` 是否包含 `C:\Program Files\VideoLAN\VLC`，或把 VLC 的两个 DLL 放到 exe 同目录。

- **报错找不到头文件 `vlc/libvlc.h`**：检查 `LIBVLC_ROOT` 是否指向 `C:\devkits\clang\libvlc-sdk`。

- **中文路径无法播放**：`playFile()` 已使用 `toUtf8()` 传递路径，不要改回本地 8 位编码。

- **进度条拖动不准**：`onSeekStarted()` 设置 `m_seeking` 标志，`onSeekReleased()` 才真正调用 `setPosition()`；如需支持键盘调整，可补充对 `sliderMoved` 信号的处理。

---

## 4. 打包发布

> **推荐一键脚本**：`scripts/x86_64_installer_build.ps1`（Windows x86-64）。在 Qt Creator 里 Release 构建后直接运行即可打包；加 `-Build` 参数连构建一起做；加 `-Installer` 参数额外生成安装包。脚本会自动部署全部运行时依赖，不用手动执行下面的 4.1~4.4。

### 4.1 生成 Release 版本

```powershell
cmake -S . -B build-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:\devkits\clang\Qt\6.8.3\llvm-mingw_64" `
  -DLIBVLC_ROOT="C:\devkits\clang\libvlc-sdk"
cmake --build build-release
```

### 4.2 部署 Qt 运行时

使用 Qt 自带的 `windeployqt`：

```powershell
& "C:\devkits\clang\Qt\6.8.3\llvm-mingw_64\bin\windeployqt.exe" `
  build-release\VuquePlayer.exe --release --no-translations
```

该命令会把 Qt 核心 DLL、平台插件（`platforms/qwindows.dll`）等复制到 exe 目录。

> 注意：`windeployqt` 会按 Qt 构建版本（Clang/MinGW）部署对应运行时，不要混用 MSVC 版本的 DLL。

### 4.3 部署 Clang/MinGW 运行时

`windeployqt` 只部署 Qt 的 DLL。由于本项目用 LLVM/Clang MinGW 编译，还需从 `C:\devkits\clang\Qt\Tools\llvm-mingw1706_64\bin` 复制以下运行时 DLL 到 exe 同目录：

```text
libunwind.dll
libc++.dll
libwinpthread-1.dll
```

缺少这些文件会导致程序启动时报错（退出码 `0xC0000135` 或弹窗提示找不到 DLL）。

### 4.4 部署 libVLC 运行时

从 VLC 安装目录复制以下内容到 exe 同目录：

```text
libvlc.dll
libvlccore.dll
plugins\            （整个插件目录，包含各格式解码器）
```

> 注意：`plugins` 目录体积较大，但包含全部解码器；如需瘦身，可只保留 `codecs`、`demux`、`audio_output` 等子目录，但可能导致部分格式无法播放。

### 4.5 绿色版

把 exe 目录整体压缩为 ZIP 即可分发。用户解压后直接运行 `VuquePlayer.exe`，无需安装。

### 4.6 制作安装包

推荐使用 Inno Setup 或 NSIS。以下是 Inno Setup 脚本示例（`installer.iss`）：

```iss
[Setup]
AppName=Vuque Player
AppVersion=1.0
DefaultDirName={pf}\VuquePlayer
DefaultGroupName=Vuque Player
OutputDir=installer
OutputBaseFilename=VuquePlayerInstallerX86_64_1.0
Compression=lzma
SolidCompression=yes

[Files]
Source: "build-release\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"
Name: "{commondesktop}\Vuque Player"; Filename: "{app}\VuquePlayer.exe"
```

编译：

```powershell
iscc installer.iss
```

生成的安装包位于 `releases\VuquePlayerInstallerX86_64_1.0.exe`。

> 产物统一放 `releases/`，命名约定：`VuquePlayerPortableX86_64_<版本>.zip` 是绿色版（解压即用），`VuquePlayerInstallerX86_64_<版本>.exe` 是安装程序。用打包脚本时通过 `-Version` 参数指定版本号。

### 4.7 发布检查清单

- ○ Release 构建成功，无调试输出
- ○ 在未安装 Qt 和 VLC 的机器上可启动
- ○ 能播放 MP3、FLAC、M4A 等常见格式
- ○ 播放列表、拖动进度、音量、自动下一首正常
- ○ 中文文件名和中文路径正常显示与播放
- ○ 安装包卸载后无残留（Inno Setup 默认处理）

---

## 5. 平台兼容清单

项目以 Windows / Linux / macOS 为兼容目标。功能层保持跨平台，操作系统差异统一收敛到 `src/platform/`，欢迎按下面的清单继续补全各平台能力。

符号说明：√ 已完成；○ 计划中或未开始。

| 兼容项 | Windows x86-64 | Linux x86-64 | macOS x86-64 / Apple Silicon |
|---|---|---|---|
| CMake 构建 | √ 已验证 | ○ 配置已就绪，待实机验证 | ○ 配置已就绪，待实机验证 |
| libVLC 依赖定位 | √ 最小 SDK | ○ `pkg-config libvlc` 已就绪，待实机验证 | ○ `pkg-config libvlc` 已就绪，待实机验证 |
| 播放 / 曲库 / 详情 / 歌词 | √ 已验证 | ○ 功能层通用，待实机验证 | ○ 功能层通用，待实机验证 |
| 主题 / 高 DPI / 交互 | √ 已验证 | ○ 待实机验证 | ○ 待实机验证 |
| 平台适配入口 | √ `Platform_win.cpp` | √ `Platform_linux.cpp` | √ `Platform_mac.cpp` |
| 原生窗口适配（拖动 / 边缘缩放 / 阴影） | √ 已实现 | ○ 待补 X11/Wayland | ○ 待补 Cocoa |
| 打包分发 | √ ZIP / Inno Setup | ○ 待补 tar / deb / AppImage | ○ 待补 `.app` / `macdeployqt` |

贡献平台适配时，优先修改 `src/platform/` 与对应平台构建/打包脚本。若必须改动功能层，请在 PR 中说明理由，并同步 `demo/` 与 `rdoc/` 文档。
