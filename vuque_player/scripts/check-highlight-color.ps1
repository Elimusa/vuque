Add-Type -AssemblyName System.Drawing
$projectRoot = Split-Path -Parent $PSScriptRoot
$dir = Join-Path $projectRoot 'tmp-theme-shots'
$themes = @(
  @('dark-tianqing','dark_tianqing'),@('dark-tenghuang','dark_tenghuang'),@('dark-fuzi','dark_fuzi'),@('dark-lixiu','dark_lixiu'),
  @('dark-falan','dark_falan'),@('dark-fahong','dark_fahong'),@('dark-tianlan','dark_tianlan'),@('dark-anjin','dark_anjin'),
  @('light-guanlv','light_guanlv'),@('light-jiangzi','light_jiangzi'),@('light-guzi','light_guzi'),@('light-huaran','light_huaran'),
  @('light-pulan','light_pulan'),@('light-xina','light_xina'),@('light-songlv','light_songlv'),@('light-zhuanhong','light_zhuanhong')
)
$fail = @()
foreach ($entry in $themes) {
  $id = $entry[0]; $file = $entry[1]
  $cpp = Get-Content (Join-Path $projectRoot "src/themes/$file.cpp") -Raw
  $accent = [regex]::Match($cpp, '--accent:#([0-9a-f]{6})').Groups[1].Value
  $ar = [Convert]::ToInt32($accent.Substring(0,2),16)
  $ag = [Convert]::ToInt32($accent.Substring(2,2),16)
  $ab = [Convert]::ToInt32($accent.Substring(4,2),16)
  $a = [System.Drawing.Bitmap]::FromFile((Join-Path $dir "$id-default.png"))
  $b = [System.Drawing.Bitmap]::FromFile((Join-Path $dir "$id-playing.png"))
  $ca = $a.GetPixel(600,320)
  $cb = $b.GetPixel(600,320)
  $dr = $cb.R - $ca.R; $dg = $cb.G - $ca.G; $db = $cb.B - $ca.B
  # 深色背景叠加强调色会变亮；浅色背景叠加强调色会变暗
  if ($id.StartsWith('light')) { $dot = $dr * ($ar - 255) + $dg * ($ag - 255) + $db * ($ab - 255) }
  else { $dot = $dr * $ar + $dg * $ag + $db * $ab }
  $ok = $dot -gt 0
  Write-Output ("{0,-16} accent=#{1} delta=({2},{3},{4}) dot={5} {6}" -f $id,$accent,$dr,$dg,$db,$dot,$(if($ok){'OK'}else{'FAIL'}))
  if (-not $ok) { $fail += $id }
  $a.Dispose(); $b.Dispose()
}
Write-Output "failures=$($fail.Count)"
