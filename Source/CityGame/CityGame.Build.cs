using UnrealBuildTool;

public class CityGame : ModuleRules
{
	public CityGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "CityCore" });
		PrivateIncludePaths.Add(ModuleDirectory);
		PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "RenderCore", "Slate", "SlateCore" });
	}
}
