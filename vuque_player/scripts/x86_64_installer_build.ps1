<#
Vuque Player - Windows x86-64 打包脚本

用法（在 vuque_player 目录下）：
  .\scripts\x86_64_installer_build.ps1                       # 用 Qt Creator 的 Release 产物打包
  .\scripts\x86_64_installer_build.ps1 -Build                # 自动 CMake 构建 + 打包（不用开 Qt Creator）
  .\scripts\x86_64_installer_build.ps1 -Installer            # 额外生成 Inno Setup 安装包
  .\scripts\x86_64_installer_build.ps1 -Installer -Version 1.2  # 指定版本号

产物（统一放 releases/，命名区分绿色版与安装程序）：
  releases\VuquePlayerPortableX86_64_<版本>.zip      绿色版，解压即用
  releases\VuquePlayerInstallerX86_64_<版本>.exe    安装程序（-Installer 时生成）

环境路径（不设则用本机默认值，GitHub 开发者按需设置）：
  VUQUE_QT_ROOT      Qt 根目录，如 D:\Qt\6.8.3\mingw_64
  VUQUE_MINGW_BIN    MinGW 工具链 bin 目录（含 clang 与 libunwind/libc++/winpthread DLL）
  VUQUE_VLC_ROOT     VLC 安装目录（含 libvlc.dll、libvlccore.dll、plugins）
  VUQUE_LIBVLC_SDK   libVLC 最小 SDK 目录（含 include/vlc 与 lib/liblibvlc.a）
  VUQUE_CMAKE_BIN    CMake 的 bin 目录（已在 PATH 中可留空）
  VUQUE_NINJA_BIN    Ninja 所在目录（已在 PATH 中可留空）
#>
[CmdletBinding()]
param(
    [switch]$Build,
    [switch]$Installer,
    [string]$Version = "1.0"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
Set-Location $ProjectRoot

# 路径配置：环境变量优先，未设置时用本机默认值（GitHub 开发者按需修改）
$QtRoot     = if ($env:VUQUE_QT_ROOT)     { $env:VUQUE_QT_ROOT }     else { "C:\devkits\clang\Qt\6.8.3\llvm-mingw_64" }
$QtBin      = "$QtRoot\bin"
$MinGwBin   = if ($env:VUQUE_MINGW_BIN)   { $env:VUQUE_MINGW_BIN }   else { "C:\devkits\clang\Qt\Tools\llvm-mingw1706_64\bin" }
$VlcRoot    = if ($env:VUQUE_VLC_ROOT)    { $env:VUQUE_VLC_ROOT }    else { "C:\Program Files\VideoLAN\VLC" }
$VlcSdkRoot = if ($env:VUQUE_LIBVLC_SDK)  { $env:VUQUE_LIBVLC_SDK }  else { "C:\devkits\clang\libvlc-sdk" }
$CMakeBin   = if ($env:VUQUE_CMAKE_BIN)   { $env:VUQUE_CMAKE_BIN }   else { "C:\devkits\clang\CMake\bin" }
$NinjaBin   = if ($env:VUQUE_NINJA_BIN)   { $env:VUQUE_NINJA_BIN }   else { "C:\devkits\python\py313\Scripts" }

# 最终产物统一放 releases/
$releases = "releases"
if (-not (Test-Path $releases)) { New-Item -ItemType Directory -Path $releases | Out-Null }

# ---------- 1. 确定构建目录 ----------
Write-Host "=== 准备构建目录 ===" -ForegroundColor Cyan
if ($Build) {
    $env:PATH = "$CMakeBin;$MinGwBin;$NinjaBin;$env:PATH"
    $env:CC = "x86_64-w64-mingw32-clang.exe"
    $env:CXX = "x86_64-w64-mingw32-clang++.exe"

    cmake -S . -B build-release -G Ninja `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH="$QtRoot" `
        -DLIBVLC_ROOT="$VlcSdkRoot"
    if ($LASTEXITCODE -ne 0) { throw "CMake 配置失败" }

    cmake --build build-release
    if ($LASTEXITCODE -ne 0) { throw "编译失败" }

    $dst = "build-release"
} else {
    # 同时认两种构建目录：cmake 的 build-release 和 Qt Creator 的 build/Desktop_*_Release
    $candidates = @("build-release")
    $candidates += (Get-ChildItem "build" -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -like "*Release*" } | ForEach-Object { "build\$($_.Name)" })
    $dst = $candidates | Where-Object { Test-Path (Join-Path $_ "VuquePlayer.exe") } | Select-Object -First 1
    if (-not $dst) {
        throw "找不到 Release 产物。请先在 Qt Creator 中构建，或用 -Build 参数自动构建。"
    }
}
Write-Host "构建目录：$dst" -ForegroundColor Green

# ---------- 2. 组装干净的分发目录 ----------
Write-Host "=== 组装自包含分发目录 dist/ ===" -ForegroundColor Cyan
$dist = "dist"
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Path $dist | Out-Null

# 只放 exe，不带 .cmake/CMakeFiles 等构建中间产物
Copy-Item "$dst\VuquePlayer.exe" -Destination $dist -Force

