# Shared by the other scripts. Finds the project and the engine it is registered with.
$ErrorActionPreference = 'Stop'
$ProjectDir = Split-Path $PSScriptRoot -Parent
$ProjectFile = Join-Path $ProjectDir 'CityGame.uproject'
$version = (Get-Content $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
$EngineDir = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$version
if (-not $EngineDir) {
    $EngineDir = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue).InstalledDirectory
}
if (-not $EngineDir) { throw "Unreal Engine $version was not found." }
$EngineDir = Join-Path $EngineDir 'Engine'
