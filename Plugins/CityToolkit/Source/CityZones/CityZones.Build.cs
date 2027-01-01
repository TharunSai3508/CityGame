using UnrealBuildTool;

public class CityZones : ModuleRules
{
	public CityZones(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CityCore", "CityRoads" });
		PrivateDependencyModuleNames.AddRange(new string[] {  });
	}
}
