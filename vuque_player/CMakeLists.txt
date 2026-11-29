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

# Windows 官方工具链默认值；其他平台使用系统/包管理器提供的 Qt。
if(WIN32 AND NOT CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "C:/devkits/clang/Qt/6.8.3/llvm-mingw_64")
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Svg)

# libVLC 定位：
# - Windows：使用随仓库/CMake 缓存指定的最小 SDK（头文件 + 导入库）。
# - Linux/macOS：由 pkg-config 定位系统或 Homebrew 安装的 libvlc。
if(WIN32)
    set(LIBVLC_ROOT "C:/devkits/clang/libvlc-sdk" CACHE PATH "VLC SDK root")
    find_path(LIBVLC_INCLUDE_DIR
        NAMES vlc/libvlc.h
        HINTS ${LIBVLC_ROOT}/include ${LIBVLC_ROOT}/sdk/include
    )
    find_library(LIBVLC_LIBRARY
        NAMES libvlc
        HINTS ${LIBVLC_ROOT}/lib ${LIBVLC_ROOT}/sdk/lib
    )
    if(NOT LIBVLC_INCLUDE_DIR OR NOT LIBVLC_LIBRARY)
        message(FATAL_ERROR "libVLC not found. Please set LIBVLC_ROOT to the Windows libvlc SDK directory.")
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
    src/platform/Platform.cpp
    ${PLATFORM_SOURCES}
    src/resources.qrc
)

target_include_directories(VuquePlayer PRIVATE ${LIBVLC_INCLUDE_DIR})
target_link_libraries(VuquePlayer PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
    ${LIBVLC_LIBRARY}
)
