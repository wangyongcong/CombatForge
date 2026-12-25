// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "API/SonyGamepadTriggerProxy.h"
#include "API/Types/Enums/EDeviceCommons.h"

void USonyGamepadTriggerProxy::ComposeTrigger(int32 ControllerId, FTriggersProperty Triggers, EGamepadHand Hand)
{
	if (IGamepadTrigger* Gamepad = GetTriggerInterface(ControllerId))
	{
		std::vector<uint8_t> Array;
		Array.resize(10);
		Array.assign({
			static_cast<uint8_t>(Triggers.Effect),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte1).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte2).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte3).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte4).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte5).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte6).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte7).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte8).Value),
			static_cast<uint8_t>(static_cast<FSliderGenericProperty>(Triggers.Byte9).Value)
		});
		
		Gamepad->SetCustomTrigger(static_cast<EDSGamepadHand>(Hand), Array);
	}
}

void USonyGamepadTriggerProxy::ComposeTrigger(int32 ControllerId, const TArray<uint8>& HexBytes, EGamepadHand Hand)
{
	if (IGamepadTrigger* Gamepad = GetTriggerInterface(ControllerId))
	{
		std::vector<uint8_t> Array;
		Array.resize(10);
		Array.assign({
			static_cast<uint8_t>(HexBytes[0]),
			static_cast<uint8_t>(HexBytes[1]),
			static_cast<uint8_t>(HexBytes[2]),
			static_cast<uint8_t>(HexBytes[3]),
			static_cast<uint8_t>(HexBytes[4]),
			static_cast<uint8_t>(HexBytes[5]),
			static_cast<uint8_t>(HexBytes[6]),
			static_cast<uint8_t>(HexBytes[7]),
			static_cast<uint8_t>(HexBytes[8]),
			static_cast<uint8_t>(HexBytes[9])
		});
		
		Gamepad->SetCustomTrigger(static_cast<EDSGamepadHand>(Hand), Array);
	}
}

void USonyGamepadTriggerProxy::ComposeTrigger(int32 ControllerId, const TArray<FString>& HexBytes, EGamepadHand Hand)
{
	if (IGamepadTrigger* Gamepad = GetTriggerInterface(ControllerId))
	{
		Gamepad->SetCustomTrigger(static_cast<EDSGamepadHand>(Hand), ConvertHexStringsToBytes(HexBytes));
	}
}

void USonyGamepadTriggerProxy::StopTrigger(int32 ControllerId, EGamepadHand Hand)
{
	if (IGamepadTrigger* Gamepad = GetTriggerInterface(ControllerId))
	{
		Gamepad->StopTrigger(static_cast<EDSGamepadHand>(Hand));
	}
}
