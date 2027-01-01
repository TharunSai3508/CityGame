using UnrealBuildTool;

public class CityToolkitEditor : ModuleRules
{
	public CityToolkitEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CityCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "ToolMenus", "UnrealEd" });
	}
}
