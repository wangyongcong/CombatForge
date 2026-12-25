#pragma once

#include "CoreMinimal.h"

#if !defined(PLATFORM_WASM)
	#define PLATFORM_WASM 0
#endif

#include "GCore/Templates/TGenericHardwareInfo.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"
#include "GImplementations/Utils/GamepadSensors.h"
#include "Helpers/DualSenseLog.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#if PLATFORM_WASM
#include <emscripten.h>
#endif

namespace FWebPlatform
{
	/** Shared slot written by WebHID and read by the GamepadCore worker. */
	struct FSharedDeviceSlot
	{
		std::atomic<bool> bConnected{false};
		std::atomic<bool> bAuthorized{false};
		std::atomic<uint32_t> SequenceNumber{0};
		std::atomic<bool> bFeatureReady{false};
		std::atomic<bool> bFeatureConfigured{false};
		uint8_t ConnectionType = 0;
		uint8_t DeviceType = 3;
		uint8_t InputBuffer[547] = {};
		uint8_t FeatureBuffer[41] = {};
	};

	inline std::array<FSharedDeviceSlot, 4> SharedDeviceSlots;

#if PLATFORM_WASM
	inline void RegisterWebHIDSlots()
	{
		for (int32 SlotIndex = 0; SlotIndex < static_cast<int32>(SharedDeviceSlots.size()); ++SlotIndex)
		{
			FSharedDeviceSlot& Slot = SharedDeviceSlots[SlotIndex];
			MAIN_THREAD_EM_ASM({
				window.GCWebHID = window.GCWebHID || {};
				window.GCWebHID.devices = window.GCWebHID.devices || new Array(4).fill(null);
				window.GCWebHID.slots = window.GCWebHID.slots || [];
				window.GCWebHID.authorized = window.GCWebHID.authorized || false;
				window.GCWebHID.requestDevice = window.GCWebHID.requestDevice || null;
				const SONY_VENDOR_ID = 0x054C;
				const STANDARD_HID_BUFFER_SIZE = 78;
				const DUALSHOCK4_BLUETOOTH_BUFFER_SIZE = 547;
				const USB_CONNECTION_TYPE = 0;
				const BLUETOOTH_CONNECTION_TYPE = 1;
				const DUALSENSE_DEVICE_TYPE = 0;
				const DUALSENSE_EDGE_DEVICE_TYPE = 1;
				const DUALSHOCK4_DEVICE_TYPE = 2;
				const SONY_HID_FILTERS = [];
				const addSonyHIDFilter = productId => {
					const filter = {};
					filter.vendorId = SONY_VENDOR_ID;
					filter.productId = productId;
					SONY_HID_FILTERS.push(filter);
				};
				addSonyHIDFilter(0x0ce6);
				addSonyHIDFilter(0x0df2);
				addSonyHIDFilter(0x05c4);
				addSonyHIDFilter(0x09cc);

				const getDeviceType = device => {
					switch (device.productId) {
						case 0x0ce6: return DUALSENSE_DEVICE_TYPE;
						case 0x0df2: return DUALSENSE_EDGE_DEVICE_TYPE;
						case 0x05c4:
						case 0x09cc: return DUALSHOCK4_DEVICE_TYPE;
						default: return 3;
					}
				};

				const isBluetoothReport = (deviceType, reportId, payloadSize) =>
					(reportId === 0x31 || reportId === 0x11 || payloadSize >= 500) &&
					(deviceType === DUALSENSE_DEVICE_TYPE ||
					 deviceType === DUALSENSE_EDGE_DEVICE_TYPE ||
					 deviceType === DUALSHOCK4_DEVICE_TYPE);

				const asNumber = value => typeof value === 'bigint' ? Number(value) : value;
				const idx = $0;
				window.GCWebHID.slots[idx] = {};
				window.GCWebHID.slots[idx].connectedPtr = asNumber($1);
				window.GCWebHID.slots[idx].authorizedPtr = asNumber($2);
				window.GCWebHID.slots[idx].seqPtr = asNumber($3);
				window.GCWebHID.slots[idx].featureReadyPtr = asNumber($4);
				window.GCWebHID.slots[idx].featureConfiguredPtr = asNumber($5);
				window.GCWebHID.slots[idx].connTypePtr = asNumber($6);
				window.GCWebHID.slots[idx].deviceTypePtr = asNumber($7);
				window.GCWebHID.slots[idx].bufferPtr = asNumber($8);
				window.GCWebHID.slots[idx].featurePtr = asNumber($9);

				if (!window.GCWebHID.requestDevice) {
					window.GCWebHID.requestDevice = async function() {
						const devices = await navigator.hid.requestDevice({filters: SONY_HID_FILTERS});
						window.GCWebHID.authorized = devices.length > 0;

						for (const device of devices) {
							if (!device.opened) await device.open();
							
							const slotIdx = window.GCWebHID.devices.findIndex(d => d === null);
							if (slotIdx === -1 || !window.GCWebHID.slots[slotIdx]) break;

							window.GCWebHID.devices[slotIdx] = device;
							const slot = window.GCWebHID.slots[slotIdx];
							const deviceType = getDeviceType(device);
							slot.deviceType = deviceType;
							slot.inputReady = false;
							HEAPU8[slot.deviceTypePtr] = deviceType;
							HEAPU8[slot.connTypePtr] = USB_CONNECTION_TYPE;
							const authorizedArgs = [];
							authorizedArgs.push(HEAPU8);
							authorizedArgs.push(slot.authorizedPtr);
							authorizedArgs.push(1);
							Atomics.store.apply(Atomics, authorizedArgs);
							
							slot.reportCount = 0;
							const featureResetArgs = [];
							
							featureResetArgs.push(HEAPU8);
							featureResetArgs.push(slot.featureReadyPtr);
							featureResetArgs.push(0);
							Atomics.store.apply(Atomics, featureResetArgs);
							
							const configuredResetArgs = [];
							configuredResetArgs.push(HEAPU8);
							configuredResetArgs.push(slot.featureConfiguredPtr);
							configuredResetArgs.push(0);
							Atomics.store.apply(Atomics, configuredResetArgs);
							

							const featureReportId = deviceType === DUALSHOCK4_DEVICE_TYPE &&
								device.collections.some(collection => collection.inputReports &&
									collection.inputReports.some(report => report.reportId === 0x11)) ? 0x05
								: (deviceType === DUALSHOCK4_DEVICE_TYPE ? 0x02 : 0x05);
							
							const featureReportSize = featureReportId === 0x02 ? 37 : 41;
							device.sendFeatureReport(featureReportId, new Uint8Array(featureReportSize - 1)).then(() => {
								return device.receiveFeatureReport(featureReportId);
							}).then(data => {
								const featureView = new Uint8Array(data.buffer, data.byteOffset, data.byteLength);
								HEAPU8.fill(0, slot.featurePtr, slot.featurePtr + 41);
								HEAPU8[slot.featurePtr] = featureReportId;
								HEAPU8.set(featureView.subarray(0, featureReportSize - 1), slot.featurePtr + 1);
								const featureReadyArgs = [];
								featureReadyArgs.push(HEAPU8);
								featureReadyArgs.push(slot.featureReadyPtr);
								featureReadyArgs.push(1);
								Atomics.store.apply(Atomics, featureReadyArgs);
								
								device.addEventListener('inputreport', event => {
									if (event.data.byteLength < 32)
									{
										return;
									}
								
									const view = new Uint8Array(
										event.data.buffer,
										event.data.byteOffset,
										event.data.byteLength);
								
									slot.reportCount++;
								
									const bluetooth = isBluetoothReport(deviceType, event.reportId, view.byteLength);
									const reportSize = deviceType === DUALSHOCK4_DEVICE_TYPE && bluetooth
										? DUALSHOCK4_BLUETOOTH_BUFFER_SIZE
										: (bluetooth ? STANDARD_HID_BUFFER_SIZE : 64);
									const payloadLength = Math.min(view.byteLength, reportSize - 1);
									HEAPU8[slot.connTypePtr] = bluetooth ? BLUETOOTH_CONNECTION_TYPE : USB_CONNECTION_TYPE;
									HEAPU8.fill(0, slot.bufferPtr, slot.bufferPtr + DUALSHOCK4_BLUETOOTH_BUFFER_SIZE);
									HEAPU8[slot.bufferPtr] = event.reportId;
									HEAPU8.set(view.subarray(0, payloadLength), slot.bufferPtr + 1);
									slot.inputReportSize = reportSize;
								
									const addArgs = [];
									addArgs.push(HEAPU32);
									addArgs.push(slot.seqPtr >> 2);
									addArgs.push(1);
									Atomics.add.apply(Atomics, addArgs);
								});
							}).catch(() => {
								console.log("error reporting feature report for device", device.productName);
							});
							

							device.addEventListener('disconnect', () => {
								const disconnectArgs = [];
								disconnectArgs.push(HEAPU8);
								disconnectArgs.push(slot.connectedPtr);
								disconnectArgs.push(0);
								Atomics.store.apply(Atomics, disconnectArgs);
								const authorizationDisconnectArgs = [];
								authorizationDisconnectArgs.push(HEAPU8);
								authorizationDisconnectArgs.push(slot.authorizedPtr);
								authorizationDisconnectArgs.push(0);
								Atomics.store.apply(Atomics, authorizationDisconnectArgs);
								const featureDisconnectArgs = [];
								featureDisconnectArgs.push(HEAPU8);
								featureDisconnectArgs.push(slot.featureReadyPtr);
								featureDisconnectArgs.push(0);
								Atomics.store.apply(Atomics, featureDisconnectArgs);
								window.GCWebHID.devices[slotIdx] = null;
							});
						}
						return devices;
					};
				}
			},
			SlotIndex,
			&Slot.bConnected,
			&Slot.bAuthorized,
			&Slot.SequenceNumber,
			&Slot.bFeatureReady,
			&Slot.bFeatureConfigured,
			&Slot.ConnectionType,
			&Slot.DeviceType,
			Slot.InputBuffer,
			Slot.FeatureBuffer);
		}
	}
#endif

