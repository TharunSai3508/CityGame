using UnrealBuildTool;

public class CityWorld : ModuleRules
{
	public CityWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CityCore" });
		PrivateDependencyModuleNames.AddRange(new string[] {  });
	}
}
