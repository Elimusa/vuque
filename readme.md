# Vuque Player

桌面端本地音乐播放器：导入本地音乐文件夹建立曲库索引，提供列表浏览、搜索、播放控制、歌曲详情与歌词，支持深色/浅色主题 × 6 种强调色。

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

`demo/` 目录维护一份与客户端保持高保真同步的交互原型，用于在开发实现之前验证视觉与交互。原型已实现：播放器置顶布局、播放控制左聚、详情/列表切换按钮置顶、深浅色主题与 6 强调色、toast、快捷键等，与客户端行为逐项一致；此外原型还包含「播放列表聚合目录」等已验证但客户端尚未实现的需求（见 [任务清单 xp01](rdoc/tasks/xp01/sync-playlist-model.md)）。

本地预览：在 `demo/` 目录起任意静态服务器（如 `python -m http.server`）打开 `index.html` 即可。

### rdoc/

- [需求文档](rdoc/requirements/vuque-player-requirements.md)：描述软件应实现什么（功能需求 + 非功能需求），不涉及技术。
- [架构文档](rdoc/architecture/vuque-player-architecture.md)：技术栈选型与实现方式。
- [任务清单](rdoc/tasks/readme.md)：按 xpNN 迭代目录组织的工作项、验收标准与迭代历史。
