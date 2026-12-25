// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "GamepadMiddleware.h"
#include "GCCoreRuntimeLibrary.h"
#include "GCore/Interfaces/IPlatformHardware.h"
#include "Implementations/Adapters/DeviceRegistry.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "Implementations/Platforms/Null/Policies/NullHardwarePolicy.h"
#include "Implementations/Platforms/Web/WebPlatformPolicy.h"

#if !defined(PLATFORM_WASM)
	#define PLATFORM_WASM 0
#endif

#if PLATFORM_WASM
#include "Implementations/Platforms/Web/WebPlatformPolicy.h"
#endif
// clang-format off
#if PLATFORM_WINDOWS
#include "Implementations/Platforms/Windows/WindowsDeviceInfo.h"
#include "Implementations/Platforms/Windows/Policies/WindowsHardwarePolicy.h"
#include "Implementations/Platforms/Windows/WasApiRegistry.h"

#else
#include "Implementations/Platforms/Null/NullDeviceInfo.h"
#include "Implementations/Platforms/Null/Policies/NullHardwarePolicy.h"

#if !PLATFORM_WASM
#include "Framework/Application/SlateApplication.h"
#include "Subsystems/SonyInputProcessor.h"
#endif

#endif

// clang-format on

#include "DeviceManager.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "FGamepadMiddlewareModule"

