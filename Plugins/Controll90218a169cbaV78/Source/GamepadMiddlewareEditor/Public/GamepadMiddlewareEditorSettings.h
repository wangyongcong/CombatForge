#pragma once

#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "GamepadMiddlewareEditorSettings.generated.h"

UCLASS(config = GamepadMiddleware, defaultconfig, meta = (DisplayName = "Gamepad Middleware"))
class GAMEPADMIDDLEWAREEDITOR_API UGamepadMiddlewareEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override
	{
		return TEXT("Plugins");
	}

	virtual FText GetSectionText() const override
	{
		return NSLOCTEXT("GamepadMiddlewareEditor", "SettingsSection", "Gamepad Middleware");
	}

	UPROPERTY(EditAnywhere, config, Category = "License")
	FString LicenseKey;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath WindowsZip;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath LinuxZip;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath MacX64Zip;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath MacArm64Zip;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath FreeBSDZip;

	UPROPERTY(EditAnywhere, config, Category = "Production Runtime", meta = (FilePathFilter = "zip"))
	FFilePath WasmZip;

	UFUNCTION(CallInEditor, Category = "Production Runtime")
	void InstallSelectedProductionPackages();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
