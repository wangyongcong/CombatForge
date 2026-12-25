#include "GamepadMiddlewareEditorSettings.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR

#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/MessageDialog.h"

namespace GamepadMiddlewareEditorSettings
{
	struct FPackageInfo
	{
		const TCHAR* PlatformDirectory;
		const TCHAR* PackageName;
		const TCHAR* BinaryDirectory;
		const TCHAR* BinaryName;
	};

	bool ExtractZip(const FString& ZipPath, const FString& Destination, FString& OutError)
	{
		const FString Arguments = FString::Printf(TEXT("-xf \"%s\" -C \"%s\""), *ZipPath, *Destination);
		int32 ReturnCode = MAX_int32;
		FProcHandle Process = FPlatformProcess::CreateProc(TEXT("tar"), *Arguments, false, true, true, nullptr, 0, nullptr, nullptr);
		if (!Process.IsValid())
		{
			OutError = TEXT("Could not start the tar utility to extract the production ZIP.");
			return false;
		}

		FPlatformProcess::WaitForProc(Process);
		FPlatformProcess::GetProcReturnCode(Process, &ReturnCode);
		FPlatformProcess::CloseProc(Process);
		if (ReturnCode != 0)
		{
			OutError = TEXT("The production ZIP could not be extracted.");
			return false;
		}
		return true;
	}

	bool InstallPackage(const FString& ZipPath, const FPackageInfo& Package, FString& OutError)
	{
		if (ZipPath.IsEmpty() || !IFileManager::Get().FileExists(*ZipPath))
		{
			return true;
		}

		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("GamepadMiddleware"));
		if (!Plugin.IsValid())
		{
			OutError = TEXT("Gamepad Middleware plugin was not found.");
			return false;
		}

		const FString Destination = FPaths::Combine(
			Plugin->GetBaseDir(),
			TEXT("Source/ThirdParty/GCCoreRuntime/Platforms"),
			Package.PlatformDirectory,
			Package.PackageName);
		// Remove the previous production package before extracting the new ZIP.
		// This prevents stale headers or libraries from surviving an import.
		if (IFileManager::Get().DirectoryExists(*Destination)
			&& !IFileManager::Get().DeleteDirectory(*Destination, false, true))
		{
			OutError = FString::Printf(TEXT("Could not remove the previous production package: %s"), *Destination);
			return false;
		}
		IFileManager::Get().MakeDirectory(*Destination, true);

		if (!ExtractZip(ZipPath, Destination, OutError))
		{
			return false;
		}

		const FString SourceBinary = FPaths::Combine(
			Destination,
			Package.BinaryDirectory,
			Package.BinaryName);
		if (!IFileManager::Get().FileExists(*SourceBinary))
		{
			OutError = FString::Printf(TEXT("The production binary was not found in the ZIP: %s"), *SourceBinary);
			return false;
		}

		const FString BinaryDestinationDirectory = FPaths::Combine(
			Plugin->GetBaseDir(),
			TEXT("Binaries/ThirdParty/GCCoreRuntime"),
			Package.PlatformDirectory,
			TEXT("prod"));
		IFileManager::Get().MakeDirectory(*BinaryDestinationDirectory, true);
		const FString BinaryDestination = FPaths::Combine(BinaryDestinationDirectory, Package.BinaryName);
		if (IFileManager::Get().Copy(*BinaryDestination, *SourceBinary, true, true) != COPY_OK)
		{
			OutError = FString::Printf(TEXT("Could not copy the production binary to the plugin: %s"), *BinaryDestination);
			return false;
		}

		return true;
	}

	void SaveLicense(const FString& LicenseKey)
	{
		const FString ConfigPath = FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("DefaultGamepadMiddleware.ini"));
		FConfigFile Config;
		Config.Read(*ConfigPath);
		Config.SetString(TEXT("GamepadMiddleware"), TEXT("Gamepad_LicenseKey"), *LicenseKey);
		Config.Write(*ConfigPath);
	}
}

void UGamepadMiddlewareEditorSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	SaveConfig();
	GamepadMiddlewareEditorSettings::SaveLicense(LicenseKey);

	const FProperty* ChangedProperty = PropertyChangedEvent.MemberProperty
		? PropertyChangedEvent.MemberProperty
		: PropertyChangedEvent.Property;
	const FName PropertyName = ChangedProperty
		? ChangedProperty->GetFName()
		: NAME_None;

	GamepadMiddlewareEditorSettings::FPackageInfo Package{};
	const FString* ZipPath = nullptr;
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, WindowsZip))
	{
		Package = {TEXT("Win64"), TEXT("GamepadCore-windows-x64-prod"), TEXT("bin"), TEXT("GamepadCore.dll")};
		ZipPath = &WindowsZip.FilePath;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, LinuxZip))
	{
		Package = {TEXT("Linux"), TEXT("GamepadCore-linux-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.so")};
		ZipPath = &LinuxZip.FilePath;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, MacX64Zip))
	{
		Package = {TEXT("Mac"), TEXT("GamepadCore-macos-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.dylib")};
		ZipPath = &MacX64Zip.FilePath;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, MacArm64Zip))
	{
		Package = {TEXT("Mac"), TEXT("GamepadCore-macos-arm64-prod"), TEXT("lib"), TEXT("libGamepadCore.dylib")};
		ZipPath = &MacArm64Zip.FilePath;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, FreeBSDZip))
	{
		Package = {TEXT("FreeBSD"), TEXT("GamepadCore-freebsd-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.so")};
		ZipPath = &FreeBSDZip.FilePath;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGamepadMiddlewareEditorSettings, WasmZip))
	{
		Package = {TEXT("Wasm"), TEXT("GamepadCore-wasm-prod"), TEXT("lib"), TEXT("libGamepadCore.a")};
		ZipPath = &WasmZip.FilePath;
	}

	if (ZipPath != nullptr && !ZipPath->IsEmpty())
	{
		FString Error;
		if (!GamepadMiddlewareEditorSettings::InstallPackage(*ZipPath, Package, Error))
		{
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Error));
		}
	}
}

void UGamepadMiddlewareEditorSettings::InstallSelectedProductionPackages()
{
	struct FSelectedPackage
	{
		const FString* ZipPath;
		GamepadMiddlewareEditorSettings::FPackageInfo Package;
	};

	const TArray<FSelectedPackage> Packages = {
		{&WindowsZip.FilePath, {TEXT("Win64"), TEXT("GamepadCore-windows-x64-prod"), TEXT("bin"), TEXT("GamepadCore.dll")}},
		{&LinuxZip.FilePath, {TEXT("Linux"), TEXT("GamepadCore-linux-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.so")}},
		{&MacX64Zip.FilePath, {TEXT("Mac"), TEXT("GamepadCore-macos-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.dylib")}},
		{&MacArm64Zip.FilePath, {TEXT("Mac"), TEXT("GamepadCore-macos-arm64-prod"), TEXT("lib"), TEXT("libGamepadCore.dylib")}},
		{&FreeBSDZip.FilePath, {TEXT("FreeBSD"), TEXT("GamepadCore-freebsd-x64-prod"), TEXT("lib"), TEXT("libGamepadCore.so")}},
		{&WasmZip.FilePath, {TEXT("Wasm"), TEXT("GamepadCore-wasm-prod"), TEXT("lib"), TEXT("libGamepadCore.a")}}};

	int32 InstalledCount = 0;
	for (const FSelectedPackage& SelectedPackage : Packages)
	{
		if (SelectedPackage.ZipPath->IsEmpty())
		{
			continue;
		}

		FString Error;
		if (!GamepadMiddlewareEditorSettings::InstallPackage(*SelectedPackage.ZipPath, SelectedPackage.Package, Error))
		{
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Error));
			return;
		}
		++InstalledCount;
	}

	GamepadMiddlewareEditorSettings::SaveLicense(LicenseKey);
	FMessageDialog::Open(
		EAppMsgType::Ok,
		FText::Format(NSLOCTEXT("GamepadMiddlewareEditor", "InstallComplete", "Installed {0} production package(s)."), InstalledCount));
}

#endif

IMPLEMENT_MODULE(FDefaultModuleImpl, GamepadMiddlewareEditor)
