#!/usr/bin/env bash
# Vuque Player - Linux x86-64 构建入口
# 状态：基础构建已就绪；原生窗口适配与 tar/deb/AppImage 打包待社区补全（见 rdoc 兼容性清单）
set -euo pipefail
cd "$(dirname "$0")/.."

echo "=== 检查依赖 ==="
command -v cmake >/dev/null || { echo "缺少 cmake"; exit 1; }
pkg-config --exists libvlc || { echo "缺少 libvlc 开发包（如 libvlc-dev）"; exit 1; }

echo "=== CMake 配置与编译 ==="
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release

echo "完成：build-release/VuquePlayer"
echo "注意：Linux 原生窗口适配与分发包尚未实现，欢迎 PR。"
