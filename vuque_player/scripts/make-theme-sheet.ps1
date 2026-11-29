param(
  [Parameter(Mandatory=$true)][string]$ThemeId,
  [Parameter(Mandatory=$true)][string]$InDir,
  [Parameter(Mandatory=$true)][string]$OutFile
)
Add-Type -AssemblyName System.Drawing

$states = @('default','hover_row','selected','playing','focus','hover_add','hover_settings')
$labels = @('默认','行悬停','行选中','播放态','聚焦态','添加按钮悬停','设置按钮悬停')
$cols = 3
$cellW = 620
$cellH = 430
$rows = [Math]::Ceiling($states.Count / $cols)
$sheet = New-Object System.Drawing.Bitmap ($cols * $cellW), ($rows * $cellH)
$g = [System.Drawing.Graphics]::FromImage($sheet)
$g.Clear([System.Drawing.Color]::FromArgb(30,30,30))
$font = New-Object System.Drawing.Font('Microsoft YaHei', 18, [System.Drawing.FontStyle]::Bold)
$brush = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,255,255))
$bg = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(180,0,0,0))

for ($i = 0; $i -lt $states.Count; $i++) {
  $path = Join-Path $InDir "$ThemeId-$($states[$i]).png"
  if (-not (Test-Path $path)) { continue }
  $src = [System.Drawing.Image]::FromFile($path)
  $x = ($i % $cols) * $cellW
  $y = [Math]::Floor($i / $cols) * $cellH
  $g.DrawImage($src, $x, $y, $cellW, [int]($src.Height * $cellW / $src.Width))
  $g.FillRectangle($bg, $x, $y, $cellW, 34)
  $g.DrawString($labels[$i], $font, $brush, $x + 10, $y + 4)
  $src.Dispose()
}
$sheet.Save($OutFile, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $sheet.Dispose(); $font.Dispose(); $brush.Dispose(); $bg.Dispose()
Write-Output "sheet: $OutFile"
