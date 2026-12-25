// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

using UnrealBuildTool;

public class GamepadMiddleware : ModuleRules
{
	public GamepadMiddleware(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		
		PublicDependencyModuleNames.AddRange(new string[]  {"Core", "CoreUObject", "Engine", "ApplicationCore", "InputCore", "InputDevice", "Projects", "GCCoreRuntime"});
		PrivateDependencyModuleNames.AddRange(new string[] {"Slate", "SlateCore", "AudioMixerCore", "AudioMixer", "SignalProcessing", "AudioExtensions" });
		
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("hid.lib");
			PublicSystemLibraries.Add("Cfgmgr32.lib");
		}
	}
}
