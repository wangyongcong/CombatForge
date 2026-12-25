// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/ECoreGamepad.h"

/**
 *
 */
class IGamepadTrigger
{
	// Add interface functions to this class. This is the class that will be
	// inherited to implement this interface.
public:
	virtual ~IGamepadTrigger() = default;
	/**
	 * Disables the trigger effects on a gamepad for the specified controller
	 * hand.
	 *
	 * @param Hand An enum indicating which controller hand's trigger effects
	 * should be stopped.
	 */
	virtual void StopTrigger(const EDSGamepadHand& Hand) = 0;

	/**
	 * Activates custom trigger configurations on a gamepad for a specified hand.
	 *
	 * @param Hand A reference to the EDSGamepadHand enum specifying the hand
	 *             (e.g., left or right) for which the trigger is being
	 * configured.
	 * @param HexBytes An array of strings representing hexadecimal values that
	 * define the trigger configuration parameters.
	 */
	virtual void SetCustomTrigger(const EDSGamepadHand& Hand, const std::vector<std::uint8_t>& HexBytes) = 0;
};
