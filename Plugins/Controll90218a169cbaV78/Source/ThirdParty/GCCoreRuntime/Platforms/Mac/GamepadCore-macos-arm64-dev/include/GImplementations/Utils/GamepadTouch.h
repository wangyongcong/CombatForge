// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/ECoreGamepad.h"
#include "GCore/Types/Structs/Context/InputContext.h"

#define DS_TOUCHPAD_WIDTH 1920
#define DS_TOUCHPAD_HEIGHT 1080
#define DS4_TOUCHPAD_WIDTH 1920
#define DS4_TOUCHPAD_HEIGHT 942

namespace FGamepadTouch
{
	void ProcessTouchDualSense(const unsigned char* HIDInput, FInputContext* Input);


	void ProcessTouchDualShock(const unsigned char* HIDInput, FInputContext* Input, EDSDeviceConnection ConnectionType);


} // namespace FGamepadTouch
