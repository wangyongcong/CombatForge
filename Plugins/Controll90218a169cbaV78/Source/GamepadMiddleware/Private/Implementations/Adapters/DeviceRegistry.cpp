// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "Implementations/Adapters/DeviceRegistry.h"
#include "GCore/Interfaces/Segregations/IGamepadBase.h"
#include "GCore/Templates/TBasicDeviceRegistry.h"

TUniquePtr<FDeviceRegistry> FDeviceRegistry::Instance;
std::unique_ptr<FDeviceRegistry::FRegistryLogic> FDeviceRegistry::RegistryImplementation = nullptr;

FDeviceRegistry::~FDeviceRegistry()
{
}

void FDeviceRegistry::Disconnect(FInputDeviceId DeviceId)
{
	if (RegistryImplementation)
	{
		RegistryImplementation->PlugAndPlay(2.5f);
	}
}

FDeviceRegistry::FDeviceRegistry()
{
	RegistryImplementation = std::make_unique<FRegistryLogic>();
}

void FDeviceRegistry::Initialize()
{
	if (!Instance)
	{
		Instance.Reset(new FDeviceRegistry());
	}
}

void FDeviceRegistry::Shutdown()
{
	Instance.Reset();
}

FDeviceRegistry* FDeviceRegistry::Get()
{
	return Instance.Get();
}

void FDeviceRegistry::DiscoverDevices(float DeltaTime)
{
	if (RegistryImplementation)
	{
		RegistryImplementation->PlugAndPlay(DeltaTime);
	}
}

IGamepadBase* FDeviceRegistry::GetLibraryInstance(FInputDeviceId DeviceId)
{
	if (RegistryImplementation)
	{
		if (IGamepadBase* Lib = RegistryImplementation->GetLibrary(DeviceId))
		{
			return Lib;
		}
	}
	return nullptr;
}


void FDeviceRegistry::CreateDevice(FDeviceContext& Context)
{
	if (RegistryImplementation)
	{
		RegistryImplementation->CreateDevice(Context);
	}
}

bool FDeviceRegistry::GetInputContext(FInputDeviceId DeviceId, FInputContext& FrameInput)
{
	if (RegistryImplementation)
	{
		return RegistryImplementation->GetInputContext(DeviceId, FrameInput);
	}
	return false;
}

void FDeviceRegistry::PushQueueUpdateInput(float DeltaTime)
{
	if (RegistryImplementation)
	{
		RegistryImplementation->PushQueueUpdateInput(DeltaTime);
	}
}
