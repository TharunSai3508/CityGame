$class = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
$reg = Get-ChildItem $class -ErrorAction SilentlyContinue |
  ForEach-Object { Get-ItemProperty $_.PSPath -ErrorAction SilentlyContinue }
$gpus = @(Get-CimInstance Win32_VideoController | ForEach-Object {
  $gpu = $_
  $mem = ($reg | Where-Object { $_.DriverDesc -eq $gpu.Name } |
    Select-Object -First 1).'HardwareInformation.qwMemorySize'
  if ($mem -is [byte[]]) { $mem = [BitConverter]::ToInt64($mem, 0) }
  if (-not $mem) { $mem = $gpu.AdapterRAM }   # AdapterRAM cannot report more than 4 GB
  [pscustomobject]@{ name = $gpu.Name; driver = $gpu.DriverVersion; vramGB = [math]::Round($mem / 1GB, 1) }
})
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$drive = Get-PSDrive -Name (Get-Location).Drive.Name
$result = [pscustomobject]@{
  gpus = $gpus; cpu = $cpu.Name; cores = $cpu.NumberOfCores; threads = $cpu.NumberOfLogicalProcessors
  ramGB = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
  freeDiskGB = [math]::Round($drive.Free / 1GB)
}
New-Item -ItemType Directory -Force Saved | Out-Null
$result | ConvertTo-Json -Depth 4 | Tee-Object Saved/HardwareProfile.json
