# Builds and packages the Windows game into Packaged\Windows.
# Tier 1 cooks only DirectX 11 shaders. Other tiers use the project settings.
param([ValidateRange(1, 4)][int]$Tier = 1, [ValidateSet('Development', 'Shipping')][string]$Config = 'Development')
. "$PSScriptRoot\Common.ps1"

$arguments = @('BuildCookRun', "-project=$ProjectFile", '-noP4', '-utf8output', '-unattended', '-nocompileuat',
    '-platform=Win64', "-clientconfig=$Config", '-build', '-cook', '-stage', '-pak', '-archive', "-archivedirectory=$ProjectDir\Packaged")
if ($Tier -eq 1) {
    $windows = '[/Script/WindowsTargetPlatform.WindowsTargetSettings]'
    $arguments += "-AdditionalCookerOptions=-ini:Engine:${windows}:-D3D12TargetedShaderFormats=PCD3D_SM6,[/Script/Engine.RendererSettings]:r.RayTracing=False"
}
& "$EngineDir\Build\BatchFiles\RunUAT.bat" @arguments
exit $LASTEXITCODE
