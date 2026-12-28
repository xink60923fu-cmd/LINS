@echo off
setlocal DisableDelayedExpansion
color 0A
title DaVinci Resolve - Patch Calculator
set "PATCH_CALC_FILE=%~f0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -STA -Command "$ErrorActionPreference='Stop'; $src=[IO.File]::ReadAllText($env:PATCH_CALC_FILE,[Text.Encoding]::UTF8); & ([scriptblock]::Create(($src -split '#--POWERSHELL--',3)[2]))"
if errorlevel 1 pause
exit /b
#--POWERSHELL--
$ci = [Globalization.CultureInfo]::InvariantCulture
$Host.UI.RawUI.ForegroundColor = 'Green'
$Host.UI.RawUI.BackgroundColor = 'Black'
function Read-Value($label, $zoom, $fallback = $null) {
    while ($true) {
        $s = (Read-Host "  $label").Trim()
        if ($s -eq '' -and $null -ne $fallback) { return $fallback }
        $n = 0.0
        if ($s -match '^[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)$' -and [double]::TryParse($s,[Globalization.NumberStyles]::Float,$ci,[ref]$n)) {
            if (!$zoom -or $n -ne 0) { return $n }
        }
        Write-Host '  请输入有效数字，小数点用 . ，缩放不能为零。'
    }
}
function Format-Value([double]$v, [int]$digits) {
    if ($v -eq 0) { $v = 0.0 }
    return $v.ToString("F$digits",$ci)
}
$labels = @('缩放 X','缩放 Y','位置 X','位置 Y')

