// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SonyGamepadTouchProxy.generated.h"

enum class EGamepadGestureEvent : uint8;
/**
 *
 */
UCLASS(Blueprintable, BlueprintType)
class GAMEPADMIDDLEWARE_API USonyGamepadTouchProxy : public UObject
{
	GENERATED_BODY()
public:
	/**
	 * Enables or disables the touch functionality on a specified DualSense controller.
	 *
	 * @param ControllerId The identifier of the controller for which the touch functionality should be enabled or disabled.
	 * @param bEnableTouch A boolean indicating whether to enable (true) or disable (false) the touch functionality.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadTouchProxy", meta = (DisplayName = "Enables Touch", ToolTip = "Touch X and Y position will only be enabled if gestures are disabled; if touch is enabled, you will only receive gestures."))
	static void EnableTouch(int32 ControllerId, bool bEnableTouch);

	/**
	 * Enables or disables gesture functionality on a specified DualSense controller.
	 *
	 * @param ControllerId The identifier of the controller for which the gesture functionality should be enabled or disabled.
	 * @param bEnableGesture A boolean indicating whether to enable (true) or disable (false) the gesture functionality.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadTouchProxy", meta = (DisplayName = "Enables Gesture", ToolTip = "A boolean indicating whether to enable (true) or disable (false)."))
	static void EnableGesture(int32 ControllerId, bool bEnableGesture);
	
	/**
	 * Enables or disables gesture functionality on a specified DualSense controller.
	 *
	 * @param ControllerId The identifier of the controller for which the gesture functionality should be enabled or disabled.
	 * @param GamepadGestureEvent The gesture event to use (Zoom or Scroll).
	 * @param DeadZoneGestureEvent The dead zone threshold for gesture events, defining the minimum movement required to trigger a gesture event.
	 * @param SkipsGestureEventsFrame The number of frames to skip between gesture events,
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadTouchProxy", meta = (DisplayName = "Enables GamepadGestureEvent", ToolTip = "The gesture event to use (Zoom or Scroll)."))
	static void UseGestureEvent(int32 ControllerId, EGamepadGestureEvent GamepadGestureEvent, float DeadZoneGestureEvent = 20.f, int32 SkipsGestureEventsFrame = 2);
};
