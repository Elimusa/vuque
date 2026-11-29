param(
  [Parameter(Mandatory=$true)][string]$ThemeId,
  [Parameter(Mandatory=$true)][ValidateSet('dark','light')][string]$Mode,
  [Parameter(Mandatory=$true)][string]$OutDir,
  [switch]$KeepConfig
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class ThemeCapture {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr handle, int x, int y, int w, int ht, bool repaint);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint data, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
}
"@

$cfgPath = Join-Path $env:APPDATA 'vuque\config.json'
$original = $null
if (Test-Path $cfgPath) { $original = Get-Content $cfgPath -Raw }
try {
  if (Test-Path $cfgPath) {
    $cfg = Get-Content $cfgPath -Raw | ConvertFrom-Json
  } else {
    $cfg = [ordered]@{}
  }
  $cfg | Add-Member -NotePropertyName themeMode -NotePropertyValue $Mode -Force
  if ($Mode -eq 'dark') { $cfg | Add-Member -NotePropertyName themeDark -NotePropertyValue $ThemeId -Force }
  else { $cfg | Add-Member -NotePropertyName themeLight -NotePropertyValue $ThemeId -Force }
  $cfg.PSObject.Properties.Remove('theme')
  $cfg.PSObject.Properties.Remove('accent')
  ($cfg | ConvertTo-Json -Depth 6) | Set-Content $cfgPath -Encoding UTF8

  $projectRoot = Split-Path -Parent $PSScriptRoot
  $env:PATH = (Join-Path $projectRoot 'dist') + ';' + $env:PATH
  if ($env:VUQUE_QT_ROOT) {
    $env:PATH = (Join-Path $env:VUQUE_QT_ROOT 'bin') + ';' + $env:PATH
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = Join-Path $env:VUQUE_QT_ROOT 'plugins/platforms'
  }
  $proc = Start-Process -FilePath (Join-Path $projectRoot 'build-release/VuquePlayer.exe') -PassThru
  Start-Sleep -Seconds 4
  if ($proc.HasExited) { throw "客户端启动失败: $ThemeId" }
  $proc.Refresh()
  [ThemeCapture]::MoveWindow($proc.MainWindowHandle, 50, 50, 1240, 820, $true) | Out-Null
  Start-Sleep -Milliseconds 800
  $rect = New-Object ThemeCapture+RECT
  [ThemeCapture]::GetWindowRect($proc.MainWindowHandle, [ref]$rect) | Out-Null
  Write-Output "window rect: $($rect.Left),$($rect.Top),$($rect.Right),$($rect.Bottom)"
  $ws = New-Object -ComObject WScript.Shell
  $ws.AppActivate($proc.Id) | Out-Null
  Start-Sleep -Milliseconds 500

  function Shot([string]$name) {
    $bmp = New-Object System.Drawing.Bitmap 1240, 820
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen((New-Object System.Drawing.Point(50,50)), [System.Drawing.Point]::Empty, (New-Object System.Drawing.Size(1240,820)))
    $bmp.Save((Join-Path $OutDir "$ThemeId-$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
  }
  function Click([int]$x, [int]$y) {
    Write-Output "click at $x,$y"
    [ThemeCapture]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 200
    [ThemeCapture]::mouse_event(0x0002,0,0,0,[UIntPtr]::Zero)
    [ThemeCapture]::mouse_event(0x0004,0,0,0,[UIntPtr]::Zero)
  }

  New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
  [ThemeCapture]::SetCursorPos(5, 5) | Out-Null
  Start-Sleep -Milliseconds 400
  Shot 'default'

  # 表格行悬停（第 5 行数据）：微移动确保 Qt 收到 MouseMove
  [ThemeCapture]::SetCursorPos(650, 50 + 330) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(652, 50 + 332) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(650, 50 + 330) | Out-Null
  Start-Sleep -Milliseconds 600
  Shot 'hover_row'

  # 单击选中该行
  Click 650 (50 + 330)
  Start-Sleep -Milliseconds 500
  Shot 'selected'

  # 双击进入播放态
  [ThemeCapture]::SetCursorPos(650, 50 + 330) | Out-Null
  [ThemeCapture]::mouse_event(0x0002,0,0,0,[UIntPtr]::Zero)
  [ThemeCapture]::mouse_event(0x0004,0,0,0,[UIntPtr]::Zero)
  Start-Sleep -Milliseconds 100
  [ThemeCapture]::mouse_event(0x0002,0,0,0,[UIntPtr]::Zero)
  [ThemeCapture]::mouse_event(0x0004,0,0,0,[UIntPtr]::Zero)
  Start-Sleep -Seconds 2
  Shot 'playing'

  # 聚焦态：移开鼠标后 Tab
  [ThemeCapture]::SetCursorPos(5, 5) | Out-Null
  Start-Sleep -Milliseconds 300
  $ws.AppActivate($proc.Id) | Out-Null
  [ThemeCapture]::keybd_event(0x09, 0, 0, [UIntPtr]::Zero)
  [ThemeCapture]::keybd_event(0x09, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 500
  Shot 'focus'

  # 按钮悬停（新建播放列表）
  [ThemeCapture]::SetCursorPos(50 + 50, 50 + 720) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(50 + 52, 50 + 722) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(50 + 50, 50 + 720) | Out-Null
  Start-Sleep -Milliseconds 600
  Shot 'hover_add'

  # 按钮悬停（设置）
  [ThemeCapture]::SetCursorPos(50 + 50, 50 + 783) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(50 + 52, 50 + 785) | Out-Null
  Start-Sleep -Milliseconds 150
  [ThemeCapture]::SetCursorPos(50 + 50, 50 + 783) | Out-Null
  Start-Sleep -Milliseconds 600
  Shot 'hover_settings'

  if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force }
  Start-Sleep -Milliseconds 500
  Write-Output "captured $ThemeId"
}
finally {
  if (-not $KeepConfig) {
    if ($null -ne $original) { Set-Content $cfgPath $original -Encoding UTF8 }
    elseif (Test-Path $cfgPath) { Remove-Item $cfgPath -Force }
  }
}
