using UnrealBuildTool;

public class GamepadMiddlewareEditor : ModuleRules
{
	public GamepadMiddlewareEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"Projects",
			"UnrealEd"
		});
	}
}
