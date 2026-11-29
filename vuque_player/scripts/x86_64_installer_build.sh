#!/usr/bin/env bash
# Vuque Player - Linux x86-64 构建与打包
#
# 用法（在 vuque_player 目录下）：
#   ./scripts/x86_64_installer_build.sh                    # 构建 + 自包含绿色包 tar.gz
#   ./scripts/x86_64_installer_build.sh --deb              # 额外生成依赖系统 Qt6/libVLC 的 .deb
#   ./scripts/x86_64_installer_build.sh --version 1.2      # 指定版本号
#
# 产物（统一放 releases/）：
#   releases/VuquePlayerPortableX86_64_<版本>.tar.gz      绿色版，解压后 ./VuquePlayer.sh 启动
#   releases/VuquePlayerDebianX86_64_<版本>.deb           deb 包（--deb 时生成）
#
# 依赖：cmake、pkg-config、libvlc-dev、Qt6 开发包（apt install qt6-base-dev qt6-svg-dev）
# 说明：绿色包自包含 Qt 运行库、libVLC 及全部解码插件（依赖闭包收集），
#       用户机器无需预装 Qt/VLC；AppImage 打包暂未做（需 linuxdeploy，后续可加）。
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION="1.0"
DO_DEB=0
while [ $# -gt 0 ]; do
    case "$1" in
        --deb)     DO_DEB=1 ;;
        --version) VERSION="${2:?缺少版本号}"; shift ;;
        *) echo "未知参数：$1"; exit 1 ;;
    esac
    shift
done

mkdir -p releases

echo "=== 检查依赖 ==="
command -v cmake      >/dev/null || { echo "缺少 cmake"; exit 1; }
command -v pkg-config >/dev/null || { echo "缺少 pkg-config"; exit 1; }
pkg-config --exists libvlc || { echo "缺少 libvlc 开发包（如 libvlc-dev）"; exit 1; }

echo "=== CMake 配置与编译 ==="
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
BIN="build-release/VuquePlayer"
[ -f "$BIN" ] || { echo "编译产物不存在：$BIN"; exit 1; }

# ---------- 1. 定位 Qt 运行库（从 CMake 缓存取，不依赖 qmake） ----------
QT6CORE_DIR=$(sed -n 's/^Qt6Core_DIR[^=]*=//p' build-release/CMakeCache.txt | head -n1 | tr -d '"')
[ -n "$QT6CORE_DIR" ] || { echo "无法从 CMake 缓存定位 Qt6，请确认构建成功"; exit 1; }
QT_LIB_DIR=$(dirname "$(dirname "$QT6CORE_DIR")")
QT_PLUGINS_DIR=""
for cand in "$QT_LIB_DIR/qt6/plugins" "$QT_LIB_DIR/plugins" "$(dirname "$QT_LIB_DIR")/plugins"; do
    if [ -d "$cand" ]; then QT_PLUGINS_DIR="$cand"; break; fi
done
[ -n "$QT_PLUGINS_DIR" ] || { echo "未找到 Qt 插件目录（尝试过 $QT_LIB_DIR 下常见位置）"; exit 1; }
echo "Qt 库目录：$QT_LIB_DIR"
echo "Qt 插件目录：$QT_PLUGINS_DIR"

# ---------- 2. 定位 libVLC 运行时 ----------
LIBVLC_SO=$(ldd "$BIN" | awk '/libvlc\.so/{print $3}' | head -n1)
[ -n "$LIBVLC_SO" ] || { echo "二进制未链接 libvlc"; exit 1; }
VLC_LIB_DIR=$(dirname "$LIBVLC_SO")
VLC_PLUGINS_SRC=$(pkg-config --variable=pluginsdir vlc 2>/dev/null || true)
[ -n "$VLC_PLUGINS_SRC" ] || VLC_PLUGINS_SRC="$VLC_LIB_DIR/vlc/plugins"
[ -d "$VLC_PLUGINS_SRC" ] || { echo "未找到 VLC 插件目录：$VLC_PLUGINS_SRC"; exit 1; }
VLC_SHARE_SRC="/usr/share/vlc"
echo "libVLC：$LIBVLC_SO"
echo "VLC 插件：$VLC_PLUGINS_SRC"

# ---------- 3. 组装自包含分发目录 dist/ ----------
echo "=== 组装自包含分发目录 dist/ ==="
rm -rf dist
mkdir -p dist/libs dist/vlc
cp "$BIN" dist/VuquePlayer

# 依赖闭包收集：把非系统基础库（Qt/VLC/ffmpeg 等）连同其依赖全部打进 libs/
# 黑名单为任何桌面发行版都自带的基础库（glibc/X11/GL/wayland/dbus/glib 家族），
# 与 linuxdeployqt 的排除策略一致，避免体积失控。
EXCLUDE_DEP='libc\.so|libm\.so|ld-linux|libpthread|libdl\.|librt\.|libresolv|libnsl|libgcc_s|libstdc\+\+|libX11|libxcb|libXau|libXdmcp|libXrender|libXi\.|libXcursor|libXfixes|libXrandr|libXext|libXinerama|libICE|libSM|libGL|libEGL|libGLdispatch|libGLX|libwayland|libdbus|libglib|libgobject|libgio|libgmodule|libpcre|libffi|libmount|libselinux|libz\.|libexpat|libuuid'

