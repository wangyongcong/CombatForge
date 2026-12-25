// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "API/SonyGamepadHapticsProxy.h"
#include "API/SonyGamepadProxyHelpers.h"
#include "Implementations/Adapters/HapticsDeviceRegistry.h"

using namespace SonyGamepadProxyHelpers;
void USonyGamepadHapticsProxy::RegisterSubmixForDevice(int32 ControllerId, USoundSubmix* Submix)
{
	if (GetAudioHapticsInterface(ControllerId))
	{
		FHapticsDeviceRegistry::Get()->CreateListenerForDevice(ControllerId, Submix);
	}
}

void USonyGamepadHapticsProxy::UnregisterSubmixForDevice(int32 ControllerId)
{
	if (GetAudioHapticsInterface(ControllerId))
	{
		FHapticsDeviceRegistry::Get()->RemoveListenerForDevice(ControllerId);
	}
}

void USonyGamepadHapticsProxy::AudioHardwareSettings(int32 ControllerId, FAudioHardwareProperty AudioHardwareProperty)
{
	if (auto* Audio = GetAudioHapticsInterface(ControllerId))
	{
		Audio->AudioHardwareSettings(
			static_cast<uint8_t>(static_cast<FGenericProperty>(AudioHardwareProperty.Byte5).Value),
			static_cast<uint8_t>(static_cast<FGenericProperty>(AudioHardwareProperty.Byte6).Value),
			static_cast<uint8_t>(static_cast<FGenericProperty>(AudioHardwareProperty.Byte7).Value),
			static_cast<uint8_t>(static_cast<FGenericProperty>(AudioHardwareProperty.Byte8).Value),
			static_cast<uint8_t>(static_cast<FGenericProperty>(AudioHardwareProperty.Byte9).Value)
		);
	}
}
