#!/usr/bin/env bash
# Vuque Player - macOS 构建与打包（.app + DMG，适配 Apple Silicon 与 Intel）
#
# 用法（在 vuque_player 目录下）：
#   ./scripts/arm64_installer_build.sh                     # 构建 + 打 DMG
#   ./scripts/arm64_installer_build.sh --version 1.2       # 指定版本号
#
# 环境变量（不设则自动探测）：
#   VUQUE_QT_ROOT   Qt 根目录（含 bin/macdeployqt），如 $(brew --prefix qt)
#   VUQUE_VLC_ROOT  VLC 运行库根目录（含 libvlc*.dylib 与 plugins/），
#                   如 /Applications/VLC.app/Contents/MacOS
#
# 依赖：cmake、Qt6（brew install qt）、VLC（brew install --cask vlc）
# 产物：releases/VuquePlayerPortableArm64_<版本>.dmg
#
# 说明：未公证（notarize）的 app 首次打开需右键 -> 打开；接入 GitHub Actions
#       后可补充 Apple Developer ID 签名与公证流程。
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION="1.0"
while [ $# -gt 0 ]; do
    case "$1" in
        --version) VERSION="${2:?缺少版本号}"; shift ;;
        *) echo "未知参数：$1"; exit 1 ;;
    esac
    shift
done

mkdir -p releases

echo "=== 检查依赖 ==="
command -v cmake >/dev/null || { echo "缺少 cmake（brew install cmake）"; exit 1; }

# Qt：环境变量优先，其次 Homebrew
QT_ROOT="${VUQUE_QT_ROOT:-}"
if [ -z "$QT_ROOT" ] && command -v brew >/dev/null 2>&1; then
    QT_ROOT=$(brew --prefix qt 2>/dev/null || true)
fi
[ -n "$QT_ROOT" ] && [ -x "$QT_ROOT/bin/macdeployqt" ] \
    || { echo "未找到 Qt/macdeployqt，请 brew install qt 或设置 VUQUE_QT_ROOT"; exit 1; }
echo "Qt：$QT_ROOT"

# VLC 运行库：Homebrew 的 vlc 是 cask，装在 /Applications/VLC.app
VLC_ROOT="${VUQUE_VLC_ROOT:-}"
if [ -z "$VLC_ROOT" ]; then
    BREW_PREFIX=$(brew --prefix 2>/dev/null || echo /opt/homebrew)
    for cand in "/Applications/VLC.app/Contents/MacOS" \
                "$BREW_PREFIX/opt/vlc/lib" \
                "/usr/local/opt/vlc/lib"; do
        if [ -d "$cand/plugins" ]; then VLC_ROOT="$cand"; break; fi
    done
fi
[ -n "$VLC_ROOT" ] || { echo "未找到 VLC 运行库，请 brew install --cask vlc 或设置 VUQUE_VLC_ROOT"; exit 1; }
# VLC.app 的 dylib 在 MacOS/lib 子目录；Homebrew 则直接在 lib/ 下
if ls "$VLC_ROOT/lib"/libvlc*.dylib >/dev/null 2>&1; then
    VLC_LIBS_DIR="$VLC_ROOT/lib"
else
    VLC_LIBS_DIR="$VLC_ROOT"
fi
VLC_PLUGINS_SRC="$VLC_ROOT/plugins"
[ -d "$VLC_PLUGINS_SRC" ] || VLC_PLUGINS_SRC="$VLC_ROOT/vlc/plugins"
[ -d "$VLC_PLUGINS_SRC" ] || { echo "未找到 VLC 插件目录（在 $VLC_ROOT 下）"; exit 1; }
echo "VLC 运行库：$VLC_LIBS_DIR"
echo "VLC 插件：$VLC_PLUGINS_SRC"

echo "=== CMake 配置与编译 ==="
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build build-release
BIN="build-release/VuquePlayer"
[ -f "$BIN" ] || { echo "编译产物不存在：$BIN"; exit 1; }

# ---------- 1. 组装 .app bundle ----------
echo "=== 组装 VuquePlayer.app ==="
rm -rf dist
APP="dist/VuquePlayer.app"
mkdir -p "$APP/Contents/MacOS/lib" "$APP/Contents/Resources"
cp "$BIN" "$APP/Contents/MacOS/"

