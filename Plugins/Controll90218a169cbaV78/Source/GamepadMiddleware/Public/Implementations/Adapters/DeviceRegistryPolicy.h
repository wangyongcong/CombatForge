// Copyright (c) 2026 Rafael Valoto. All Rights Reserved.
// Project: GamepadCore - Adapter Example
// Description: Example implementation of DeviceRegistry Policy for Unreal Engine.
#pragma once
#include "CoreMinimal.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/IInputInterface.h"
#include "InputCoreTypes.h"
#include "Misc/CoreDelegates.h"
#include "Runtime/Launch/Resources/Version.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(
    FDeviceRegistryPolicyOnBeforeMapInputDeviceToUser,
    FInputDeviceId,
    FPlatformUserId,
    EInputDeviceConnectionState);

DECLARE_MULTICAST_DELEGATE_TwoParams(
    FDeviceRegistryPolicyOnBeforeDisconnectDevice,
    FInputDeviceId,
    EInputDeviceConnectionState);

struct FDeviceRegistryPolicy
{
	using EngineIdType = FInputDeviceId;

	struct Hasher
	{
		std::size_t operator()(const FInputDeviceId& Id) const
		{
			return GetTypeHash(Id);
		}
	};

	static FInputDeviceId AllocEngineDevice()
	{
		// We should never call into IPlatformInputDeviceMapper from non-game thread because it is not thread-safe
		check(IsInGameThread());
		return IPlatformInputDeviceMapper::Get().AllocateNewInputDeviceId();
	}

	static FDeviceRegistryPolicyOnBeforeMapInputDeviceToUser& OnBeforeMapInputDeviceToUser()
	{
		static FDeviceRegistryPolicyOnBeforeMapInputDeviceToUser Delegate;
		return Delegate;
	}
	
	static FDeviceRegistryPolicyOnBeforeDisconnectDevice& OnBeforeDisconnectDevice()
	{
		static FDeviceRegistryPolicyOnBeforeDisconnectDevice Delegate;
		return Delegate;
	}

	static void DispatchNewGamepad(EngineIdType GamepadId)
	{
		check(IsInGameThread());
		if (IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(GamepadId) != EInputDeviceConnectionState::Connected)
		{
			FPlatformUserId UserId = IPlatformInputDeviceMapper::Get().GetUserForInputDevice(GamepadId);
			if (!UserId.IsValid())
			{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 6
				TArray<FInputDeviceId> Devices;
				Devices.Reset();

				IPlatformInputDeviceMapper::Get().GetAllInputDevicesForUser(
				    IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser(), Devices);

				bool AllocateDeviceToDefaultUser = false;
				if (Devices.Num() <= 1)
				{
					AllocateDeviceToDefaultUser = true;
				}

				UserId = AllocateDeviceToDefaultUser
				             ? IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser()
				             : IPlatformInputDeviceMapper::Get().AllocateNewUserId();

#else
				UserId = IPlatformInputDeviceMapper::Get().GetPlatformUserForNewlyConnectedDevice();
#endif
			}

			OnBeforeMapInputDeviceToUser().Broadcast(GamepadId, UserId, EInputDeviceConnectionState::Connected);
		}
	}

	static void DisconnectDevice(EngineIdType GamepadId)
	{
		check(IsInGameThread());
		OnBeforeDisconnectDevice().Broadcast(GamepadId, EInputDeviceConnectionState::Disconnected);
	}
};