	struct FWebHardwarePolicy
	{
		FWebHardwarePolicy()
		{
#if PLATFORM_WASM
			RegisterWebHIDSlots();			
#endif
		}

		void Detect(std::vector<FDeviceContext>& Devices)
		{
			for (int32 SlotIndex = 0; SlotIndex < static_cast<int32>(SharedDeviceSlots.size()); ++SlotIndex)
			{
				FSharedDeviceSlot& Slot = SharedDeviceSlots[SlotIndex];
				if (!Slot.bAuthorized.load(std::memory_order_acquire) ||
					!Slot.bFeatureReady.load(std::memory_order_acquire))
				{
					continue;
				}
				
				FDeviceContext Context;
				FCStringAnsi::Strncpy(
					Context.Path,
					TCHAR_TO_ANSI(*FString::Printf(TEXT("webhid://slot_%d"), SlotIndex)),
					sizeof(Context.Path));
				
				
				Context.IsConnected = Slot.bConnected.load(std::memory_order_acquire);
				Context.DeviceType = static_cast<EDSDeviceType>(Slot.DeviceType);
				Context.Handle = reinterpret_cast<FPlatformDeviceHandle>(static_cast<uintptr_t>(SlotIndex + 100));
				Context.ConnectionType = Slot.ConnectionType == 1
					? EDSDeviceConnection::Bluetooth
					: EDSDeviceConnection::Usb;

				if (!Slot.bConnected.load(std::memory_order_acquire))
				{
					if (!ConfigureFeatures(&Context))
					{
						continue;
					}

					auto* Registry = FDeviceRegistry::Get();
					if (!Registry)
					{
						continue;
					}

					Context.IsConnected = true;
					Registry->CreateDevice(Context);
					Slot.bConnected.store(true, std::memory_order_release);
				}

				Devices.push_back(Context);
			}
		}

