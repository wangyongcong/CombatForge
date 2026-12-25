// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#if !defined(PLATFORM_WASM)
	#define PLATFORM_WASM 0
#endif

#include "Types/DualSenseFeatureReport.h"
#include "UObject/Object.h"
#include "SonyGamepadSettingsProxy.generated.h"
namespace PluginSettings
{
	inline float PollInterval = 0.01f;
	inline float MadgwickBeta = 0.1f;
	inline float kLowPassAlphaUSB = 1.0f;
	inline float kLowPassAlphaWireless = 1.0f;
	inline uint32 SkipsGestureEventsFrame = 2;
	inline float DeadZoneGestureEvents = 20.f;
	inline EGamepadGestureEvent GestureEvent = EGamepadGestureEvent::Zoom;
} // namespace PluginSettings

/**
 *
 */
UCLASS(Blueprintable, BlueprintType)
class GAMEPADMIDDLEWARE_API USonyGamepadSettingsProxy : public UObject
{
	GENERATED_BODY()
public:
	/**
	 * Temporary
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "DualSense Settings"))
	static void DualSenseSettings(int32 ControllerId, FDualSenseFeatureReport Value);
	/**
	 * Temporary
	 */
	UFUNCTION(BlueprintCallable, Category = "DualSenseReportSettingsProxy", meta = (DisplayName = "DualSense Audio and Report Settings"))
	static void DualSenseReportSettings(int32 ControllerId, FDualSenseAudioSettings Audio, FDualSenseRumbleSettings Report);
	/**
	 * Adjusts the Madgwick filter's beta parameter, determining the trade-off between noise suppression and response speed.
	 *
	 * @param Value The beta value to set for the filter. Larger values increase response speed but may introduce noise, while smaller values suppress noise at the cost of slower response.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "Madgwick Beta", ToolTip = "It should be chosen based on the desired trade-off between noise suppression and response speed."))
	static void MadgwickBeta(const float Value);
	/**
	 * Adjusts the Madgwick filter's beta parameter, determining the trade-off between noise suppression and response speed.
	 *
	 * @param Value The beta value to set for the filter. Larger values increase response speed but may introduce noise, while smaller values suppress noise at the cost of slower response.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "Tock Poll Interval", ToolTip = "Defines the interval, in seconds, between periodic polling operations."))
	static void PollInterval(const float Value);
	/**
	 * Sets the low-pass alpha value for USB connections, determining the smoothing factor for input signal processing.
	 *
	 * @param Value The alpha value to set for the low-pass filter. This defines the degree of smoothing applied, where a smaller value results in more smoothing and a larger value allows faster responsiveness.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "Low-Pass Alpha USB", ToolTip="Sets the low-pass alpha value for USB connections, determining the smoothing factor for input signal processing."))
	static void SetLowPassAlphaUSB(const float Value);
	/**
	 * Sets the low-pass alpha value for wireless connections, determining the smoothing factor for input signal processing.
	 *
	 * @param Value The alpha value to set for the low-pass filter. This defines the degree of smoothing applied, where a smaller value results in more smoothing and a larger value allows faster responsiveness.
	 */
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "Low-Pass Alpha Wireless", ToolTip="Sets the low-pass alpha value for wireless connections, determining the smoothing factor for input signal processing."))
	static void SetLowPassAlphaWireless(const float Value);
	
	UFUNCTION(BlueprintCallable, Category = "SonyGamepadSettingsProxy", meta = (DisplayName = "Request WebHID Permission", ToolTip="Requests permission to access WebHID devices."))
	static void RequestWebHIDPermission();
};
