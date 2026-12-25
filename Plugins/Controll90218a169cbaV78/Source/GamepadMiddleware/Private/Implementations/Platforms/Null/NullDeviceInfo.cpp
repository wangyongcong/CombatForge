// Copyright (c) 2026 Rafael Valoto. All rights reserved.

#include "Implementations/Platforms/Null/NullDeviceInfo.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"
#include "Helpers/DualSenseLog.h"

void FNullDeviceInfo::Read(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::Read called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}

void FNullDeviceInfo::ProcessAudioHaptic(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::ProcessAudioHaptic called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}

void FNullDeviceInfo::ConfigureFeatures(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::ConfigureFeatures called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}

void FNullDeviceInfo::Write(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::Write called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}

void FNullDeviceInfo::Detect(std::vector<FDeviceContext>& Devices)
{
}

bool FNullDeviceInfo::CreateHandle(FDeviceContext* Context)
{
	return false;
}

void FNullDeviceInfo::InvalidateHandle(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::InvalidateHandle called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}

void FNullDeviceInfo::InitializeAudioDevice(FDeviceContext* Context)
{
	UE_LOG(LogDualSense, Warning, TEXT("FNullDeviceInfo::InitializeAudioDevice called: No native device support found for the current OS. A platform-specific implementation is required (e.g., Linux, Mac, or PlayStation)."));
}
