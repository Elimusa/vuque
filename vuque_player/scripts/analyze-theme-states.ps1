param(
  [Parameter(Mandatory=$true)][string]$ThemeId,
  [Parameter(Mandatory=$true)][string]$InDir
)
Add-Type -AssemblyName System.Drawing

function DiffCount([string]$a, [string]$b, [int]$x, [int]$y, [int]$w, [int]$h) {
  $ba = New-Object System.Drawing.Bitmap $a
  $bb = New-Object System.Drawing.Bitmap $b
  $n = 0
  for ($i = $x; $i -lt [Math]::Min($x + $w, $ba.Width); $i++) {
    for ($j = $y; $j -lt [Math]::Min($y + $h, $ba.Height); $j++) {
      $pa = $ba.GetPixel($i, $j)
      $pb = $bb.GetPixel($i, $j)
      if ([Math]::Abs($pa.R - $pb.R) + [Math]::Abs($pa.G - $pb.G) + [Math]::Abs($pa.B - $pb.B) -gt 8) { $n++ }
    }
  }
  $ba.Dispose(); $bb.Dispose()
  return $n
}

$p = { param($s) Join-Path $InDir "$ThemeId-$s.png" }
$def = & $p 'default'
$checks = @(
  @{ name='行悬停';    a=$def;                  b=(& $p 'hover_row');      x=245; y=280; w=980; h=80 },
  @{ name='行选中';    a=$def;                  b=(& $p 'selected');       x=245; y=280; w=980; h=80 },
  @{ name='播放高亮';  a=(& $p 'selected');     b=(& $p 'playing');        x=245; y=280; w=980; h=80 },
  @{ name='播放封面';  a=$def;                  b=(& $p 'playing');        x=250; y=35;  w=120; h=70 },
  @{ name='聚焦态';    a=$def;                  b=(& $p 'focus');          x=0;   y=0;   w=1240; h=820 },
  @{ name='添加按钮悬停'; a=$def;               b=(& $p 'hover_add');      x=10;  y=700; w=215; h=50 },
  @{ name='设置按钮悬停'; a=$def;               b=(& $p 'hover_settings'); x=10;  y=765; w=90;  h=45 }
)
$results = @()
foreach ($c in $checks) {
  if (-not (Test-Path $c.a) -or -not (Test-Path $c.b)) { continue }
  $n = DiffCount $c.a $c.b $c.x $c.y $c.w $c.h
  $ok = $n -ge 40
  $results += [pscustomobject]@{ 主题=$ThemeId; 状态=$c.name; 差异像素=$n; 通过=$ok }
  Write-Output ("{0,-16} {1,-14} {2,8} {3}" -f $ThemeId, $c.name, $n, $(if ($ok) {'OK'} else {'FAIL'}))
}
return $results