function Read-Size($label,$default) {
    while ($true) {
        $str = (Read-Host "  $label [回车 $default]").Trim()
        if (!$str) { $str = $default }
        if ($str -match '^([1-9][0-9]{0,5})(?:\s*[xX×*]\s*|\s+)([1-9][0-9]{0,5})$') {
            return ([double]$Matches[1]),([double]$Matches[2])
        }
        Write-Host '  按宽x高输入，例如 3840x2160。'
    }
}
function Read-Mode($label,$from,$to) {
    if ($from[0] -eq $to[0] -and $from[1] -eq $to[1]) { return 1 }
    while ($true) {
        $v = (Read-Host "  $label [回车 1]").Trim()
        if (!$v) { return 1 }
        if ($v -match '^[1-4]$') { return [int]$v }
    }
}
function Get-Scale($from,$to,$mode) {
    $w = $to[0] / $from[0]
    $h = $to[1] / $from[1]
    switch ($mode) {
        1 { $k = [Math]::Min($w,$h) }
        2 { $k = [Math]::Max($w,$h) }
        3 { $k = 1.0 }
        4 { return $w,$h }
    }
    return $k,$k
}
$newSetup = $true
while ($true) {
    Clear-Host
    Write-Host '  ====================================================='
    Write-Host '     达芬奇  /  补丁反向还原          合并版  2.0'
    Write-Host '  ====================================================='
    Write-Host '  居中、方形像素、无旋转。补丁按制作时间线原尺寸导出。'
    if ($newSetup) {
        Write-Host ''
        Write-Host '  选择方向    补丁制作时间线  ->  最终时间线'
        Write-Host '  [1] 同画幅还原（原版，直接回车）'
        Write-Host '  [2] 横屏 -> 竖屏     1920x1080 -> 1080x1920'
        Write-Host '  [3] 竖屏 -> 横屏     1080x1920 -> 1920x1080'
        Write-Host '  [4] 自定义尺寸       可输入 4K、方形等'
        Write-Host '  [0] 退出'
        $pick = (Read-Host '  请选择').Trim()
        if (!$pick) { $pick = '1' }
        if ($pick -eq '0') { return }
        if ($pick -notmatch '^[1-4]$') { continue }
        $a = @(1.0,1.0)
        $b = @(1.0,1.0)
        $c = @(1.0,1.0)
        $summary = '同画幅 | 相同分辨率、相同原片适配方式'
        if ($pick -ne '1') {
            $wd = '1920x1080'
            $td = '1080x1920'
            if ($pick -eq '3') { $wd = '1080x1920'; $td = '1920x1080' }
            if ($pick -eq '4') { $td = '3840x2160' }
            Write-Host '  尺寸均可改，按 宽x高 输入。'
            $work = Read-Size '补丁制作时间线' $wd
            $dest = Read-Size '最终时间线' $td
            $source = Read-Size '原始素材分辨率' ($dest -join 'x')
            Write-Host ''
            Write-Host '  请按达芬奇实际输入缩放设置选择，尺寸相同自动略过。'
            Write-Host '  [1] Fit 完整显示，可能留黑边   [2] Fill 铺满裁剪'
            Write-Host '  [3] Crop 居中不缩放            [4] Stretch 拉伸'
            $m1 = Read-Mode '制作时，原始素材如何适配' $source $work
            $m2 = Read-Mode '最终时间线中，原始素材如何适配' $source $dest
            $m3 = Read-Mode '最终时间线中，导入的补丁如何适配' $work $dest
            $a = Get-Scale $source $work $m1
            $b = Get-Scale $source $dest $m2
            $c = Get-Scale $work $dest $m3
            $summary = "补丁 $($work -join 'x') -> 最终 $($dest -join 'x') | 原素材 $($source -join 'x')"
        }
        $newSetup = $false
    }
    Write-Host "  $summary"
    Write-Host ''
    Write-Host '  01   制作补丁时，原片检查器中的参数'
    $zx = Read-Value '缩放 X' $true
    $zy = Read-Value '缩放 Y（回车沿用 X）' $true $zx
    $px = Read-Value '位置 X' $false
    $py = Read-Value '位置 Y' $false
    $kx = $b[0] / ($a[0] * $zx)
    $ky = $b[1] / ($a[1] * $zy)
    $raw = @(($kx / $c[0]),($ky / $c[1]),(-$px * $kx),(-$py * $ky))
    if (($raw | Where-Object { [double]::IsInfinity($_) -or [double]::IsNaN($_) }) -or [Math]::Abs($raw[0]) -lt 0.0000005 -or [Math]::Abs($raw[1]) -lt 0.0000005) {
        [void](Read-Host '  超出显示精度，按回车重新输入')
        continue
    }
    $values = @()
    $lines = @()
    Write-Host ''
    Write-Host '  --------------------------------------------------'
    Write-Host '  02   补丁参数                 按编号复制单个数值'
    Write-Host ''
    for ($i=0; $i -lt 4; $i++) {
        $digits = if ($i -lt 2) {6} else {3}
        $v = Format-Value $raw[$i] $digits
        $values += $v
        $lines += "$($labels[$i]) = $v"
        Write-Host ('  [{0}]  {1}    {2,18}' -f ($i+1),$labels[$i],$v)
    }
    Write-Host ''
    Write-Host '  补丁放在最终时间线上层，对齐入点。下层原片的'
    Write-Host '  缩放 X/Y 恢复为 1，位置 X/Y 恢复为 0。'
    Write-Host '  --------------------------------------------------'
    Write-Host '  [5] 复制全部  [回车] 同设置重算  [M] 换模式  [0] 退出'
    while ($true) {
        $key = (Read-Host '  选择').Trim()
        if ($key -eq '') { break }
        if ($key -eq 'M') { $newSetup = $true; break }
        if ($key -eq '0') { return }
        if ($key -notmatch '^[1-5]$') { Write-Host '  请输入 0 到 5、M 或回车。'; continue }
        $t = if ($key -eq '5') { $lines -join [Environment]::NewLine } else { $values[([int]$key - 1)] }
        try {
            Set-Clipboard -Value $t -ErrorAction Stop
            Write-Host "  已复制 [$key]，可用 Ctrl+V 粘贴。"
        } catch { Write-Host '  剪贴板不可用，请手动复制。' }
    }
}
