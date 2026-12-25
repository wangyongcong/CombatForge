// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026
#pragma once
#include "GCore/Templates/TGenericHardwareInfo.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"
#include "Implementations/Platforms/Null/NullDeviceInfo.h"

// Sample Null hardware policy adapter template
//
// This example satisfies the `IsHardwarePolicy` concept used by
// `GamepadCore::TGenericHardwareInfo`. Replace the bodies with calls to your
// concrete Null implementation in
// `Source/Private/Implementations/Platforms/Null`
// (e.g., forward to your FNullDeviceInfo logic that uses SDL HID).
namespace FNullPlatform
{
	struct FNullHardwarePolicy;
	using FNullHardware = GamepadCore::TGenericHardwareInfo<FNullHardwarePolicy>;

	struct FNullHardwarePolicy
	{
		FNullHardwarePolicy() = default;

		void Read(FDeviceContext* Context)
		{
			FNullDeviceInfo::Read(Context);
		}

		void Write(FDeviceContext* Context)
		{
			FNullDeviceInfo::Write(Context);
		}

		void Detect(std::vector<FDeviceContext>& Devices)
		{
			FNullDeviceInfo::Detect(Devices);
		}

		bool CreateHandle(FDeviceContext* Context)
		{
			return FNullDeviceInfo::CreateHandle(Context);
		}

		void InvalidateHandle(FDeviceContext* Context)
		{
			FNullDeviceInfo::InvalidateHandle(Context);
		}

		void ProcessAudioHaptic(FDeviceContext* Context)
		{
			FNullDeviceInfo::ProcessAudioHaptic(Context);
		}

		void InitializeAudioDevice(FDeviceContext* Context)
		{
			FNullDeviceInfo::InitializeAudioDevice(Context);
		}
	};
} // namespace FNullPlatform