		bool CreateHandle(FDeviceContext* Context)
		{
			ConfigureFeatures(Context);
			return true;
		}

		void InvalidateHandle(FDeviceContext* Context)
		{
			if (Context)
			{
				const int32 SlotIndex = GetSlotIndex(Context);
				if (SlotIndex >= 0)
				{
					FSharedDeviceSlot& Slot = SharedDeviceSlots[SlotIndex];
					Slot.bConnected.store(false, std::memory_order_release);
					Slot.bAuthorized.store(false, std::memory_order_release);
					Slot.bFeatureReady.store(false, std::memory_order_release);
					Slot.bFeatureConfigured.store(false, std::memory_order_release);
					Slot.ConnectionType = 0;
					Slot.DeviceType = 3;
					std::memset(Slot.InputBuffer, 0, sizeof(Slot.InputBuffer));
					std::memset(Slot.FeatureBuffer, 0, sizeof(Slot.FeatureBuffer));
				}
				Context->Handle = INVALID_PLATFORM_HANDLE;
				Context->IsConnected = false;
				std::memset(Context->GetRawOutputBuffer(), 0, 78);
				std::memset(Context->Buffer, 0, sizeof(Context->Buffer));
				std::memset(Context->BufferDS4, 0, sizeof(Context->BufferDS4));
				std::memset(Context->BufferHapitcs, 0, sizeof(Context->BufferHapitcs));
				std::memset(Context->Path, 0, sizeof(Context->Path));
			}
		}

