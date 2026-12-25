// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "API/SonyGamepadTouchProxy.h"
#include "API/SonyGamepadProxyHelpers.h"
#include "API/SonyGamepadSettingsProxy.h"
#include "GCore/Interfaces/Segregations/IGamepadBase.h"

using namespace SonyGamepadProxyHelpers;
void USonyGamepadTouchProxy::EnableTouch(int32 ControllerId, bool bEnableTouch)
{
	IGamepadBase* Gamepad = GetGamepad(ControllerId);
	if (!Gamepad)
	{
		return;
	}

	if (auto* Touch = Gamepad->GetIGamepadTouch())
	{
		Touch->EnableTouch(bEnableTouch);
	}
}

void USonyGamepadTouchProxy::EnableGesture(int32 ControllerId, bool bEnableGesture)
{
	IGamepadBase* Gamepad = GetGamepad(ControllerId);
	if (!Gamepad)
	{
		return;
	}

	if (auto* Touch = Gamepad->GetIGamepadTouch())
	{
		Touch->EnableGesture(bEnableGesture);
	}
}

void USonyGamepadTouchProxy::UseGestureEvent(int32 ControllerId, EGamepadGestureEvent GamepadGestureEvent, float DeadZoneGestureEvent, int32 SkipsGestureEventsFrame)
{
	IGamepadBase* Gamepad = GetGamepad(ControllerId);
	if (!Gamepad)
	{
		return;
	}

	if (Gamepad->GetIGamepadTouch())
	{
		PluginSettings::GestureEvent = GamepadGestureEvent;
		PluginSettings::DeadZoneGestureEvents = DeadZoneGestureEvent;
		PluginSettings::SkipsGestureEventsFrame = SkipsGestureEventsFrame;
	}
}
