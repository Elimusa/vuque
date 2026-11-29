<#
Vuque Player - GitHub Actions Windows x86-64 构建/打包脚本

由 .github/workflows/windows-release.yml 调用，不在代码中写死任何本机路径。
所需环境变量：
  VUQUE_QT_ROOT    Qt msvc2019_64 根目录（install-qt-action 提供）
  VUQUE_VLC_ROOT   已解包的 VLC 目录（含 libvlc.dll、libvlccore.dll、plugins）
可选：
  VUQUE_VERSION    版本号，默认 1.0
#>
[CmdletBinding()]
param(
    [string]$Version = "1.0"
)

$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$RepoRoot = Split-Path -Parent $ProjectRoot

if ($env:VUQUE_VERSION) { $Version = $env:VUQUE_VERSION }
$Version = $Version -replace '^v', ''
$QtRoot = if ($env:VUQUE_QT_ROOT) { $env:VUQUE_QT_ROOT }
          elseif ($env:QT_ROOT_DIR) { $env:QT_ROOT_DIR }
          elseif ($env:Qt6_DIR) { Split-Path (Split-Path (Split-Path $env:Qt6_DIR -Parent) -Parent) -Parent }
          else { throw "缺少 VUQUE_QT_ROOT / QT_ROOT_DIR / Qt6_DIR" }
$VlcRoot = $env:VUQUE_VLC_ROOT
if (-not $VlcRoot -or -not (Test-Path $VlcRoot)) { throw "缺少 VUQUE_VLC_ROOT 或目录不存在" }

$VlcSdk = Join-Path $ProjectRoot "third_party/libvlc-sdk"
if (-not (Test-Path (Join-Path $VlcSdk "include/vlc/libvlc.h"))) { throw "缺少仓库内置 libVLC SDK：$VlcSdk" }

$BuildDir = Join-Path $ProjectRoot "build-github"
$Dist = Join-Path $ProjectRoot "dist"
$Artifacts = Join-Path $RepoRoot "artifacts"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)

foreach ($dir in @($BuildDir, $Dist, $Artifacts)) {
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    New-Item -ItemType Directory -Path $dir | Out-Null
}

# 1) 用仓库自带 .def 生成 MSVC 导入库（CI 里不需要预置私有 SDK）
$libDir = Join-Path $VlcSdk "lib"
New-Item -ItemType Directory -Path $libDir -Force | Out-Null
$importLib = Join-Path $libDir "libvlc.lib"
& lib.exe "/DEF:$(Join-Path $VlcSdk 'libvlc.def')" "/OUT:$importLib" /MACHINE:X64
if ($LASTEXITCODE -ne 0) { throw "libvlc 导入库生成失败" }

# 2) 构建（GitHub Windows runner 自带 VS 2022 + CMake）
cmake -S $ProjectRoot -B $BuildDir -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_BUILD_TYPE=Release `
    "-DCMAKE_PREFIX_PATH=$QtRoot" `
    "-DLIBVLC_ROOT=$VlcSdk"
if ($LASTEXITCODE -ne 0) { throw "CMake 配置失败" }
cmake --build $BuildDir --config Release --parallel 2
if ($LASTEXITCODE -ne 0) { throw "编译失败" }

$exe = Join-Path $BuildDir "Release/VuquePlayer.exe"
if (-not (Test-Path $exe)) { throw "找不到构建产物：$exe" }
Copy-Item $exe -Destination $Dist -Force

# 3) 组装自包含分发目录
$QtBin = Join-Path $QtRoot "bin"
foreach ($dll in @("Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "Qt6Svg.dll",
                   "Qt6Network.dll", "Qt6Concurrent.dll", "Qt6OpenGL.dll")) {
    $src = Join-Path $QtBin $dll
    if (Test-Path $src) { Copy-Item $src -Destination $Dist -Force }
}
foreach ($plugin in @("platforms", "styles", "iconengines", "imageformats", "generic", "tls")) {
    $src = Join-Path $QtRoot "plugins/$plugin"
    if (Test-Path $src) { Copy-Item $src -Destination (Join-Path $Dist "plugins/$plugin") -Recurse -Force }
}

$system32 = Join-Path $env:SystemRoot "System32"
foreach ($dll in @("vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll", "concrt140.dll")) {
    $src = Join-Path $system32 $dll
    if (Test-Path $src) { Copy-Item $src -Destination $Dist -Force }
}

foreach ($dll in @("libvlc.dll", "libvlccore.dll")) {
    $src = Join-Path $VlcRoot $dll
    if (-not (Test-Path $src)) { throw "VLC 运行时缺少：$src" }
    Copy-Item $src -Destination $Dist -Force
}
Copy-Item (Join-Path $VlcRoot "plugins") -Destination $Dist -Recurse -Force

# GPL 要求：二进制分发时随包提供许可证与源码获取说明
foreach ($doc in @("LICENSE", "THIRD_PARTY_NOTICES.md")) {
    $src = Join-Path $RepoRoot $doc
    if (-not (Test-Path $src)) { throw "缺少发布文档：$src" }
    Copy-Item $src -Destination $Dist -Force
}

# 4) 完整性校验
foreach ($check in @(
    "$Dist/VuquePlayer.exe", "$Dist/Qt6Core.dll", "$Dist/platforms/qwindows.dll",
    "$Dist/libvlc.dll", "$Dist/libvlccore.dll", "$Dist/plugins/codec",
    "$Dist/plugins/demux", "$Dist/LICENSE", "$Dist/THIRD_PARTY_NOTICES.md"
)) {
    if (-not (Test-Path $check)) { throw "分发目录缺少：$check" }
}

# 5) ZIP + SHA256
$zip = Join-Path $Artifacts "VuquePlayerPortableX86_64_$Version.zip"
Compress-Archive -Path "$Dist/*" -DestinationPath $zip -Force -ErrorAction Stop
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLowerInvariant()
$checksum = Join-Path $Artifacts "VuquePlayerPortableX86_64_$Version.zip.sha256"
[System.IO.File]::WriteAllText($checksum, "$hash  $([System.IO.Path]::GetFileName($zip))`n", $Utf8NoBom)

if ($env:GITHUB_OUTPUT) {
    [System.IO.File]::AppendAllText($env:GITHUB_OUTPUT, "zip=$zip`n", $Utf8NoBom)
    [System.IO.File]::AppendAllText($env:GITHUB_OUTPUT, "sha256=$hash`n", $Utf8NoBom)
}

Write-Host "发布包：$zip"
Write-Host "SHA256：$hash"