		void Read(FDeviceContext* Context)
		{
			const int32 SlotIndex = GetSlotIndex(Context);
			if (SlotIndex < 0)
			{
				return;
			}

			FSharedDeviceSlot& Slot = SharedDeviceSlots[SlotIndex];
			if (!Slot.bConnected.load(std::memory_order_acquire) ||
				!Slot.bFeatureConfigured.load(std::memory_order_acquire))
			{
				Context->IsConnected = false;
				return;
			}

			Context->ConnectionType = Slot.ConnectionType == 1
				? EDSDeviceConnection::Bluetooth
				: EDSDeviceConnection::Usb;
			Context->DeviceType = static_cast<EDSDeviceType>(Slot.DeviceType);

			const bool bDualShock4Bluetooth = Slot.DeviceType == static_cast<uint8_t>(EDSDeviceType::DualShock4) && Slot.ConnectionType == 1;
			const size_t ReportSize = bDualShock4Bluetooth
				? 547
				: (Slot.ConnectionType == 1 ? 78 : 64);
			if (bDualShock4Bluetooth)
			{
				std::memcpy(Context->BufferDS4, Slot.InputBuffer, ReportSize);
			}
			else
			{
				std::memcpy(Context->Buffer, Slot.InputBuffer, ReportSize);
			}
		}

		bool ConfigureFeatures(FDeviceContext* Context)
		{
			const int32 SlotIndex = GetSlotIndex(Context);
			if (SlotIndex < 0)
			{
				return false;
			}

			FSharedDeviceSlot& Slot = SharedDeviceSlots[SlotIndex];
			if (Slot.bFeatureConfigured.load(std::memory_order_acquire))
			{
				return true;
			}

			FGamepadCalibration Calibration;
			if (Context->DeviceType == EDSDeviceType::DualShock4)
			{
				FGamepadSensors::DualShockCalibrationSensors(Slot.FeatureBuffer, Calibration);
			}
			else
			{
				FGamepadSensors::DualSenseCalibrationSensors(Slot.FeatureBuffer, Calibration);
			}

			Context->Calibration = Calibration;
			Slot.bFeatureConfigured.store(true, std::memory_order_release);
			return true;
		}

		void Write(FDeviceContext* Context)
		{
			UE_LOG(LogDualSense, Warning, TEXT("Writing to device context"));
			if (!Context)
			{
				return;
			}

			const uintptr_t DeviceHandle = reinterpret_cast<uintptr_t>(Context->Handle);
			if (DeviceHandle < 100 || DeviceHandle >= 100 + SharedDeviceSlots.size())
			{
				return;
			}

			const FSharedDeviceSlot& Slot = SharedDeviceSlots[DeviceHandle - 100];
			const size_t ReportSize = Slot.DeviceType == static_cast<uint8_t>(EDSDeviceType::DualShock4)
				? 32
				: (Slot.ConnectionType == 1 ? 78 : 74);
			
#if PLATFORM_WASM
			MAIN_THREAD_ASYNC_EM_ASM({
				const asNumber = value => typeof value === 'bigint' ? Number(value) : value;
				const handle = asNumber($0);
				const slotIdx = handle - 100;
				const ptr = asNumber($1);
				const len = asNumber($2);
				const reportId = HEAPU8[ptr];
				const reportData = new Uint8Array(Math.max(0, len - 1));
				reportData.set(HEAPU8.subarray(ptr + 1, ptr + len));
				const device = window.GCWebHID && window.GCWebHID.devices[slotIdx];
				if (!device) {
					console.error('[WebHID] Device not found for handle:', handle);
					return;
				}

				
				console.info('[WebHID] Sending Buffer:', reportData);
				device.sendReport(reportId, reportData)
					.then(() => console.info('[WebHID] Report sent. Handle:', handle, 'Report ID:', reportId, 'Bytes:', len))
					.catch(error => console.error('[WebHID] Error sending report:', error));
			}, static_cast<int32>(DeviceHandle), Context->GetRawOutputBuffer(), ReportSize);
#else
			(void)Context;
#endif
		}

		void ProcessAudioHaptic(FDeviceContext* Context)
		{
			(void)Context;
		}

	private:
		static int32 GetSlotIndex(const FDeviceContext* Context)
		{
			if (!Context)
			{
				UE_LOG(LogDualSense, Error, TEXT("Invalid WebHID context"));
				return INDEX_NONE;
			}
			return reinterpret_cast<uintptr_t>(Context->Handle) - 100;
		}
	};

	using FWebHardware = GamepadCore::TGenericHardwareInfo<FWebHardwarePolicy>;
}