# 检查清单里每一项都必须到位，缺一即失败
$required = @(
    "$VlcRoot\libvlc.dll",
    "$VlcRoot\libvlccore.dll",
    "$VlcRoot\plugins",
    "$MinGwBin\libunwind.dll",
    "$MinGwBin\libc++.dll",
    "$MinGwBin\libwinpthread-1.dll"
)
foreach ($item in $required) {
    if (-not (Test-Path $item)) { throw "缺少运行时依赖：$item" }
}

# 手动复制 Qt 运行时（llvm-mingw 工具链下 windeployqt 的 objdump 探测会失败，
# 直接从 Qt 安装目录取必要模块与插件，结果更可控）
$qtDlls = @(
    "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "Qt6Svg.dll",
    "Qt6Network.dll", "Qt6Concurrent.dll",
    "d3dcompiler_47.dll", "opengl32sw.dll"
)
foreach ($dll in $qtDlls) {
    $src = Join-Path $QtBin $dll
    if (-not (Test-Path $src)) { throw "缺少 Qt 运行时 DLL：$src" }
    Copy-Item $src -Destination $dist -Force
}
$qtPluginDirs = @("platforms", "iconengines", "imageformats", "styles", "tls", "generic")
foreach ($dir in $qtPluginDirs) {
    $src = Join-Path $QtRoot "plugins\$dir"
    if (Test-Path $src) { Copy-Item $src -Destination $dist -Recurse -Force }
}

# 复制 Clang 运行时 + libVLC DLL 和全部解码插件
Copy-Item -Path @(
    "$MinGwBin\libunwind.dll",
    "$MinGwBin\libc++.dll",
    "$MinGwBin\libwinpthread-1.dll",
    "$VlcRoot\libvlc.dll",
    "$VlcRoot\libvlccore.dll"
) -Destination $dist -Force
Copy-Item "$VlcRoot\plugins" -Destination $dist -Recurse -Force

# 完整性校验：分发目录里必须有 exe、Qt 插件、libVLC 插件
$checks = @(
    "$dist\VuquePlayer.exe",
    "$dist\Qt6Core.dll",
    "$dist\Qt6Gui.dll",
    "$dist\platforms\qwindows.dll",
    "$dist\plugins\codec",
    "$dist\plugins\demux",
    "$dist\libvlc.dll",
    "$dist\libvlccore.dll"
)
foreach ($check in $checks) {
    if (-not (Test-Path $check)) { throw "分发目录完整性校验失败，缺少：$check" }
}
Write-Host "自包含目录就绪：$dist" -ForegroundColor Green

# ---------- 3. 打绿色 ZIP ----------
Write-Host "=== 打绿色 ZIP ===" -ForegroundColor Cyan
$zip = "$releases\VuquePlayerPortableX86_64_$Version.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
# 文件可能被杀毒/索引短暂占用，重试几次；任何失败都必须让脚本非零退出。
$compressed = $false
for ($attempt = 1; $attempt -le 3 -and -not $compressed; $attempt++) {
    try {
        Compress-Archive -Path "$dist\*" -DestinationPath $zip -Force -ErrorAction Stop
        $compressed = $true
    } catch {
        if ($attempt -eq 3) { throw "绿色 ZIP 压缩失败：$($_.Exception.Message)" }
        Start-Sleep -Seconds 1
    }
}
if (-not (Test-Path $zip)) { throw "绿色 ZIP 未生成：$zip" }
Write-Host "绿色包完成：$zip（用户解压即用，无需安装 Qt/VLC/运行库）" -ForegroundColor Green

# ---------- 4. 可选：Inno Setup 安装包 ----------
if ($Installer) {
    $iscc = (Get-Command iscc -ErrorAction SilentlyContinue).Source
    if (-not $iscc) {
        $candidates = @(
            "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
            "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
            "${env:ProgramFiles(x86)}\Inno Setup 5\ISCC.exe",
            "$env:ProgramFiles\Inno Setup 5\ISCC.exe"
        )
        $iscc = $candidates | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
    }
    if (-not $iscc) {
        throw "未找到 iscc。请安装 Inno Setup 6（winget install --id JRsoftware.InnoSetup -e）后重试；若只想发布绿色版，去掉 -Installer 参数即可。"
    }
    Write-Host "=== 生成 Inno Setup 安装包 ===" -ForegroundColor Cyan
    Write-Host "iscc: $iscc" -ForegroundColor DarkGray
    $installerName = "VuquePlayerInstallerX86_64_$Version"
    $issText = Get-Content "installer.iss" -Raw -Encoding UTF8
    $issText = $issText -replace '(?m)^Source: .*$', "Source: `"dist\*`"; DestDir: `"{app}`"; Flags: ignoreversion recursesubdirs createallsubdirs"
    $issText = $issText -replace '(?m)^AppVersion=.*$', "AppVersion=$Version"
    $issText = $issText -replace '(?m)^OutputBaseFilename=.*$', "OutputBaseFilename=$installerName"
    $issText = $issText -replace '(?m)^OutputDir=.*$', "OutputDir=$releases"
    $tmpIss = "installer_build_temp.iss"
    try {
        $issText | Set-Content $tmpIss -Encoding UTF8
        & $iscc $tmpIss
        if ($LASTEXITCODE -ne 0) { throw "Inno Setup 编译失败" }
    } finally {
        Remove-Item $tmpIss -Force -ErrorAction SilentlyContinue
    }
    Write-Host "安装包完成：$releases\$installerName.exe" -ForegroundColor Green
}
