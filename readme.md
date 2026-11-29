# Vuque Player

桌面端本地音乐播放器：导入本地音乐文件夹建立曲库索引，提供列表浏览、搜索、播放控制、歌曲详情与歌词，支持深色/浅色/跟随系统三模式与成套主题（配色取自国色表）。

本项目基本上由 AI 完成开发，采用「文档先行、原型验证、迭代推进」的工作流程（见下文 [AI 开发流程](#ai-开发流程)）。

本项目采用 **GNU GPL v3.0** 许可证，详见 [LICENSE](LICENSE) 与 [第三方许可声明](THIRD_PARTY_NOTICES.md)。正式支持范围：**Windows x86-64**；Linux / macOS 为源码级兼容目标。

## 下载与运行

- 最新版本：[GitHub Releases](https://github.com/Elimusa/vuque/releases)
- 下载 `VuquePlayerPortableX86_64_<版本>.zip` 并解压，双击 `VuquePlayer.exe` 即可运行。
- 绿色包已包含 Qt、运行库与 libVLC 运行时，无需另行安装 Qt 或 VLC。
- 校验：每个发布包附带同名 `.sha256` 文件，可用 `certutil -hashfile <zip> SHA256` 核对。
- 开发者构建与打包说明见 [vuque_player/readme.md](vuque_player/readme.md)。

## AI 开发流程

每个功能需求都按固定的四步流程推进，需求文档与代码始终保持同步：

```text
① 写需求（rdoc/requirements/）
   先用自然语言把"软件应实现什么"写清楚：功能、交互、验收标准。
   需求文档只描述产品行为，不涉及技术选型。
        ↓
② demo 验证（demo/）
   在 HTML 高保真原型中实现该需求的交互与视觉，
   浏览器里逐项验证体验是否成立——先确认"要做的对不对"，
   避免在 C++ 侧反复试错。
        ↓
③ 拆分任务（rdoc/tasks/xpNN/）
   验证通过的需求拆解为迭代任务：阶段划分、涉及模块、
   验收清单，登记进任务索引，形成迭代记录。
        ↓
④ 编码实现（vuque_player/）
   按 xpNN 计划在 Qt 客户端真正实现，完成后勾掉验收清单、
   回写需求文档，demo 与客户端保持逐项一致。
```

各环节产出物：

| 步骤 | 产出物 | 目录 |
|---|---|---|
| ① 需求 | 需求文档（FR/NFR 编号 + 验收标准） | `rdoc/requirements/` |
| ② 验证 | 高保真原型（可交互、可预览） | `demo/` |
| ③ 拆分 | xpNN 任务计划（阶段 + 验收清单） | `rdoc/tasks/` |
| ④ 实现 | Qt 客户端代码 + 文档回写 | `vuque_player/` |

约定：

- **新增功能一律从 ① 开始**，不允许跳过需求直接写代码；
- ② 与 ④ 的关系是「demo 先行」：交互细节在 demo 中定稿后，客户端照实现对齐；
- 迭代历史由 `rdoc/tasks/` 的 xpNN 目录沉淀（xp00 基线、xp01 播放列表、xp02 歌词模式……），完成一轮开一轮。

## 目录结构

```text
vuque/
├── vuque_player/   正式实现（桌面客户端源码）
│   ├── CMakeLists.txt        构建配置
│   ├── installer.iss         安装包脚本
│   ├── readme.md             开发指南（环境/构建/调试/打包）
│   └── src/                  源码（界面、播放核心、持久化、主题等）
├── demo/           高保真交互原型（开发前验证视觉与交互用）
│   ├── index.html
│   ├── css/style.css
│   ├── javascripts/script.js
│   └── assets/
├── rdoc/           项目文档
│   ├── requirements/         需求文档（软件应实现什么）
│   ├── architecture/         架构文档（技术栈与实现选型）
│   └── tasks/                任务清单（按 xpNN 迭代目录组织）
└── readme.md       本文件
```

## 各目录说明

### vuque_player/

Qt + libVLC 的桌面客户端正式实现。环境准备、构建、调试与打包发布的完整流程见 [vuque_player/readme.md](vuque_player/readme.md)。

### demo/

`demo/` 目录维护一份与客户端保持高保真同步的交互原型，对应 AI 开发流程的第 ② 步：在写客户端代码之前验证视觉与交互。原型已实现：播放器置顶布局、播放控制左聚、行首播放按钮与选中/播放分离、主题系统（深色/浅色/跟随系统 + 国色成套主题 + 预览色块）、播放列表管理、toast、快捷键等，与客户端行为逐项一致；下一个迭代的新需求（如 [xp03 主题系统重做](rdoc/tasks/xp03/theme-dev01.md)）会先在这里验证。

本地预览：在 `demo/` 目录起任意静态服务器（如 `python -m http.server`）打开 `index.html` 即可。

### rdoc/

- [需求文档](rdoc/requirements/vuque-player-requirements.md)：描述软件应实现什么（功能需求 + 非功能需求），不涉及技术。
- [架构文档](rdoc/architecture/vuque-player-architecture.md)：技术栈选型与实现方式。
- [任务清单](rdoc/tasks/readme.md)：按 xpNN 迭代目录组织的工作项、验收标准与迭代历史。
