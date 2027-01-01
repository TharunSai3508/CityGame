using UnrealBuildTool;

public class CityRoads : ModuleRules
{
	public CityRoads(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CityCore" });
		PrivateDependencyModuleNames.AddRange(new string[] {  });
	}
}
