cmake_minimum_required(VERSION 3.16)
project(VuquePlayer LANGUAGES CXX)

# Windows 资源文件只在 Windows 平台启用；Linux/macOS 不依赖 RC 编译器。
if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# 不写入任何本机绝对路径：Qt 由 CMAKE_PREFIX_PATH 或 VUQUE_QT_ROOT 指定（GitHub Actions 会设置后者）。
if(WIN32 AND NOT CMAKE_PREFIX_PATH AND DEFINED ENV{VUQUE_QT_ROOT})
    set(CMAKE_PREFIX_PATH "$ENV{VUQUE_QT_ROOT}")
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Svg)

# libVLC 定位：
# - Windows：由 LIBVLC_ROOT / VUQUE_LIBVLC_SDK 指向最小 SDK（头文件 + 导入库）。
#   仓库自带 third_party/libvlc-sdk，CI 直接用它生成 MSVC 导入库。
# - Linux/macOS：由 pkg-config 定位系统或 Homebrew 安装的 libvlc。
set(LIBVLC_ROOT "$ENV{VUQUE_LIBVLC_SDK}" CACHE PATH "VLC SDK root")
if(WIN32)
    if(LIBVLC_ROOT)
        set(_vlc_include_hints ${LIBVLC_ROOT}/include ${LIBVLC_ROOT}/sdk/include)
        set(_vlc_library_hints ${LIBVLC_ROOT}/lib ${LIBVLC_ROOT}/sdk/lib)
    endif()
    find_path(LIBVLC_INCLUDE_DIR
        NAMES vlc/libvlc.h
        HINTS ${_vlc_include_hints}
    )
    find_library(LIBVLC_LIBRARY
        NAMES libvlc
        HINTS ${_vlc_library_hints}
    )
    if(NOT LIBVLC_INCLUDE_DIR OR NOT LIBVLC_LIBRARY)
        message(FATAL_ERROR "libVLC not found. Set LIBVLC_ROOT or VUQUE_LIBVLC_SDK to a libvlc SDK directory (see third_party/libvlc-sdk).")
    endif()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBVLC REQUIRED libvlc)
    set(LIBVLC_INCLUDE_DIR ${LIBVLC_INCLUDE_DIRS})
    find_library(LIBVLC_LIBRARY
        NAMES vlc
        HINTS ${LIBVLC_LIBRARY_DIRS}
    )
    if(NOT LIBVLC_LIBRARY)
        message(FATAL_ERROR "libVLC not found. Install libvlc development package (or Homebrew vlc on macOS).")
    endif()
endif()

# 平台兼容层：功能层只包含 Platform.h，不直接接触各系统 SDK。
set(PLATFORM_SOURCES)
if(WIN32)
    list(APPEND PLATFORM_SOURCES
        src/platform/Platform_win.cpp
        src/VuquePlayer.rc
    )
elseif(APPLE)
    list(APPEND PLATFORM_SOURCES src/platform/Platform_mac.cpp)
else()
    list(APPEND PLATFORM_SOURCES src/platform/Platform_linux.cpp)
endif()

add_executable(VuquePlayer
    src/main.cpp
    src/PlayerCore.cpp
    src/MainWindow.cpp
    src/Icons.cpp
    src/CustomWidgets.cpp
    src/AppStorage.cpp
    src/Theme.cpp
    src/themes/ThemeData.cpp
    src/themes/registry.cpp
    src/themes/dark_tianqing.cpp
    src/themes/dark_tenghuang.cpp
    src/themes/dark_fuzi.cpp
    src/themes/dark_lixiu.cpp
    src/themes/dark_falan.cpp
    src/themes/dark_fahong.cpp
    src/themes/dark_tianlan.cpp
    src/themes/dark_anjin.cpp
    src/themes/light_guanlv.cpp
    src/themes/light_jiangzi.cpp
    src/themes/light_guzi.cpp
    src/themes/light_huaran.cpp
    src/themes/light_pulan.cpp
    src/themes/light_xina.cpp
    src/themes/light_songlv.cpp
    src/themes/light_zhuanhong.cpp
    src/platform/Platform.cpp
    ${PLATFORM_SOURCES}
    src/resources.qrc
)

# Qt Widgets 是 GUI 应用：Windows 使用 GUI 子系统，避免启动时弹出控制台窗口。
# 此属性只对 Windows 生效，不影响 Linux/macOS 的跨平台构建。
if(WIN32)
    set_target_properties(VuquePlayer PROPERTIES WIN32_EXECUTABLE ON)
endif()

target_include_directories(VuquePlayer PRIVATE ${LIBVLC_INCLUDE_DIR})
target_link_libraries(VuquePlayer PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
    ${LIBVLC_LIBRARY}
)