void FGamepadMiddlewareModule::StartupModule()
{
	if (GIsAutomationTesting) // Ignore, CI/CD
	{
		UE_LOG(LogInit, Warning, TEXT("Gamepad Middleware license validation skipped in GIsAutomationTesting mode."));
		return;
	}

	FString BaseDir = IPluginManager::Get().FindPlugin("GamepadMiddleware")->GetBaseDir();
	const FString PluginMiddlewareConfigPath = FPaths::Combine(BaseDir, TEXT("Config/DefaultGamepadMiddleware.ini"));
	const FString GamepadMiddlewareConfigPath = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultGamepadMiddleware.ini"));
	const FString DefaultGameConfigPath = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultGame.ini"));
	const FString GamepadMiddlewareConfigSection = TEXT("GamepadMiddleware");
	const FString GamepadLicenseKeyName = TEXT("Gamepad_LicenseKey");
	const FString GeneralProjectSettingsSection = TEXT("/Script/EngineSettings.GeneralProjectSettings");
	const FString CompanyDistinguishedNameKey = TEXT("CompanyDistinguishedName");
	FString CompanyDistinguishedName = TEXT("Undefined");

	if (GConfig && GConfig->GetString(
		*GeneralProjectSettingsSection,
		*CompanyDistinguishedNameKey,
		CompanyDistinguishedName,
		DefaultGameConfigPath))
	{
		CompanyDistinguishedName.TrimStartAndEndInline();
	}

	if (CompanyDistinguishedName.IsEmpty())
	{
		CompanyDistinguishedName = TEXT("Undefined");
	}

	if (!FPaths::FileExists(GamepadMiddlewareConfigPath))
	{
		FString DefaultConfig;
		if (!FFileHelper::LoadFileToString(DefaultConfig, *PluginMiddlewareConfigPath))
		{
			DefaultConfig = FString::Printf(
				TEXT("[%s]\n%s=\n"),
				*GamepadMiddlewareConfigSection,
				*GamepadLicenseKeyName);
		}

		if (!FFileHelper::SaveStringToFile(DefaultConfig, *GamepadMiddlewareConfigPath))
		{
			UE_LOG(LogInit, Error, TEXT("Failed to create Gamepad Middleware config file: %s"), *GamepadMiddlewareConfigPath);
		}
	}

	FString LicenseKey;
	FConfigFile GamepadMiddlewareConfig;
	GamepadMiddlewareConfig.Read(*GamepadMiddlewareConfigPath);
	GamepadMiddlewareConfig.GetString(*GamepadMiddlewareConfigSection, *GamepadLicenseKeyName, LicenseKey);

	if (LicenseKey.IsEmpty())
	{
		UE_LOG(LogInit, Warning, TEXT("Gamepad Middleware license key is missing. Configure %s in %s."), *GamepadLicenseKeyName, *GamepadMiddlewareConfigPath);
	}

	const FString LibraryPath = GCCoreRuntime::GetLibraryPath(BaseDir);
// WASM links GamepadCore statically into the final module. The .a archive is
#if PLATFORM_WASM
	GamepadCoreHandle = LibraryPath.IsEmpty() ? nullptr : reinterpret_cast<void*>(1);
#else
	GamepadCoreHandle = !LibraryPath.IsEmpty() ? FPlatformProcess::GetDllHandle(*LibraryPath) : nullptr;
#endif
	if (!GamepadCoreHandle)
	{
		UE_LOG(LogInit, Error, TEXT("Failed to load GamepadCore third party library: %s"), *LibraryPath);
		return;
	}

	FString ProjectNameStr = FApp::GetProjectName();
#if UE_BUILD_SHIPPING
	ProjectNameStr += TEXT("_");
	ProjectNameStr += LicenseKey;
#else
	ProjectNameStr += TEXT("_");
	ProjectNameStr += CompanyDistinguishedName;
#endif

	FString EngineVersionStr = FEngineVersion::Current().ToString();
	FString FriendlyName = IPluginManager::Get().FindPlugin("GamepadMiddleware")->GetDescriptor().FriendlyName;
	FString Version = IPluginManager::Get().FindPlugin("GamepadMiddleware")->GetDescriptor().VersionName;

	// Keep the UTF-8 conversion objects alive until after ValidateLicense returns.
	// Storing TCHAR_TO_UTF8(...) directly in const char* leaves dangling pointers.
	FTCHARToUTF8 PluginVersionUtf8(*Version);
	FTCHARToUTF8 LibraryPathUtf8(*LibraryPath);
	FTCHARToUTF8 PluginFriendlyNameUtf8(*FriendlyName);
	FTCHARToUTF8 ProjectNameUtf8(*ProjectNameStr);
	FTCHARToUTF8 EngineVersionUtf8(*EngineVersionStr);
	
	
	// Privacy & Compliance Update (LGPD/GDPR):
	// This system has been updated so that raw MAC addresses are never read, transmitted, or stored.
	// Instead, hardware identifiers are converted locally into a one-way salted MD5 hash
	// and stored strictly as an anonymized device fingerprint to preserve address anonymity.
	auto GetSafeMachineFingerprint = [=]() -> FString
	{
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		FString RawId = FPlatformMisc::GetHashedMacAddressString();
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		
		const FString SaltedInput = FString::Printf(TEXT("GCore_%s_%s"), *ProjectNameStr, *RawId);
		return FMD5::HashAnsiString(*SaltedInput);
	};
	
	FString MachineId = GetSafeMachineFingerprint();
	FTCHARToUTF8 MachineIdUtf8(*MachineId);
#if UE_BUILD_SHIPPING
	bool bIsLicenseValid = IPlatformHardware::ValidateLicense(
		ProjectNameUtf8.Get(),
		PluginVersionUtf8.Get(),
		LibraryPathUtf8.Get(),
		PluginFriendlyNameUtf8.Get(),
		EngineVersionUtf8.Get(),
		MachineIdUtf8.Get());
	if (!bIsLicenseValid || !IPlatformHardware::IsLicenseValidated())
	{
		UE_LOG(LogInit, Error, TEXT("Gamepad Middleware license validation failed."));
		return;
	}
#else
	bool bIsLicenseValid = IPlatformHardware::ValidateLicense(
		ProjectNameUtf8.Get(),
		PluginVersionUtf8.Get(),
		LibraryPathUtf8.Get(),
		PluginFriendlyNameUtf8.Get(),
		EngineVersionUtf8.Get(),
		MachineIdUtf8.Get());
	if (!bIsLicenseValid || !IPlatformHardware::IsLicenseValidated())
	{
		UE_LOG(LogInit, Error, TEXT("Gamepad Middleware license validation failed or request time exceeded."));
		return;
	}
#endif
	
	IModularFeatures::Get().RegisterModularFeature(GetModularFeatureName(), this);
	RegisterCustomKeys();
	
#if PLATFORM_WINDOWS
		// Initialize PlatformHardware, (e.g., FLinuxHardware FWindowsHardware FMacHardware, FSonyHardware)
		std::unique_ptr<IPlatformHardware> WindowsInstance = std::make_unique<FWindowsPlatform::FWindowsHardware>();
		IPlatformHardware::SetInstance(std::move(WindowsInstance));

		// Initialize Audio Platform Interface
		std::unique_ptr<IAudioDevice> WasApiAudioDevice = std::make_unique<FWasApiRegistry>();
		IAudioDevice::SetInstance(std::move(WasApiAudioDevice));

		// Initialize FDeviceRegistry
		FDeviceRegistry::Initialize();
#elif PLATFORM_WASM
	std::unique_ptr<IPlatformHardware> WebInstance = std::make_unique<FWebPlatform::FWebHardware>();
	IPlatformHardware::SetInstance(std::move(WebInstance));

	FDeviceRegistry::Initialize();
#else
		// audio policy injection, then initialize the DLL registry callbacks.
		if (FSlateApplication::IsInitialized())
		{
			SonyInputProcessor = MakeShared<FSonyInputProcessor>();
			FSlateApplication::Get().RegisterInputPreProcessor(SonyInputProcessor);
		}
	
		// Initialize PlatformHardware, (e.g., NullInstance, LinuxHardware, MacHardware, FSonyHardware)
		std::unique_ptr<IPlatformHardware> NullInstance = std::make_unique<FNullPlatform::FNullHardware>();
		IPlatformHardware::SetInstance(std::move(NullInstance));

		// Initialize FDeviceRegistry
		FDeviceRegistry::Initialize();
	
		UE_LOG(LogInit, Warning, TEXT("FNullDeviceInfo called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
#endif
	
}

void FGamepadMiddlewareModule::ShutdownModule()
{
	
#if !PLATFORM_WINDOWS && !PLATFORM_WASM
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(SonyInputProcessor);
	}
#endif

	if (GamepadCoreHandle != nullptr)
	{
		FDeviceRegistry::Shutdown();
#if !PLATFORM_WASM
		FPlatformProcess::FreeDllHandle(GamepadCoreHandle);
#endif
		GamepadCoreHandle = nullptr;
	}
	UE_LOG(LogTemp, Log, TEXT("ShutdownModule Gamepad Middleware"));
}

FGamepadMiddlewareModule::FCustomInputDeviceFactory FGamepadMiddlewareModule::CustomInputDeviceFactory = nullptr;

TSharedPtr<IInputDevice> FGamepadMiddlewareModule::CreateInputDevice(
    const TSharedRef<FGenericApplicationMessageHandler>& InCustomMessageHandler)
{
	if (CustomInputDeviceFactory)
	{
		UE_LOG(LogInit, Log, TEXT("Inject Custom Input Device Factory"));
		return CustomInputDeviceFactory(InCustomMessageHandler);
	}
	return MakeShareable(new DeviceManager(InCustomMessageHandler));
}

void FGamepadMiddlewareModule::SetCustomInputDeviceFactory(FCustomInputDeviceFactory Factory)
{
	CustomInputDeviceFactory = Factory;
}

void FGamepadMiddlewareModule::RegisterCustomKeys()
{
	const FKey Mic("PS_Mic");
	const FKey Menu("PS_Menu");
	const FKey Shared("PS_Share");
	const FKey TouchButton("PS_TouchButton");
	const FKey PlayStationButton("PS_Button");
	const FKey PS_PushLeftStick("PS_PushLeftStick");
	const FKey PS_PushRightStick("PS_PushRightStick");
	const FKey PS_FunctionL("PS_FunctionL");
	const FKey PS_FunctionR("PS_FunctionR");
	const FKey PS_PaddleL("PS_PaddleL");
	const FKey PS_PaddleR("PS_PaddleR");

	EKeys::AddKey(FKeyDetails(
	    PS_FunctionL,
	    FText::FromString("PlayStation Left Function Button"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PS_FunctionR,
	    FText::FromString("PlayStation Right Function Button"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PS_PaddleL,
	    FText::FromString("PlayStation Left Paddle"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PS_PaddleR,
	    FText::FromString("PlayStation Right Paddle"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PS_PushLeftStick,
	    FText::FromString("PlayStation Left Thumbstick Button"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PS_PushRightStick,
	    FText::FromString("PlayStation Right Thumbstick Button"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    Shared,
	    FText::FromString("PlayStation Share"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    Menu,
	    FText::FromString("PlayStation Menu"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    PlayStationButton,
	    FText::FromString("PlayStation Button"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    Mic,
	    FText::FromString("PlayStation Mic"),
	    FKeyDetails::GamepadKey));

	EKeys::AddKey(FKeyDetails(
	    TouchButton,
	    FText::FromString("PlayStation Touchpad Button"),
	    FKeyDetails::GamepadKey));
}

IMPLEMENT_MODULE(FGamepadMiddlewareModule, GamepadMiddleware)
