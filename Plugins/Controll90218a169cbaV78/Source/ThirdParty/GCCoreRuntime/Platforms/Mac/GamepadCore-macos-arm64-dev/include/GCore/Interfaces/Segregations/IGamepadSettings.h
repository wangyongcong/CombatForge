// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include "GCore/Types/DSCoreTypes.h"

class IGamepadSettings
{
public:
	virtual ~IGamepadSettings() = default;

	/**
	 * @brief Configures DualSense controller audio, rumble, and trigger effect settings.
	 *
	 * Applies the specified microphone, headset, speaker, volume, rumble, and trigger reduction
	 * settings to the DualSense controller implementation.
	 *
	 * @param bIsMic Indicates whether the microphone is enabled.
	 * @param bIsHeadset Indicates whether the headset output is enabled.
	 * @param bIsSpeaker Indicates whether the controller speaker is enabled.
	 * @param MicVolume Microphone volume level.
	 * @param SpeakerVolume Controller speaker volume level.
	 * @param HeadsetVolume Headset volume level.
	 * @param RumbleMode Rumble mode setting.
	 * @param RumbleReduce Rumble intensity reduction setting.
	 * @param TriggerReduce Adaptive trigger effect reduction setting.
	 */
	virtual void DualSenseSettings(std::uint8_t bIsMic, std::uint8_t bIsHeadset, std::uint8_t bIsSpeaker, std::uint8_t MicVolume, std::uint8_t SpeakerVolume, std::uint8_t HeadsetVolume, std::uint8_t RumbleMode, std::uint8_t RumbleReduce, std::uint8_t TriggerReduce) = 0;
};