declare -A BUNDLED
bundle_closure() {
    local src="$1" dep name
    while read -r dep; do
        [ -n "$dep" ] || continue
        case "$dep" in *$EXCLUDE_DEP*) continue ;; esac
        name=$(basename "$dep")
        [ -n "${BUNDLED[$name]:-}" ] && continue
        BUNDLED[$name]=1
        cp -L "$dep" "dist/libs/$name"
        bundle_closure "dist/libs/$name"
    done < <(ldd "$src" 2>/dev/null | awk '/=> \//{print $3}')
}
bundle_closure "$BIN"

# Qt 插件（与 Windows 脚本同一份插件清单）
for dir in platforms iconengines imageformats styles tls generic networkinformation; do
    [ -d "$QT_PLUGINS_DIR/$dir" ] && cp -r "$QT_PLUGINS_DIR/$dir" "dist/plugins/$dir"
done
while read -r p; do bundle_closure "$p"; done < <(find dist/plugins -name '*.so' 2>/dev/null)

# VLC 全部解码插件 + lua/数据文件
cp -r "$VLC_PLUGINS_SRC" dist/vlc/plugins
while read -r p; do bundle_closure "$p"; done < <(find dist/vlc/plugins -type f 2>/dev/null)
[ -d "$VLC_SHARE_SRC" ] && cp -r "$VLC_SHARE_SRC" dist/vlc/share

# 启动器：注入库与插件搜索路径
cat > dist/VuquePlayer.sh <<'EOF'
#!/bin/sh
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export LD_LIBRARY_PATH="$HERE/libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/plugins"
export VLC_PLUGIN_PATH="$HERE/vlc/plugins"
[ -d "$HERE/vlc/share" ] && export VLC_DATA_PATH="$HERE/vlc/share"
exec "$HERE/VuquePlayer" "$@"
EOF
chmod +x dist/VuquePlayer.sh dist/VuquePlayer

# ---------- 4. 完整性校验 ----------
for item in dist/VuquePlayer dist/VuquePlayer.sh \
            dist/libs/Qt6Core.so.6 dist/libs/Qt6Widgets.so.6 \
            dist/libs/libvlc.so.5 dist/vlc/plugins \
            dist/plugins/platforms; do
    ls "$item" >/dev/null 2>&1 || { echo "分发目录完整性校验失败，缺少：$item"; exit 1; }
done
find dist/plugins/platforms -name '*.so' | grep -q . || { echo "缺少平台插件（libqxcb/libqwayland）"; exit 1; }
find dist/vlc/plugins -name '*.so' | grep -q . || { echo "VLC 插件拷贝失败"; exit 1; }
echo "自包含目录就绪：dist"

# ---------- 5. 打绿色 tar.gz ----------
echo "=== 打绿色 tar.gz ==="
tar -C dist -czf "releases/VuquePlayerPortableX86_64_$VERSION.tar.gz" .
echo "绿色包完成：releases/VuquePlayerPortableX86_64_$VERSION.tar.gz"

# ---------- 6. 可选：deb 包（依赖系统 Qt6/libVLC） ----------
if [ "$DO_DEB" = 1 ]; then
    command -v dpkg-deb >/dev/null || { echo "缺少 dpkg-deb（仅 Debian/Ubuntu 可用）"; exit 1; }
    echo "=== 生成 deb 包 ==="
    stage=$(mktemp -d)
    install -D -m755 "$BIN" "$stage/usr/bin/VuquePlayer"
    install -D -m644 src/resources/vuque_player-ico.svg \
        "$stage/usr/share/icons/hicolor/scalable/apps/vuque-player.svg"
    mkdir -p "$stage/usr/share/applications"
    cat > "$stage/usr/share/applications/vuque-player.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Vuque Player
GenericName=Media Player
Exec=VuquePlayer
Icon=vuque-player
Categories=AudioVideo;Video;Player;
EOF
    mkdir -p "$stage/DEBIAN"
    cat > "$stage/DEBIAN/control" <<EOF
Package: vuque-player
Version: $VERSION
Architecture: amd64
Maintainer: Vuque Player Team
Depends: libqt6widgets6 | libqt6widgets6t64, libqt6svg6 | libqt6svg6t64, libvlc5
Description: Vuque Player - 基于 Qt6/libVLC 的跨平台视频播放器
EOF
    dpkg-deb --build --root-owner-group "$stage" \
        "releases/VuquePlayerDebianX86_64_$VERSION.deb"
    rm -rf "$stage"
    echo "deb 完成：releases/VuquePlayerDebianX86_64_$VERSION.deb"
fi

echo "全部完成，产物位于 releases/"
