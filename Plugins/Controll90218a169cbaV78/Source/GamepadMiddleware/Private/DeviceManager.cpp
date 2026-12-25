// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "DeviceManager.h"
#include "API/SonyGamepadProxyHelpers.h"
#include "API/SonyGamepadSettingsProxy.h"
#include "GCore/Types/DSCoreTypes.h"
#include "GCore/Types/ECoreGamepad.h"
#include "GenericPlatform/IInputInterface.h"
#include "Runtime/Launch/Resources/Version.h"
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
#include "GenericPlatform/InputDeviceRegistry.h"
#endif
#include "IInputDevice.h"
#include "Implementations/Adapters/DeviceRegistry.h"
#include "Implementations/Adapters/DeviceRegistryPolicy.h"
#include "InputCoreTypes.h"
#include "Helpers/ValidateHelpers.h"
#include "Misc/CoreDelegates.h"

using namespace DSCoreTypes;
using namespace SonyGamepadProxyHelpers;

namespace GCDevice
{
	DeviceManager::DeviceManager(const TSharedRef<FGenericApplicationMessageHandler>& InMessageHandler)
		: MessageHandler(InMessageHandler)
	{
		FCoreDelegates::OnUserLoginChangedEvent.AddRaw(this, &DeviceManager::OnUserLoginChangedEvent);
		FDeviceRegistryPolicy::OnBeforeMapInputDeviceToUser().AddRaw(this, &DeviceManager::OnBeforeMapInputDeviceToUser);
		FDeviceRegistryPolicy::OnBeforeDisconnectDevice().AddRaw(this, &DeviceManager::OnBeforeDisconnectDevice);
		
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}
		
#if !PLATFORM_WASM
		Registry->DiscoverDevices(2.f);
#endif
	}

	DeviceManager::~DeviceManager()
	{
		FCoreDelegates::OnUserLoginChangedEvent.RemoveAll(this);
		FDeviceRegistryPolicy::OnBeforeMapInputDeviceToUser().RemoveAll(this);
		FDeviceRegistryPolicy::OnBeforeDisconnectDevice().RemoveAll(this);
	}

	void DeviceManager::Tick(float DeltaTime)
	{
		const FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}
		
		PollAccumulator += DeltaTime;
		if (PollAccumulator >= PluginSettings::PollInterval)
		{
			if (Registry)
			{
#if PLATFORM_WASM
				Registry->DiscoverDevices(PluginSettings::PollInterval);
#endif
				PollAccumulator = 0.f;
				Registry->PushQueueUpdateInput(PluginSettings::PollInterval);
			}
		}
	}

	void DeviceManager::SendControllerEvents(float DeltaTime)
	{
		const FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}

		TArray<FInputDeviceId> OutInputDevices;
		OutInputDevices.Reset();
		IPlatformInputDeviceMapper::Get().GetAllConnectedInputDevices(OutInputDevices);
		for (const FInputDeviceId& Device : OutInputDevices)
		{
			const FPlatformUserId UserId = IPlatformInputDeviceMapper::Get().GetUserForInputDevice(Device);
			if (const int32 ControllerId = FPlatformMisc::GetUserIndexForPlatformUser(UserId); ControllerId == -1)
			{
				continue;
			}
			if (FValidateHelpers::IsDescriptorMatch(Device))
			{
				IGamepadBase* LibraryInstance = Registry->GetLibraryInstance(Device);
				if (!LibraryInstance)
				{
					continue;
				}

				FString ContextDrive = TEXT("DualSense");
				if (LibraryInstance->GetDeviceType() == EDSDeviceType::DualShock4)
				{
					ContextDrive = TEXT("DualShock4");
				}
				if (LibraryInstance->GetDeviceType() == EDSDeviceType::DualSenseEdge)
				{
					ContextDrive = TEXT("DualSenseEdge");
				}

				// GCDevice::DeviceManager
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 8
				FInputDeviceScope InputScope(this, TEXT("GCDevice::DeviceManager"), Device.GetId(), ContextDrive);
#endif

				FInputContext FrameInput;
				bool bIsComplete = Registry->GetInputContext(Device, FrameInput);
				if (!bIsComplete)
				{
					continue;
				}
				CheckEvents(FrameInput, UserId, Device, DeltaTime);
			}
		}
	}

	void DeviceManager::SendControllerEvents()
	{
		SendControllerEvents(PluginSettings::PollInterval);
	}

	void DeviceManager::SensorsImpl(FInputContext& FrameInput, const FPlatformUserId UserId, const FInputDeviceId InputDeviceId, float DeltaTime) const
	{
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}

		auto LibraryInstance = Registry->GetLibraryInstance(InputDeviceId);
		if (!LibraryInstance)
		{
			return;
		}

		auto SensorLibraryInstance = LibraryInstance->GetIGamepadSensors();
		if (!SensorLibraryInstance)
		{
			return;
		}

		if (!SensorLibraryInstance->IsEnabledMotionSensor())
		{
			return;
		}

		float RawGyroX = FrameInput.Gyroscope.X;
		float RawGyroY = FrameInput.Gyroscope.Y;
		float RawGyroZ = FrameInput.Gyroscope.Z;
		float RawAcclX = FrameInput.Accelerometer.X;
		float RawAcclY = FrameInput.Accelerometer.Y;
		float RawAcclZ = FrameInput.Accelerometer.Z;

		constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.0f;
		float G_Roll = (RawGyroZ * DEG_TO_RAD);
		float G_Pitch = (RawGyroX * DEG_TO_RAD);
		float G_Yaw = -(RawGyroY * DEG_TO_RAD);
		float A_Roll = RawAcclZ;
		float A_Pitch = RawAcclX;
		float A_Yaw = -RawAcclY;

		if (!FilterSensors.Contains(InputDeviceId))
		{
			TSharedPtr<FMadgwickAhrs> NewSensor = MakeShared<FMadgwickAhrs>(PluginSettings::MadgwickBeta);
			FilterSensors.Add(InputDeviceId, NewSensor);
		}

		FilterSensors[InputDeviceId]->UpdateImu(G_Roll, G_Pitch, G_Yaw, A_Roll, A_Pitch, A_Yaw, DeltaTime);

		float qw, qx, qy, qz;
		FilterSensors[InputDeviceId]->GetQuaternion(qw, qx, qy, qz);
		const FQuat RawSensorQuat = FQuat(qx, qy, qz, qw);
		FRotator TiltRotator = RawSensorQuat.Rotator();
		FVector UnrealGyro(G_Roll, G_Pitch, G_Yaw);
		FVector UnrealAccel(A_Roll, A_Pitch, A_Yaw);
		FVector UnrealTilt = FVector(TiltRotator.Roll, TiltRotator.Pitch, TiltRotator.Yaw);

		MessageHandler.Get().OnMotionDetected(UnrealTilt, UnrealGyro, RawSensorQuat.GetUpVector(), UnrealAccel, UserId, InputDeviceId);
	}
	
	void DeviceManager::TouchpadImpl(FInputContext& FrameInput, const FPlatformUserId UserId,
	                                 const FInputDeviceId InputDeviceId, float DeltaTime) const
	{
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}

		auto LibraryInstance = Registry->GetLibraryInstance(InputDeviceId);
		if (!LibraryInstance)
		{
			return;
		}

		auto TouchLibraryInstance = LibraryInstance->GetIGamepadTouch();
		if (!TouchLibraryInstance)
		{
			return;
		}
		
		// --- 1. Touch Handling ---
		if (TouchLibraryInstance->IsEnabledTouch() && !TouchLibraryInstance->IsEnabledGesture())
		{
			bool& bWasTouchDown = DeviceTouchStates.FindOrAdd(InputDeviceId.GetId(), false);

			FVector2D Vec(FrameInput.TouchPosition.X, FrameInput.TouchPosition.Y);
			FVector2D VecRelative(FrameInput.TouchRelative.X, FrameInput.TouchRelative.Y);
			if (FrameInput.bIsTouching && !bWasTouchDown)
			{
				MessageHandler->OnTouchStarted(nullptr, Vec, 1.0f, 0, UserId, InputDeviceId);
				MessageHandler->OnTouchStarted(nullptr, VecRelative, 1.0f, 1, UserId, InputDeviceId);
			}
			else if (FrameInput.bIsTouching && bWasTouchDown)
			{
				MessageHandler->OnTouchMoved(Vec, 1.0f, 0, UserId, InputDeviceId);
				MessageHandler->OnTouchMoved(VecRelative, 1.0f, 1, UserId, InputDeviceId);
			}
			else if (!FrameInput.bIsTouching && bWasTouchDown)
			{
				MessageHandler->OnTouchEnded(Vec, 0, UserId, InputDeviceId);
				MessageHandler->OnTouchEnded(VecRelative, 1, UserId, InputDeviceId);
			}

			bWasTouchDown = FrameInput.bIsTouching;
		}

		// --- 2. Gesture Mapping (Two-Finger Zoom) ---
		if (TouchLibraryInstance->IsEnabledGesture() && PluginSettings::GestureEvent == EGamepadGestureEvent::Zoom)
		{
			float& Radius = CenterRadius.FindOrAdd(InputDeviceId.GetId(), 0.f);
			float& Magnify = DeviceGestureMagnify.FindOrAdd(InputDeviceId.GetId(), 0.0f);
			bool& bWasGestureDown = DeviceTouchStates.FindOrAdd(InputDeviceId.GetId(), false);
			uint32& SkippedFrameNum = DeviceSkippedFrameNum.FindOrAdd(InputDeviceId.GetId(), 0);
			
			float DeadZone = PluginSettings::DeadZoneGestureEvents;
			if (FrameInput.TouchFingerCount == 2 && !bWasGestureDown)
			{
				Magnify = 0.0f;

				FVector2D TouchRelative(FrameInput.TouchRelative.X, FrameInput.TouchRelative.Y);
				FVector2D TouchPosition(FrameInput.TouchPosition.X, FrameInput.TouchPosition.Y);
				FVector2D CenterPosition = (TouchRelative + TouchPosition) * 0.5f;
				Radius = CenterPosition.X;

#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
				MessageHandler->OnNativeGestureBegin(
					EGestureEvent::Magnify,
					FVector2D(0.f, 0.f),
					0.f,
					false,
					UserId,
					InputDeviceId
				);
#else
				MessageHandler->OnBeginGesture();
#endif
			}
			else if (FrameInput.TouchFingerCount == 2 && bWasGestureDown)
			{
				if (SkippedFrameNum < PluginSettings::SkipsGestureEventsFrame)
				{
					SkippedFrameNum++;
					return;
				}
				SkippedFrameNum = 0;

				FVector2D TouchRelative(FrameInput.TouchRelative.X, FrameInput.TouchRelative.Y);
				FVector2D TouchPosition(FrameInput.TouchPosition.X, FrameInput.TouchPosition.Y);
				FVector2D CenterPosition = (TouchRelative + TouchPosition) * 0.5f;

				if (abs(Radius - CenterPosition.X) > DeadZone)
				{
					if (Radius > CenterPosition.X)
					{
						Magnify = -1.f;
					}
					else
					{
						Magnify = 1.f;
					}
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
					MessageHandler->OnNativeGestureUpdate(
						EGestureEvent::Magnify,
						FVector2D(Magnify, 0.f),
						0.f,
						false,
						UserId,
						InputDeviceId
					);
#else
					MessageHandler->OnTouchGesture(EGestureEvent::Magnify, FVector2D(Magnify, 0.f), 0.f, false);
#endif
					Radius = CenterPosition.X;
				}
				else
				{
				}
			}
			else if (bWasGestureDown && FrameInput.TouchFingerCount < 2)
			{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
				MessageHandler->OnNativeGestureEnd(
					EGestureEvent::Magnify,
					FVector2D(0.f, 0.f),
					0.f,
					false,
					UserId,
					InputDeviceId
				);
#else
				MessageHandler->OnEndGesture();
#endif
			}
			bWasGestureDown = FrameInput.bIsTouching;
		}
		else if (TouchLibraryInstance->IsEnabledGesture() && PluginSettings::GestureEvent == EGamepadGestureEvent::Scroll)
		{
			// implements Scroll gesture mapping here if needed
		}
	}

	void DeviceManager::CheckEvents(FInputContext& FrameInput, const FPlatformUserId UserId, const FInputDeviceId InputDeviceId, float DeltaTime) const
	{
		CheckButtonInput(UserId, InputDeviceId, FName("PS_Button"), FrameInput.bPSButton);
		if (FrameInput.bPSButton)
		{
			if (!PSButtonHoldTimes.Contains(InputDeviceId))
			{
				PSButtonHoldTimes.Add(InputDeviceId, 0.f);
			}
			else
			{
				PSButtonHoldTimes[InputDeviceId] += DeltaTime;
				const float HoldTime = PSButtonHoldTimes[InputDeviceId];
				if (HoldTime >= DS5PSButtonDisconnectHoldSeconds)
				{
					CheckButtonInput(UserId, InputDeviceId, FName("PS_Button"), false);
					FDeviceRegistry::Disconnect(InputDeviceId);
					return;
				}
			}
		}
		else if (PSButtonHoldTimes.Contains(InputDeviceId))
		{
			PSButtonHoldTimes.Remove(InputDeviceId);
		}
		
		
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftStickLeft, FrameInput.bLeftAnalogLeft);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftStickRight, FrameInput.bLeftAnalogRight);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftStickDown, FrameInput.bLeftAnalogDown);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftStickUp, FrameInput.bLeftAnalogUp);

		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightStickLeft, FrameInput.bRightAnalogLeft);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightStickRight, FrameInput.bRightAnalogRight);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightStickDown, FrameInput.bRightAnalogDown);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightStickUp, FrameInput.bRightAnalogUp);

		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::LeftAnalogX, UserId, InputDeviceId, FrameInput.LeftAnalog.X);
		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::LeftAnalogY, UserId, InputDeviceId, FrameInput.LeftAnalog.Y);
		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::RightAnalogX, UserId, InputDeviceId, FrameInput.RightAnalog.X);
		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::RightAnalogY, UserId, InputDeviceId, FrameInput.RightAnalog.Y);

		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::LeftTriggerAnalog, UserId, InputDeviceId, FrameInput.LeftTriggerAnalog);
		MessageHandler.Get().OnControllerAnalog(FGamepadKeyNames::RightTriggerAnalog, UserId, InputDeviceId, FrameInput.RightTriggerAnalog);

		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::FaceButtonBottom, FrameInput.bCross);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::FaceButtonLeft, FrameInput.bSquare);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::FaceButtonRight, FrameInput.bCircle);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::FaceButtonTop, FrameInput.bTriangle);

		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::DPadUp, FrameInput.bDpadUp);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::DPadDown, FrameInput.bDpadDown);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::DPadLeft, FrameInput.bDpadLeft);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::DPadRight, FrameInput.bDpadRight);

		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftShoulder, FrameInput.bLeftShoulder);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightShoulder, FrameInput.bRightShoulder);

		// mapped urenal native gamepad Start and Select
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::SpecialRight, FrameInput.bStart);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::SpecialLeft, FrameInput.bShare);

		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftTriggerThreshold, FrameInput.bLeftTriggerThreshold);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightTriggerThreshold, FrameInput.bRightTriggerThreshold);

		// mapped urenal native gamepad Push Stick
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::LeftThumb, FrameInput.bLeftStick);
		CheckButtonInput(UserId, InputDeviceId, FGamepadKeyNames::RightThumb, FrameInput.bRightStick);

		// Custom map keys
		CheckButtonInput(UserId, InputDeviceId, FName("PS_PushLeftStick"), FrameInput.bLeftStick);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_PushRightStick"), FrameInput.bRightStick);

		CheckButtonInput(UserId, InputDeviceId, FName("PS_Mic"), FrameInput.bMute);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_TouchButton"), FrameInput.bTouch);

		CheckButtonInput(UserId, InputDeviceId, FName("PS_FunctionL"), FrameInput.bFn1);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_FunctionR"), FrameInput.bFn2);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_PaddleL"), FrameInput.bPaddleLeft);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_PaddleR"), FrameInput.bPaddleRight);

		CheckButtonInput(UserId, InputDeviceId, FName("PS_Menu"), FrameInput.bStart);
		CheckButtonInput(UserId, InputDeviceId, FName("PS_Share"), FrameInput.bShare);

		SensorsImpl(FrameInput, UserId, InputDeviceId, DeltaTime);
		TouchpadImpl(FrameInput, UserId, InputDeviceId, DeltaTime);
	}

	void DeviceManager::CheckButtonInput(const FPlatformUserId UserId, const FInputDeviceId InputDeviceId, const FName ButtonName, const bool IsButtonPressed) const
	{
		auto& Buttons = DeviceButtons.FindOrAdd(InputDeviceId.GetId());
		bool& PreviousState = Buttons.FindOrAdd(ButtonName);
		if (IsButtonPressed && !PreviousState)
		{
			MessageHandler.Get().OnControllerButtonPressed(ButtonName, UserId, InputDeviceId, false);
		}

		if (!IsButtonPressed && PreviousState)
		{
			MessageHandler.Get().OnControllerButtonReleased(ButtonName, UserId, InputDeviceId, false);
		}

		PreviousState = IsButtonPressed;
	}

	void DeviceManager::SetDeviceProperty(int32 ControllerId, const FInputDeviceProperty* Property)
	{
		if (!Property)
		{
			return;
		}

		// Handle Request_Device_Update from WM_DEVICECHANGE to trigger immediate device scan.
		static const FName RequestDeviceUpdateName(TEXT("Request_Device_Update"));
		if (Property->Name == RequestDeviceUpdateName)
		{
			FDeviceRegistry::Get()->DiscoverDevices(2.f);
			return;
		}
		
		if (Property->Name == FInputDeviceLightColorProperty::PropertyName())
		{
			const FInputDeviceLightColorProperty* ColorProperty = static_cast<const FInputDeviceLightColorProperty*>(Property);
			SetLightColor(ControllerId, ColorProperty->Color);
		}
	}

	void DeviceManager::SetHapticFeedbackValues(const int32 ControllerId, const int32 Hand, const FHapticFeedbackValues& Values)
	{
	}

	void DeviceManager::SetChannelValues(int32 ControllerId, const FForceFeedbackValues& Values)
	{
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}
		
		TArray<FInputDeviceId> Devices;
		IPlatformInputDeviceMapper::Get().GetAllInputDevicesForUser(
			FPlatformUserId::CreateFromInternalId(ControllerId),
			Devices);

		for (FInputDeviceId Device : Devices)
		{
			if (IGamepadBase* Gamepad = Registry->GetLibraryInstance(Device))
			{
				auto GetRumbleByte = [](const float Small, const float Large) -> std::uint8_t {
					std::uint8_t SmallNib = FMath::Clamp(Small, 0.f, 1.f) * 255;
					std::uint8_t LargeNib = FMath::Clamp(Large, 0.f, 1.f) * 255;
					return FMath::Max(LargeNib, SmallNib);
				};

				const std::uint8_t LeftRumble = GetRumbleByte(Values.LeftSmall, Values.LeftLarge);
				const std::uint8_t RightRumble = GetRumbleByte(Values.RightSmall, Values.RightLarge);
				if (auto* Rumble = Gamepad->GetIGamepadRumbles())
				{
					Rumble->SetVibration(LeftRumble, RightRumble);
					if (auto* it = VibrationChanges.Find(ControllerId))
					{
						if (it->GetData()[0] == LeftRumble && it->GetData()[1] == RightRumble)
						{
							return;
						}

						*it = {LeftRumble, RightRumble};
						Gamepad->UpdateOutput();
						return;
					}

					VibrationChanges.Add(ControllerId, {LeftRumble, RightRumble});
				}
			}
		}
	}

	void DeviceManager::SetLightColor(const int32 ControllerId, const FColor Color)
	{
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}
		
		TArray<FInputDeviceId> Devices;
		IPlatformInputDeviceMapper::Get().GetAllInputDevicesForUser(
			FPlatformUserId::CreateFromInternalId(ControllerId),
			Devices);

		for (FInputDeviceId Device : Devices)
		{
			if (IGamepadBase* Gamepad = Registry->GetLibraryInstance(Device))
			{
				if (auto* Light = Gamepad->GetIGamepadLightbar())
				{
					Light->SetLightbar({Color.R, Color.G, Color.B, Color.A});
					Gamepad->UpdateOutput();
				}
			}
		}
	}

	void DeviceManager::ResetLightColor(int32 ControllerId)
	{
		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}
		
		TArray<FInputDeviceId> Devices;
		IPlatformInputDeviceMapper::Get().GetAllInputDevicesForUser(
			FPlatformUserId::CreateFromInternalId(ControllerId),
			Devices);

		for (FInputDeviceId Device : Devices)
		{
			if (FValidateHelpers::IsDescriptorMatch(Device))
			{
				if (IGamepadBase* Gamepad = Registry->GetLibraryInstance(Device))
				{
					if (auto* Light = Gamepad->GetIGamepadLightbar())
					{
						Light->ResetLights();
						Gamepad->UpdateOutput();
					}
				}
			}
		}
	}

	bool DeviceManager::IsGamepadAttached() const
	{
		return true;
	}

	void DeviceManager::OnUserLoginChangedEvent(bool bLoggedIn, int32 UserId, int32 UserIndex)
	{
		const FPlatformUserId PlatformUserId = FPlatformUserId::CreateFromInternalId(UserId);
		if (!bLoggedIn)
		{
			TArray<FInputDeviceId> OutInputDevices;
			OutInputDevices.Reset();

			IPlatformInputDeviceMapper::Get().GetAllInputDevicesForUser(PlatformUserId, OutInputDevices);
			for (const FInputDeviceId& DeviceId : OutInputDevices)
			{
				IPlatformInputDeviceMapper::Get().Internal_MapInputDeviceToUser(DeviceId, PlatformUserId, EInputDeviceConnectionState::Disconnected);
			}
		}
	}

	void DeviceManager::OnBeforeMapInputDeviceToUser(FInputDeviceId GamepadId, FPlatformUserId UserId, EInputDeviceConnectionState ConnectionState)
	{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 7
		if (ConnectionState != EInputDeviceConnectionState::Connected)
		{
			return;
		}

		FDeviceRegistry* Registry = FDeviceRegistry::Get();
		if (!Registry)
		{
			return;
		}

		if (IGamepadBase* Lib = Registry->GetLibraryInstance(GamepadId))
		{
			FString ContextDrive = TEXT("DualSense");
			if (Lib->GetDeviceType() == EDSDeviceType::DualShock4)
			{
				ContextDrive = TEXT("DualShock4");
			}
			if (Lib->GetDeviceType() == EDSDeviceType::DualSenseEdge)
			{
				ContextDrive = TEXT("DualSenseEdge");
			}

			FInputDeviceDescriptor Descriptor;
			Descriptor.HardwareDeviceHandle = GamepadId;
			Descriptor.HardwareDeviceIdentifier = FName(*ContextDrive);
			Descriptor.InputDeviceName = FName("GCDevice::DeviceManager");
			if (FInputDeviceRegistry::FindDescriptor(GamepadId) != Descriptor)
			{
				FInputDeviceRegistry::RegisterDevice(Descriptor);
			}
		}
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 3 && ENGINE_MINOR_VERSION < 8
		if (auto* Gamepad = FDeviceRegistry::Get()->GetLibraryInstance(GamepadId); Gamepad)
		{
			FName ContextDrive = TEXT("DualSense");
			if (Gamepad->GetDeviceType() == EDSDeviceType::DualShock4)
			{
				ContextDrive = TEXT("DualShock4");
			}
			if (Gamepad->GetDeviceType() == EDSDeviceType::DualSenseEdge)
			{
				ContextDrive = TEXT("DualSenseEdge");
			}

			FHardwareDeviceIdentifier HardwareIdentifier;
			HardwareIdentifier.InputClassName = FName("GCDevice::DeviceManager");
			HardwareIdentifier.PrimaryDeviceType = EHardwareDevicePrimaryType::Gamepad;
			HardwareIdentifier.HardwareDeviceIdentifier = ContextDrive;
			if (UInputPlatformSettings* PlatformSettings = UInputPlatformSettings::Get())
			{
				PlatformSettings->AddHardwareDeviceIdentifier(HardwareIdentifier);
			}
		}
#endif

		IPlatformInputDeviceMapper::Get().Internal_MapInputDeviceToUser(GamepadId, UserId, EInputDeviceConnectionState::Connected);
	}

	void DeviceManager::OnBeforeDisconnectDevice(FInputDeviceId GamepadId, EInputDeviceConnectionState ConnectionState)
	{
		if (ConnectionState != EInputDeviceConnectionState::Disconnected)
		{
			return;
		}

		if (IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(GamepadId) == EInputDeviceConnectionState::Disconnected)
		{
			return;
		}
		
		UE_LOG(LogDualSense, Log, TEXT("OnBeforeDisconnectDevice: %d"), GamepadId.GetId());
		FPlatformUserId UserId = IPlatformInputDeviceMapper::Get().GetUserForInputDevice(GamepadId);
		IPlatformInputDeviceMapper::Get().Internal_MapInputDeviceToUser(GamepadId, UserId, EInputDeviceConnectionState::Disconnected);
	}
} // namespace GCDevice
