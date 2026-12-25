// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SonyGamepadHapticsProxy.generated.h"

USTRUCT(BlueprintType)
struct FGenericProperty
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slider",
		meta = (ClampMin = "0.0", ClampMax = "255.0", UIMin = "0.0", UIMax = "255.0"))
	float Value = 0.0f;
};

USTRUCT(BlueprintType)
struct FAudioHardwareProperty
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Byte5")
	FGenericProperty  Byte5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Byte6")
	FGenericProperty  Byte6;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Byte7")
	FGenericProperty  Byte7;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Byte8")
	FGenericProperty  Byte8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Byte9")
	FGenericProperty  Byte9;
};

/**
 * @brief Provides Blueprint-accessible controls for DualSense audio haptics integration.
 *
 * Exposes utility functions for routing Unreal audio submix output to supported Sony gamepad
 * haptics devices and for configuring low-level audio hardware parameters used by the haptics
 * interface. Operations are applied to a specific controller identified by its controller ID.
 */
UCLASS(Blueprintable, BlueprintType)
class GAMEPADMIDDLEWARE_API USonyGamepadHapticsProxy : public UObject
{
	GENERATED_BODY()
public:
	/**
	 * @brief Registers a specific audio submix for a DualSense controller.
	 *
	 * Links a given sound submix to a connected PlayStation DualSense controller, identified by ControllerId.
	 * Enables audio haptics functionality to synchronize sound experiences with the controller's haptics capability.
	 *
	 * @param ControllerId The identifier for the connected DualSense controller.
	 * @param Submix The audio submix to be registered for haptic feedback on the controller.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadHaptics", meta = (DisplayName = "Register Submix for devices haptics"))
	static void RegisterSubmixForDevice(int32 ControllerId, USoundSubmix* Submix);
	/**
	 * @brief Unregisters a submix listener associated with the specified DualSense controller device.
	 *
	 * This function removes the haptics listener for the specified controller ID, ensuring
	 * that any previously registered submix for audio or haptic feedback is no longer active.
	 *
	 * @param ControllerId The ID of the DualSense controller for which the submix listener will be unregistered.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadHaptics", meta = (DisplayName = "Unregister Submix for devices haptics"))
	static void UnregisterSubmixForDevice(int32 ControllerId);


	/**
	 * @brief Applies low-level audio hardware settings to a controller haptics interface.
	 *
	 * Forwards the provided five-byte hardware configuration to the audio haptics device
	 * associated with the specified controller. If no compatible haptics interface is
	 * available for the controller, no settings are applied.
	 *
	 * @param ControllerId The identifier of the controller whose audio haptics hardware settings will be updated.
	 * @param AudioHardwareProperty The byte-based hardware configuration values to apply.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadHaptics", meta = (DisplayName = "Audio Buffer Settings"))
	static void AudioHardwareSettings(int32 ControllerId, FAudioHardwareProperty AudioHardwareProperty);
};
