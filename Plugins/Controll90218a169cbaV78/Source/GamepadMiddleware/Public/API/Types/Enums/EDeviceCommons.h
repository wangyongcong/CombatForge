// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "EDeviceCommons.generated.h"

/**
 * @brief Enum class representing audio feature states for a DualSense controller.
 *
 * This enum class is utilized to manage the audio-related features of a DualSense controller,
 * such as enabling or disabling audio functionality.
 *
 * Enum values:
 * - On: Indicates that the audio is enabled.
 * - Off: Indicates that the audio is disabled.
 */
UENUM(BlueprintType)
enum class EDualSenseAudioFeatureReport : uint8
{
	Off = 0 UMETA(DisplayName = "Audio Off"),
	On = 1 UMETA(DisplayName = "Audio On")
};

/**
 * @brief Enum class representing the feature report options for a DualSense device.
 *
 * This enum class defines the various modes that can be used for configuring the DualSense device's
 * haptic feedback and vibration functionalities.
 *
 * Enum values:
 * - Off: Disables all vibration and haptic feedback.
 * - DefaultRumble: Activates the default vibration mode.
 * - HapticSoftRumble: Enables audio-based vibration for a softer haptic experience.
 */
UENUM(BlueprintType)
enum class EDualSenseDeviceFeatureReport : uint8
{
	Off = 0,
	DefaultRumble = 0xFF UMETA(DisplayName = "Default"),
	HapticsRumble = 0x0C UMETA(DisplayName = "Audio based vibration")
};

/**
 * @brief Enum class defining stiffness levels for DualSense controller effects.
 *
 * Represents predefined resistance or stiffness settings used to control DualSense feedback
 * behavior, such as trigger pressure resistance or soft rumble intensity.
 *
 * Enum values:
 * - None: Disables the stiffness effect.
 * - Full: Applies the strongest stiffness level.
 * - High: Applies a high stiffness level.
 * - Medium: Applies a moderate stiffness level.
 * - Low: Applies the lowest stiffness level.
 */
UENUM(BlueprintType)
enum class EDualSenseStiffness : uint8
{
	None     = 0 UMETA(DisplayName = "Off (100%)"),
	Full     = 1 UMETA(DisplayName = "Full (80%)"),
	High     = 3 UMETA(DisplayName = "High (60%)"),
	Medium   = 5 UMETA(DisplayName = "Medium (40%)"),
	Low		 = 7 UMETA(DisplayName = "Very Low (10%)"),
};


/**
 * @brief Enum class identifying the target hand for gamepad-related operations.
 *
 * This enum class is used to specify whether a gamepad action, such as a trigger
 * effect or controller command, applies to the left hand, the right hand, or any
 * available hand depending on the implementation.
 *
 * Enum values:
 * - Left: Targets the left hand or left-side control.
 * - Right: Targets the right hand or right-side control.
 * - AnyHand: Allows the operation to target either hand or any applicable hand.
 */
UENUM(BlueprintType)
enum class EGamepadHand : uint8
{
	Left,
	Right,
	AnyHand
};

/**
 * @brief Defines the supported gesture event modes for gamepad touch input.
 *
 * This enum class specifies how touchpad gesture input should be interpreted by
 * the gamepad touch handling system. It is intended for selecting between
 * gesture behaviors such as pinch-based zooming or directional scrolling.
 *
 * Enum values:
 * - Zoom: Interprets supported touch input as a zoom gesture.
 * - Scroll: Interprets supported touch input as a scroll gesture.
 */
UENUM(BlueprintType)
enum class EGamepadGestureEvent : uint8
{
	Zoom,
	Scroll
};
