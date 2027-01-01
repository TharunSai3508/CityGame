# Presses real keys and moves the real mouse in the packaged game, and checks that the camera reacts.
# Input is sent only while the game window is in front. Do not use the computer while it runs (about 25 seconds).
param([string]$LogFile = (Join-Path $env:TEMP 'CityInputTest.log'), [switch]$Fullscreen, [switch]$ClickFirst)
. "$PSScriptRoot\Common.ps1"
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class CityWin {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern IntPtr WindowFromPoint(POINT p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int dx, int dy, int data, UIntPtr extra);
}
'@
[void][CityWin]::SetProcessDPIAware()
$zero = [UIntPtr]::Zero
Remove-Item $LogFile -ErrorAction SilentlyContinue
$mode = if ($Fullscreen) { '-fullscreen' } else { '-ResX=1280 -ResY=720 -windowed' }
$launcher = Start-Process (Join-Path $ProjectDir 'Packaged\Windows\CityGame.exe') "$mode -nosound -CityInputLog -abslog=`"$LogFile`"" -PassThru
$game = $null
for ($i = 0; $i -lt 40 -and -not $game; $i++) {
    Start-Sleep -Milliseconds 250
    $child = Get-CimInstance Win32_Process -Filter "ParentProcessId=$($launcher.Id)" | Where-Object Name -eq 'CityGame.exe' | Select-Object -First 1
    if ($child) { $game = Get-Process -Id $child.ProcessId }
}
if (-not $game) { throw 'The game did not start.' }
$start = New-Object CityWin+POINT; [void][CityWin]::GetCursorPos([ref]$start)

function Test-InFront { $owner = 0; [void][CityWin]::GetWindowThreadProcessId([CityWin]::GetForegroundWindow(), [ref]$owner); $owner -eq $game.Id }
function Assert-InFront { if (-not (Test-InFront)) { throw 'The game window is not in front, so no more input was sent.' } }
function Get-CityLines {
    $stream = [IO.File]::Open($LogFile, 'Open', 'Read', 'ReadWrite'); $reader = New-Object IO.StreamReader $stream
    $text = $reader.ReadToEnd(); $reader.Dispose(); @($text -split "`r?`n" | Where-Object { $_ -match 'CITYINPUT' })
}
function Get-State {
    Start-Sleep -Milliseconds 450
    $line = @(Get-CityLines)[-1]
    $null = $line -match 'x=(\S+) y=(\S+) yaw=(\S+) pitch=(\S+) distance=(\S+)'
    [pscustomobject]@{ X = [double]$Matches[1]; Y = [double]$Matches[2]; Yaw = [double]$Matches[3]; Pitch = [double]$Matches[4]; Distance = [double]$Matches[5]; Line = $line }
}
function Move-To([int]$x, [int]$y) { [void][CityWin]::SetCursorPos($script:origin.X + $x, $script:origin.Y + $y); [CityWin]::mouse_event(1, 0, 0, 0, $zero) }
function Send-Key([byte]$vk, [int]$ms) {
    Assert-InFront
    $scan = [byte][CityWin]::MapVirtualKey($vk, 0); $extended = if ($vk -ge 0x25 -and $vk -le 0x28) { 1 } else { 0 }
    [CityWin]::keybd_event($vk, $scan, $extended, $zero)
    try { Start-Sleep -Milliseconds $ms } finally { [CityWin]::keybd_event($vk, $scan, 2 -bor $extended, $zero) }
}
function Send-Drag([uint32]$down, [uint32]$up) {
    Assert-InFront
    [CityWin]::mouse_event($down, 0, 0, 0, $zero)
    try { for ($i = 0; $i -lt 20; $i++) { [CityWin]::mouse_event(1, 8, 4, 0, $zero); Start-Sleep -Milliseconds 16 } } finally { [CityWin]::mouse_event($up, 0, 0, 0, $zero) }
}
$script:failed = 0
function Test-Action([string]$name, [scriptblock]$act, [scriptblock]$check) {
    Move-To ($width / 2) ($height / 2)
    $before = Get-State; Assert-InFront; & $act; $after = Get-State
    $ok = & $check $before $after
    if (-not $ok) { $script:failed++ }
    '{0} {1}' -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name
    if (-not $ok) { '       ' + ($after.Line -replace '.*CITYINPUT ', '') }
}

try {
    for ($i = 0; $i -lt 40 -and -not ((Test-Path $LogFile) -and @(Get-CityLines).Count -gt 3); $i++) { Start-Sleep -Milliseconds 500 }
    $game.Refresh(); $window = $game.MainWindowHandle
    $rect = New-Object CityWin+RECT; [void][CityWin]::GetClientRect($window, [ref]$rect); $width = $rect.R; $height = $rect.B
    $script:origin = New-Object CityWin+POINT; [void][CityWin]::ClientToScreen($window, [ref]$script:origin)
    "window ${width}x$height, in front at start: $(Test-InFront)"
    if (-not (Test-InFront)) {
        # The window can move when it comes to the front, so read its place again after the click.
        $point = New-Object CityWin+POINT; $point.X = $script:origin.X + [int]($width / 2); $point.Y = $script:origin.Y + [int]($height / 2)
        $owner = 0; [void][CityWin]::GetWindowThreadProcessId([CityWin]::WindowFromPoint($point), [ref]$owner)
        if ($owner -ne $game.Id) { throw 'Another window covers the game, so nothing was clicked.' }
        Move-To ($width / 2) ($height / 2); [CityWin]::mouse_event(2, 0, 0, 0, $zero); Start-Sleep -Milliseconds 60; [CityWin]::mouse_event(4, 0, 0, 0, $zero); Start-Sleep -Milliseconds 700
        "clicked into the game, in front now: $(Test-InFront)"
    }
    Assert-InFront
    'at start: ' + ((Get-State).Line -replace '.*CITYINPUT ', '')

    $moved = { param($a, $b) [math]::Abs($a.X - $b.X) + [math]::Abs($a.Y - $b.Y) -gt 500 }
    $turned = { param($a, $b) [math]::Abs($a.Yaw - $b.Yaw) -gt 3 }
    Test-Action 'wheel zooms' { [CityWin]::mouse_event(0x800, 0, 0, 120, $zero) } { param($a, $b) $b.Distance -lt $a.Distance }
    if ($ClickFirst) {
        foreach ($button in @(@(2, 4), @(8, 16))) { Move-To ($width / 2) ($height / 2); Assert-InFront; [CityWin]::mouse_event($button[0], 0, 0, 0, $zero); Start-Sleep -Milliseconds 80; [CityWin]::mouse_event($button[1], 0, 0, 0, $zero); Start-Sleep -Milliseconds 200 }
        'after left and right click: ' + ((Get-State).Line -replace '.*CITYINPUT ', '')
    }
    foreach ($key in @(('W', 0x57), ('A', 0x41), ('S', 0x53), ('D', 0x44), ('left arrow', 0x25), ('up arrow', 0x26))) { $vk = $key[1]; Test-Action "$($key[0]) moves" { Send-Key $vk 350 }.GetNewClosure() $moved }
    foreach ($key in @(('Q', 0x51), ('E', 0x45))) { $vk = $key[1]; Test-Action "$($key[0]) rotates" { Send-Key $vk 350 }.GetNewClosure() $turned }
    foreach ($key in @(('R', 0x52), ('F', 0x46))) { $vk = $key[1]; Test-Action "$($key[0]) tilts" { Send-Key $vk 350 }.GetNewClosure() { param($a, $b) [math]::Abs($a.Pitch - $b.Pitch) -gt 3 } }
    $dragged = { param($a, $b) [math]::Abs($a.Yaw - $b.Yaw) -gt 3 -and [math]::Abs($a.Pitch - $b.Pitch) -gt 1 }
    Test-Action 'middle drag rotates and tilts' { Send-Drag 0x20 0x40 } $dragged
    Test-Action 'Alt and left drag rotates and tilts' {
        [CityWin]::keybd_event(0x12, 0x38, 0, $zero)
        try { Send-Drag 2 4 } finally { [CityWin]::keybd_event(0x12, 0x38, 2, $zero) }
    } $dragged
    Test-Action 'left drag without Alt does nothing' { Send-Drag 2 4 } { param($a, $b) $a.Yaw -eq $b.Yaw -and $a.Pitch -eq $b.Pitch }
    Test-Action 'left screen edge moves' { Move-To 2 ($height / 2); Start-Sleep -Milliseconds 400 } $moved
    Test-Action 'right screen edge moves' { Move-To ($width - 3) ($height / 2); Start-Sleep -Milliseconds 400 } $moved
} finally {
    [void][CityWin]::SetCursorPos($start.X, $start.Y)
    if (-not $game.HasExited) { Stop-Process -Id $game.Id -Force }
}
if ($script:failed) { "$($script:failed) FAILED"; exit 1 }
'ALL PASSED'
