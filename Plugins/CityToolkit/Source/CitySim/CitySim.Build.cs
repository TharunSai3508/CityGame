using UnrealBuildTool;

public class CitySim : ModuleRules
{
	public CitySim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CityCore", "CityRoads", "CityZones" });
		PrivateDependencyModuleNames.AddRange(new string[] {  });
	}
}
