// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "API/SonyGamepadSensorsProxy.h"
#include "API/SonyGamepadProxyHelpers.h"

using namespace SonyGamepadProxyHelpers;
void USonyGamepadSensorsProxy::ResetGyroOrientation(int32 ControllerId)
{
	auto* Gamepad = GetGamepad(ControllerId);
	if (!Gamepad)
	{
		return;
	}

	if (auto* Sensors = Gamepad->GetIGamepadSensors())
	{
		Sensors->ResetGyroOrientation();
	}
}

void USonyGamepadSensorsProxy::EnableGyroscopeValues(int32 ControllerId, bool bEnableGyroscope)
{
	auto* Gamepad = GetGamepad(ControllerId);
	if (!Gamepad)
	{
		return;
	}

	if (auto* Sensors = Gamepad->GetIGamepadSensors())
	{
		Sensors->EnableMotionSensor(bEnableGyroscope);
	}
}
