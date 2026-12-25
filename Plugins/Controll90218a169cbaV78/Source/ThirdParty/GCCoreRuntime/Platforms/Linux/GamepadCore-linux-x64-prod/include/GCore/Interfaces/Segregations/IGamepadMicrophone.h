// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include <cstdint>
#include <vector>

class IGamepadMicrophone {
public:
	virtual ~IGamepadMicrophone() = default;

	virtual bool GetMicrophoneState() = 0;
};
