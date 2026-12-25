// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore
// Description: Cross-platform library for DualSense and generic gamepad input support.
// Targets: Windows, Linux, macOS.
#pragma once
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"

namespace FDualSenseTriggerComposer
{
	/**
	 * Disables the trigger functionality for the specified hand or hands on the
	 * provided device context.
	 *
	 * @param Context A pointer to the device context which holds the trigger state
	 * to be modified.
	 * @param Hand An enumeration specifying which hand's trigger functionality to
	 * disable (Left, Right, or AnyHand).
	 */
	void Off(FDeviceContext* Context, const EDSGamepadHand& Hand);

	void CustomTrigger(FDeviceContext* Context, const EDSGamepadHand& Hand, const std::vector<std::uint8_t>& HexBytes);

} // namespace FDualSenseTriggerComposer
