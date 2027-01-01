# Flies the fixed benchmark path by day and by night and writes Saved\Benchmarks\<date>_<tier>.json.
# Fails if the average misses the tier's target, or is over 10% slower than the last run on this tier.
param([ValidateRange(1, 4)][int]$Tier = 1, [int]$Seconds = 60, [switch]$Editor, [string]$Reason = '')
. "$PSScriptRoot\Common.ps1"

$folder = Join-Path $ProjectDir 'Saved\Benchmarks'
New-Item -ItemType Directory -Force $folder | Out-Null
$output = Join-Path $folder ("{0}_Tier{1}.json" -f (Get-Date -Format 'yyyy-MM-dd_HHmmss'), $Tier)
$game = "-CityBenchmark -CityTier=$Tier -CityBenchmarkSeconds=$Seconds -CityOutput=`"$output`" -ResX=1920 -ResY=1080 -windowed -ForceRes -unattended -nosound -novsync -ExecCmds=`"t.MaxFPS 0, r.VSync 0`""

if ($Editor) {
    $build = 'editor'
    $process = Start-Process "$EngineDir\Binaries\Win64\UnrealEditor.exe" "`"$ProjectFile`" -game $game" -PassThru
} else {
    $build = 'packaged'
    $exe = Join-Path $ProjectDir 'Packaged\Windows\CityGame\Binaries\Win64\CityGame.exe'
    if (-not (Test-Path $exe)) { throw "No packaged game. Run Tools\Package.ps1 first, or use -Editor." }
    $process = Start-Process $exe $game -PassThru
}
$null = $process.Handle   # keeps the exit code available

# Shared plus dedicated memory, because integrated graphics use system memory.
$peakMB = 0
$limit = (Get-Date).AddSeconds($Seconds * 2 + 300)
while (-not $process.WaitForExit(4000)) {
    if ((Get-Date) -gt $limit) { $process.Kill(); throw 'The benchmark did not finish in time.' }
    try {
        $sample = (Get-Counter "\GPU Process Memory(pid_$($process.Id)_*)\*Usage" -ErrorAction Stop).CounterSamples |
            Where-Object { $_.Path -match '(dedicated|shared) usage$' } | Measure-Object CookedValue -Sum
        $peakMB = [math]::Max($peakMB, [math]::Round($sample.Sum / 1MB))
    } catch { }
}
if ($process.ExitCode -ne 0 -or -not (Test-Path $output)) { throw "The benchmark failed, exit code $($process.ExitCode)." }

$result = Get-Content $output -Raw | ConvertFrom-Json
$previous = Get-ChildItem $folder -Filter "*_Tier$Tier.json" | Where-Object FullName -ne $output | Sort-Object Name -Descending |
    ForEach-Object { Get-Content $_.FullName -Raw | ConvertFrom-Json } |
    Where-Object { $_.build -eq $build -and $_.scene -eq $result.scene -and $_.secondsPerPass -eq $result.secondsPerPass } | Select-Object -First 1

$problems = @()
foreach ($name in 'day', 'night') {
    $pass = $result.passes.$name
    if ($pass.averageFps -lt $result.targetFps) { $problems += "${name}: $($pass.averageFps) fps is under the target of $($result.targetFps)" }
    if ($previous) {
        $change = $pass.averageMs / $previous.passes.$name.averageMs - 1
        if ($change -gt 0.10 -and -not $Reason) { $problems += "${name}: {0:P0} slower than the last run" -f $change }
    }
    '{0,-6} {1,6} fps  average {2} ms  worst 1% {3} ms  GPU {4} ms  draw calls {5}' -f $name, $pass.averageFps, $pass.averageMs, $pass.worst1PercentMs, $pass.gpuAverageMs, $pass.maxDrawCalls
}
$result | Add-Member build $build
$result | Add-Member peakGraphicsMemoryMB $peakMB
$result | Add-Member passed ($problems.Count -eq 0)
$result | Add-Member reason $Reason
$result | ConvertTo-Json -Depth 5 | Set-Content $output -Encoding utf8
"graphics memory peak $peakMB MB, $($result.rhi), $($result.resolution), $build build"
$output
if ($problems) { $problems | ForEach-Object { "FAIL $_" }; exit 1 }
'PASS'
