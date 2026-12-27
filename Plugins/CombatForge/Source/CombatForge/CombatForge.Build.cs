using UnrealBuildTool;

public class CombatForge : ModuleRules
{
	public CombatForge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"Engine",
			"UMG",
			"EnhancedInput",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"AIModule",
			"MotionWarping",
			"MeleeTrace",
			"Chooser",
			"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"EngineCameras",
			"NavigationSystem",
			"GameplayMessageRuntime",
			"Slate",
			"SlateCore"
		});
	}
}
