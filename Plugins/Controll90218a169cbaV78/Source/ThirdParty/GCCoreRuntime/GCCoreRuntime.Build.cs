
using System.IO;
using UnrealBuildTool;

public class GCCoreRuntime : ModuleRules
{
	public GCCoreRuntime(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;

		var buildVariant = Target.Configuration == UnrealTargetConfiguration.Shipping ? "prod" : "dev";
		var platformName = string.Empty;
		var packageName = string.Empty;
		var libraryDirectory = "lib";
		var libraryFileName = string.Empty;
		var stagedLibraryFileName = string.Empty;
		var targetPlatformName = Target.Platform.ToString();

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			platformName = "Win64";
			packageName = $"GamepadCore-windows-x64-{buildVariant}";
			libraryFileName = "GamepadCore.lib";
			stagedLibraryFileName = "GamepadCore.dll";
		}
		else if (Target.Platform == UnrealTargetPlatform.Linux)
		{
			platformName = "Linux";
			packageName = $"GamepadCore-linux-x64-{buildVariant}";
			libraryFileName = "libGamepadCore.so";
			stagedLibraryFileName = "libGamepadCore.so";
		}
		else if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			platformName = "Mac";
			var macArchitecture = Target.Architecture.ToString().ToLowerInvariant() == "arm64" ? "arm64" : "x64";
			packageName = $"GamepadCore-macos-{macArchitecture}-{buildVariant}";
			libraryFileName = "libGamepadCore.dylib";
			stagedLibraryFileName = "libGamepadCore.dylib";
		}
		else if (targetPlatformName == "PS4" || targetPlatformName == "PS5" || targetPlatformName == "FreeBSD")
		{
			// PS4/PS5 use the FreeBSD-compatible package.
			buildVariant = "prod";
			platformName = "FreeBSD";
			packageName = $"GamepadCore-freebsd-x64-{buildVariant}";
			libraryFileName = "libGamepadCore.so";
			stagedLibraryFileName = "libGamepadCore.so";
		}
		else if (targetPlatformName == "Wasm")
		{
			platformName = "Wasm";
			packageName = $"GamepadCore-wasm-{buildVariant}";
			libraryFileName = "libGamepadCore.a";
			stagedLibraryFileName = "libGamepadCore.a";
		}

		if (!string.IsNullOrEmpty(packageName))
		{
			var platformDirectory = Path.Combine(ModuleDirectory, "Platforms", platformName);
			var platformRoot = Path.Combine(platformDirectory, packageName);

			var includePath = Path.Combine(platformRoot, "include");
			var libraryPath = Path.Combine(platformRoot, libraryDirectory, libraryFileName);
			var stagedLibraryPath = $"$(PluginDir)/Binaries/ThirdParty/GCCoreRuntime/{platformName}/{buildVariant}/{stagedLibraryFileName}";

			PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
			PublicSystemIncludePaths.Add(includePath);
			PublicAdditionalLibraries.Add(libraryPath);
			if (Target.Platform == UnrealTargetPlatform.Win64)
			{
				PublicDelayLoadDLLs.Add(stagedLibraryFileName);
			}
			RuntimeDependencies.Add(stagedLibraryPath, Path.Combine(platformRoot, Target.Platform == UnrealTargetPlatform.Win64 ? "bin" : libraryDirectory, stagedLibraryFileName));
		}
	}
}
