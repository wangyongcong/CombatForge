#pragma once

#include "CoreMinimal.h"
#include "Misc/Paths.h"

namespace GCCoreRuntime
{
	inline FString GetLibraryPath(const FString& PluginBaseDirectory)
	{
		FString PlatformDirectory;
		FString LibraryFileName;

#if PLATFORM_WINDOWS
		PlatformDirectory = TEXT("Win64");
		LibraryFileName = TEXT("GamepadCore.dll");
		
#elif PLATFORM_LINUX
		PlatformDirectory = TEXT("Linux");
		LibraryFileName = TEXT("libGamepadCore.so");
		
#elif PLATFORM_MAC
		PlatformDirectory = TEXT("Mac");
		LibraryFileName = TEXT("libGamepadCore.dylib");
		
#elif PLATFORM_FREEBSD
		PlatformDirectory = TEXT("FreeBSD");
		LibraryFileName = TEXT("libGamepadCore.so");
		
#elif PLATFORM_WASM
		PlatformDirectory = TEXT("Wasm");
		LibraryFileName = TEXT("libGamepadCore.a");
		
#else
		return FString();
#endif

#if UE_BUILD_SHIPPING
	const TCHAR* BuildVariant = TEXT("prod");
#else
	const TCHAR* BuildVariant = TEXT("dev");
#endif
		return FPaths::Combine(
			PluginBaseDirectory,
			TEXT("Binaries/ThirdParty/GCCoreRuntime"),
			PlatformDirectory,
			BuildVariant,
			LibraryFileName);
	}
}
