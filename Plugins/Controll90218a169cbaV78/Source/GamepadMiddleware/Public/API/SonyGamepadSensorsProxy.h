// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SonyGamepadSensorsProxy.generated.h"

/**
 *
 */
UCLASS(Blueprintable, BlueprintType)
class GAMEPADMIDDLEWARE_API USonyGamepadSensorsProxy : public UObject
{
	GENERATED_BODY()
public:
	/**
	 * Resets the gyroscope orientation for the specified controller.
	 * This can be used to recalibrate the orientation when the controller's current orientation
	 * does not align with the expected neutral position.
	 *
	 * @param ControllerId The ID of the controller whose gyroscope orientation should be reset.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSensors", meta = (AdvancedDisplay = "Reset Gyroscope Orientation", ToolTip = "Resets the gyroscope orientation for the specified controller. This can be used to recalibrate the orientation when the controller's current orientation does not align with the expected neutral position."))
	static void ResetGyroOrientation(int32 ControllerId);
	/**
	 * Enables or disables the gyroscope functionality for a specified controller.
	 *
	 * @param ControllerId The ID of the controller for which the gyroscope functionality is to be modified.
	 * @param bEnableGyroscope Set to true to enable the gyroscope, or false to disable it.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSensors", meta = (ToolTip = "Enables or disables the gyroscope functionality for a specified controller."))
	static void EnableGyroscopeValues(int32 ControllerId, bool bEnableGyroscope);
};
