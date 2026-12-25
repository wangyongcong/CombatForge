// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "UObject/Object.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GameFramework/InputSettings.h"
#include "Runtime/Launch/Resources/Version.h"
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
#include "GenericPlatform/InputDeviceRegistry.h"
#endif

/**
 * @class FValidateHelpers
 * @brief A helper class for validating input values against predefined constraints.
 *
 * The FValidateHelpers class provides static methods to validate various input parameters
 * such as force, position, and frequency. These validations ensure that specific values
 * remain within acceptable ranges for DualSense-related operations. All methods return
 * a boolean indicating whether the value is within the valid range.
 */
class GAMEPADMIDDLEWARE_API FValidateHelpers
{
public:
	/**
	 * Converts the contents of a buffer into a hexadecimal string representation and logs it.
	 *
	 * @param Buffer Pointer to the buffer containing the data to be converted to hexadecimal format.
	 * @param BufferSize The size of the buffer, in bytes.
	 */
	static void PrintBufferAsHex(const unsigned char* Buffer, int BufferSize, const FString& Device = TEXT("Unknow"))
	{
		FString HexString;
		for (int i = 0; i < BufferSize; i++)
		{
			HexString += FString::Printf(TEXT("%02X "), Buffer[i]);
		}

		UE_LOG(LogTemp, Log, TEXT("Buffer Device: %s String: %s"), *Device, *HexString);
	}

	/**
	 * Parses a string containing a hexadecimal value and converts it to a byte.
	 *
	 * This method processes the input string, removing a potential "0x" prefix,
	 * and validates that the string contains valid hexadecimal characters and fits
	 * within a single byte. If the input is valid, the method updates the output
	 * byte parameter and returns true; otherwise, it returns false.
	 *
	 * @param Token The input string potentially containing a hexadecimal value.
	 * @param OutByte Reference to an unsigned 8-bit integer that will store the parsed byte value.
	 * @return True if the string was successfully parsed into a valid byte; false otherwise.
	 */
	static bool ParseHexByte_Local(const FString& Token, uint8& OutByte)
	{
		FString S = Token.TrimStartAndEnd();
		if (S.StartsWith(TEXT("0x"), ESearchCase::IgnoreCase))
		{
			S.RightChopInline(2);
		}
		if (S.IsEmpty())
		{
			OutByte = 0;
			return false;
		}
		for (int32 i = 0; i < S.Len(); ++i)
		{
			TCHAR C = S[i];
			if (!((C >= '0' && C <= '9') || (C >= 'a' && C <= 'f') || (C >= 'A' && C <= 'F')))
			{
				OutByte = 0;
				return false;
			}
		}
		// Only allow 1-2 hex chars per token after optional 0x prefix
		if (S.Len() < 1 || S.Len() > 2)
		{
			OutByte = 0;
			return false;
		}
		int32 Value = 0;
		for (int32 i = 0; i < S.Len(); ++i)
		{
			TCHAR C = S[i];
			int32 Nibble = 0;
			if (C >= '0' && C <= '9')
			{
				Nibble = C - '0';
			}
			else if (C >= 'a' && C <= 'f')
			{
				Nibble = 10 + (C - 'a');
			}
			else if (C >= 'A' && C <= 'F')
			{
				Nibble = 10 + (C - 'A');
			}
			Value = (Value << 4) | (Nibble & 0xF);
		}
		OutByte = static_cast<uint8>(Value & 0xFF);
		return true;
	}
	
	static bool IsDescriptorMatch(const FInputDeviceId Device)
	{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
		if (TOptional<FInputDeviceDescriptor> Descriptor = FInputDeviceRegistry::FindDescriptor(Device); Descriptor.IsSet() && Descriptor->InputDeviceName == FName("GCDevice::DeviceManager"))
		{
			return true;
		}
		return false;
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 5 && ENGINE_MINOR_VERSION < 8
		if (GEngine)
		{
			const UInputDeviceSubsystem* SubSystem = GEngine->GetEngineSubsystem<UInputDeviceSubsystem>();
			const FHardwareDeviceIdentifier HardwareIdentifier = SubSystem->GetInputDeviceHardwareIdentifier(Device);
			
			if (HardwareIdentifier.InputClassName == FName("GCDevice::DeviceManager"))
			{
				return true;
			}
		}
		return false;
#else
		return true;
#endif
	}
};
