// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.

#pragma once

/**
 * Structure representing the configuration of features for a device.
 * This struct contains various settings related to vibration, rumble, and
 * trigger behavior.
 */
struct FGamepadFeature
{
	/**
	 * Represents the mode of a feature in the FGamepadFeature struct.
	 *
	 * FeatureMode is used to configure a specific feature mode within the device.
	 * It is stored as an 8-bit unsigned integer, and its default value is 0xF7.
	 */
	std::uint8_t FeatureMode = 0b01110111;
	/**
	 * @brief Represents the mode or pattern of vibration for a device.
	 *
	 * This variable is used to define or control the vibration behavior,
	 * such as intensity, duration, or specific patterns. It can be used
	 * in various contexts like notifications, alerts, or feedback mechanisms
	 * in hardware or software systems.
	 *
	 * The exact usage and values that VibrationMode can hold may depend
	 * on the underlying implementation and hardware capabilities.
	 *
	 * Typical applications include:
	 * - Haptic feedback
	 * - Alert notifications
	 * - Game controller vibration patterns
	 *
	 * It is recommended to ensure that the vibration mode is compatible with
	 * the target hardware and does not cause unintended behavior or excessive
	 * power consumption.
	 */
	std::uint8_t VibrationMode = 0xFF;
	/**
	 * @brief Adjusts and reduces the intensity of a soft rumble effect.
	 *
	 * The SoftRumbleReduce variable is used to control and diminish
	 * the intensity of a vibrational or rumbling feedback associated
	 * with a system or device. It provides a mechanism to finely tune
	 * or scale down the soft rumble effect to appropriate levels based
	 * on the desired application or user settings.
	 *
	 * Typical contexts for this variable include haptic feedback systems,
	 * gaming controllers, or any systems requiring adjustable rumble
	 * effects that necessitate a reduction in their intensity for user
	 * customization or system-specific requirements.
	 *
	 * This variable can be part of configurations to promote user
	 * comfort, power consumption management, or sensitivity adjustments.
	 */
	std::uint8_t SoftRumbleReduce = 0x00;
	/**
	 * Represents the softness level for the trigger component of a game
	 * controller.
	 *
	 * The value determines the sensitivity or resistance level of the trigger
	 * mechanism. It is represented as an 8-bit unsigned integer, typically loaded
	 * or updated based on device settings or user customization.
	 *
	 * Default value: 0x4 (hexadecimal representation).
	 * Usage:
	 * - The `TriggerSoftnessLevel` is employed to configure or control the
	 * physical feedback of the controller's trigger mechanism.
	 * - Often combined with other features such as vibration or rumble effects.
	 */
	std::uint8_t TriggerSoftnessLevel = 0x00;

	/**
	 * Represents the configuration bytes for audio-related hardware settings.
	 *
	 * These bytes are used to configure audio hardware settings for gamepad
	 * haptic output. Each byte corresponds to a specific hardware configuration
	 * parameter, and their values should be interpreted according to the target
	 * hardware protocol.
	 *
	 * Default values:
	 * - Byte5: 0x00
	 * - Byte6: 0x00
	 * - Byte7: 0x00
	 * - Byte8: 0x00
	 * - Byte9: 0b01000000 (binary representation)
	 *
	 * Usage:
	 * These bytes are typically sent to the gamepad hardware to configure audio
	 * haptic feedback settings, allowing for customized vibration patterns and
	 * effects based on audio input or other triggers.
	 */
	std::uint8_t Byte5 = 0x40;
	std::uint8_t Byte6 = 0x40;
	std::uint8_t Byte7 = 0x40;
	std::uint8_t Byte8 = 0x40;
	std::uint8_t Byte9 = 0b01000000;
};