# VLC 自带的全部 dylib（VLC.app 的 lib/ 下还有解码辅助库，一并收编）
for f in "$VLC_LIBS_DIR"/*.dylib; do
    [ -e "$f" ] || continue
    cp -L "$f" "$APP/Contents/MacOS/lib/$(basename "$f")"
done
cp -R "$VLC_PLUGINS_SRC" "$APP/Contents/MacOS/plugins"

# Info.plist（无自定义 icns，暂用系统默认图标）
cat > "$APP/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>VuquePlayer</string>
    <key>CFBundleDisplayName</key><string>Vuque Player</string>
    <key>CFBundleExecutable</key><string>VuquePlayer</string>
    <key>CFBundleIdentifier</key><string>com.vuque.player</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
    <key>CFBundleShortVersionString</key><string>$VERSION</string>
    <key>CFBundleVersion</key><string>$VERSION</string>
    <key>LSMinimumSystemVersion</key><string>11.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
EOF

# ---------- 2. macdeployqt 收编 Qt 框架 ----------
"$QT_ROOT/bin/macdeployqt" "$APP"

# ---------- 3. 修复 VLC dylib 引用 ----------
# 注意：macOS 自带 bash 3.2，不能用 declare -A，用空格串做集合
OUR_LIBS=" "
lib_have() { case "$OUR_LIBS" in *" $1 "*) return 0 ;; *) return 1 ;; esac; }
lib_add()  { OUR_LIBS="$OUR_LIBS$1 "; }

for f in "$APP/Contents/MacOS/lib"/*.dylib; do
    lib_add "$(basename "$f")"
done

# 补收插件的非系统依赖（Homebrew 源的插件会引用 Cellar 里的库）
bundle_extra() {
    local img="$1" ref base
    while read -r ref; do
        case "$ref" in
            /usr/lib/*|/System/*|@rpath/*|@loader_path/*|@executable_path/*) continue ;;
        esac
        base=$(basename "$ref")
        lib_have "$base" && continue
        lib_add "$base"
        cp -L "$ref" "$APP/Contents/MacOS/lib/$base"
        bundle_extra "$APP/Contents/MacOS/lib/$base"
    done < <(otool -L "$img" 2>/dev/null | awk 'NR>1 {print $1}')
}
bundle_extra "$APP/Contents/MacOS/VuquePlayer"
while read -r p; do bundle_extra "$p"; done < <(find "$APP/Contents/MacOS/plugins" -name '*.dylib')

# 统一 id 与引用：所有我们打包的库都变成 @rpath/<基名>
for f in "$APP/Contents/MacOS/lib"/*.dylib; do
    install_name_tool -id "@rpath/$(basename "$f")" "$f"
done
fix_refs() {
    local img="$1" ref base
    while read -r ref; do
        base=$(basename "$ref")
        lib_have "$base" || continue
        case "$ref" in @rpath/*) continue ;; esac
        install_name_tool -change "$ref" "@rpath/$base" "$img"
    done < <(otool -L "$img" 2>/dev/null | awk 'NR>1 {print $1}')
}
fix_refs "$APP/Contents/MacOS/VuquePlayer"
for f in "$APP/Contents/MacOS/lib"/*.dylib; do fix_refs "$f"; done
while read -r p; do fix_refs "$p"; done < <(find "$APP/Contents/MacOS/plugins" -name '*.dylib')

# 主程序与 VLC 库追加 @executable_path/lib 搜索路径（主程序 rpath 全局生效）
add_rpath() {
    otool -l "$1" | grep -q "path $2\$" || install_name_tool -add_rpath "$2" "$1"
}
add_rpath "$APP/Contents/MacOS/VuquePlayer" "@executable_path/lib"
for f in "$APP/Contents/MacOS/lib"/libvlc*.dylib "$APP/Contents/MacOS/lib"/libvlccore*.dylib; do
    [ -e "$f" ] && add_rpath "$f" "@executable_path/lib"
done

# ---------- 4. ad-hoc 签名（Apple Silicon 无签名无法运行） ----------
echo "=== ad-hoc 签名 ==="
codesign --force --deep --sign - "$APP"

# ---------- 5. 完整性校验 ----------
for item in "$APP/Contents/Info.plist" \
            "$APP/Contents/MacOS/VuquePlayer" \
            "$APP/Contents/Frameworks/Qt6Widgets.framework" \
            "$APP/Contents/MacOS/lib" \
            "$APP/Contents/MacOS/plugins/codec"; do
    ls "$item" >/dev/null 2>&1 || { echo "分发目录完整性校验失败，缺少：$item"; exit 1; }
done
find "$APP/Contents/MacOS/lib" -name 'libvlc*.dylib' | grep -q . || { echo "缺少 libvlc dylib"; exit 1; }
echo "自包含 app 就绪：$APP"

# ---------- 6. 打 DMG ----------
echo "=== 打 DMG ==="
hdiutil create -volname "Vuque Player $VERSION" -srcfolder dist -ov -format UDZO \
    "releases/VuquePlayerPortableArm64_$VERSION.dmg"
echo "DMG 完成：releases/VuquePlayerPortableArm64_$VERSION.dmg"
echo "全部完成，产物位于 releases/（未公证，首次打开请右键 -> 打开）"
