// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadCore - Plugin to support DualSense controller on Windows.
// Planned Release Year: 2026
#pragma once
#include "GCore/Interfaces/IDeviceRegistry.h"
#include "GCore/Interfaces/IPlatformHardware.h"
#include "GCore/Types/Structs/Context/DeviceContext.h"
#include "GImplementations/Libraries/DualSense/DualSenseLibrary.h"
#include "GImplementations/Libraries/DualShock/DualShockLibrary.h"
#include <chrono>
#include <condition_variable>
#include <concepts>
#include <cstdint>
#include <future>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>
#include <unordered_map>
#include <memory>

class IGamepadBase;

namespace GamepadCore
{
	template<typename T>
	concept CDeviceRegistryPolicy = requires(typename T::EngineIdType id)
	{
		typename T::EngineIdType;

		{ T::AllocEngineDevice() } -> std::same_as<typename T::EngineIdType>;

		{ T::DisconnectDevice(id) } -> std::same_as<void>;

		{ T::DispatchNewGamepad(id) } -> std::same_as<void>;
	};

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	class TBasicDeviceRegistry : public IDeviceRegistry
	{
		// Device Engine type
		using EngineIdType = typename DeviceRegistryPolicy::EngineIdType;
		std::unordered_map<std::string, typename DeviceRegistryPolicy::EngineIdType> HistoryDevices{};
		std::unordered_set<typename DeviceRegistryPolicy::EngineIdType, typename DeviceRegistryPolicy::Hasher> WaitingSignalDisconnectedDevice{};
		std::unordered_map<typename DeviceRegistryPolicy::EngineIdType, std::unique_ptr<IGamepadBase>, typename DeviceRegistryPolicy::Hasher> LibraryInstances{};

		bool InScan = false;
		float TimeAccumulator = 0.0f;
		const float DetectionInterval = 1.f;

		std::mutex RegistryMutex;
		std::mutex QueueMutex;
		std::condition_variable QueueCondition;
		std::queue<float> InputQueue;
		std::jthread IoTask;

	public:
		TBasicDeviceRegistry()
		{
			IoTask = std::jthread([this](std::stop_token StopToken) { RunIoTask(StopToken); });
		}

		~TBasicDeviceRegistry() override
		{
			IoTask.request_stop();
			QueueCondition.notify_all();
		}

		DeviceRegistryPolicy Policy;

		IGamepadBase* GetLibrary(EngineIdType DeviceId);

		bool GetInputContext(EngineIdType DeviceId, FInputContext& FrameInput);

		void PlugAndPlay(float DeltaTime) override;

		void PushQueueUpdateInput(float DeltaTime);

		void PushQueueUpdateOutput();

		void RequestImmediateDetection();

		void CreateDevice(FDeviceContext& Context);

		void RemoveLibraryInstance(EngineIdType DeviceId);

	private:
		void RunIoTask(std::stop_token StopToken);

		void ApplyDetectedDevices();

		void CreateLibrary(FDeviceContext& Context);
	};

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	IGamepadBase* TBasicDeviceRegistry<DeviceRegistryPolicy>::GetLibrary(EngineIdType DeviceId)
	{
		if (const auto It = LibraryInstances.find(DeviceId); It != LibraryInstances.end())
		{
			return It->second.get();
		}
		return nullptr;
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	bool TBasicDeviceRegistry<DeviceRegistryPolicy>::GetInputContext(
		EngineIdType DeviceId, FInputContext& FrameInput)
	{
		std::lock_guard<std::mutex> RegistryLock(RegistryMutex);
		const auto It = LibraryInstances.find(DeviceId);
		if (It == LibraryInstances.end() || !It->second)
		{
			return false;
		}

		FDeviceContext* DeviceContext = It->second->GetMutableDeviceContext();
		if (!DeviceContext)
		{
			return false;
		}

		FrameInput = DeviceContext->GetInputStateSnapshot();
		return true;
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::PlugAndPlay(float DeltaTime)
	{
		TimeAccumulator += DeltaTime;
		if (TimeAccumulator < DetectionInterval)
		{
			return;
		}
		TimeAccumulator = 0.0f;

		std::lock_guard<std::mutex> RegistryLock(RegistryMutex);
		if (InScan)
		{
			return;
		}
		InScan = true;

		for (const auto& DeviceId : WaitingSignalDisconnectedDevice)
		{
			if (LibraryInstances.contains(DeviceId))
			{
				LibraryInstances.erase(DeviceId);
			}
		}
		WaitingSignalDisconnectedDevice.clear();

		std::vector<FDeviceContext> DetectedDevices;
		IPlatformHardware::Get().Detect(DetectedDevices);

		std::vector<EngineIdType> OrphanedDevices;
		for (const auto& Pair : HistoryDevices)
		{
			const auto& DevicePath = Pair.first;
			const auto& DeviceId = Pair.second;

			auto it = std::find_if(DetectedDevices.begin(), DetectedDevices.end(),
				[&DevicePath](const FDeviceContext& Context)
				{
					return std::strstr(Context.Path, DevicePath.c_str()) != nullptr;
				});

			if (it == DetectedDevices.end())
			{
				OrphanedDevices.push_back(DeviceId);
			}
		}

		for (const auto& DeviceId : OrphanedDevices)
		{
			RemoveLibraryInstance(DeviceId);
		}

		for (const auto& DetectedContext : DetectedDevices)
		{
			if (std::vector<FDeviceContext>::value_type Context = DetectedContext; IPlatformHardware::Get().CreateHandle(&Context))
			{
				CreateLibrary(Context);
			}
		}
		InScan = false;
		QueueCondition.notify_all();
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::PushQueueUpdateInput(float DeltaTime)
	{
		{
			std::lock_guard<std::mutex> QueueLock(QueueMutex);
			InputQueue.push(DeltaTime);
		}
		QueueCondition.notify_one();
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::PushQueueUpdateOutput()
	{
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::RunIoTask(std::stop_token StopToken)
	{
		while (!StopToken.stop_requested())
		{
			std::unique_lock<std::mutex> QueueLock(QueueMutex);
			QueueCondition.wait(QueueLock, [this, &StopToken]
			{
				return StopToken.stop_requested() || !InputQueue.empty();
			});

			if (StopToken.stop_requested())
			{
				return;
			}

			std::queue<float> PendingInputs;
			PendingInputs.swap(InputQueue);
			QueueLock.unlock();

			// PlugAndPlay holds this mutex for the complete scan. Therefore an
			// update can never read/write a device while InScan is true.
			std::lock_guard<std::mutex> RegistryLock(RegistryMutex);
			if (InScan)
			{
				continue;
			}

			while (!PendingInputs.empty())
			{
				const float DeltaTime = PendingInputs.front();
				PendingInputs.pop();
				for (auto& [DeviceId, Library] : LibraryInstances)
				{
					if (Library)
					{
						Library->UpdateInput(DeltaTime);
					}
				}
			}
		}
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::RequestImmediateDetection()
	{
		TimeAccumulator = DetectionInterval;
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::CreateDevice(FDeviceContext& Context)
	{
		CreateLibrary(Context);
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::RemoveLibraryInstance(EngineIdType DeviceId)
	{
		if (WaitingSignalDisconnectedDevice.contains(DeviceId))
        {
            return;
        }
		WaitingSignalDisconnectedDevice.insert(DeviceId);
		Policy.DisconnectDevice(DeviceId);
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::ApplyDetectedDevices()
	{
	}

	template<CDeviceRegistryPolicy DeviceRegistryPolicy>
	void TBasicDeviceRegistry<DeviceRegistryPolicy>::CreateLibrary(FDeviceContext& Context)
	{
		std::unique_ptr<IGamepadBase> Gamepad;
		if (Context.DeviceType == EDSDeviceType::DualSense ||
		    Context.DeviceType == EDSDeviceType::DualSenseEdge)
		{
			Gamepad = std::make_unique<FDualSenseLibrary>();
		}
		else if (Context.DeviceType == EDSDeviceType::DualShock4)
		{
			Gamepad = std::make_unique<FDualShockLibrary>();
		}

		if (!Gamepad)
		{
			return;
		}

		const std::string DevicePath(Context.Path);
		if (!HistoryDevices.contains(DevicePath))
		{
			HistoryDevices[DevicePath] = Policy.AllocEngineDevice();
		}

		const auto DeviceId = HistoryDevices[DevicePath];
		if (!LibraryInstances.contains(DeviceId))
		{
			if (Gamepad->Initialize(Context))
			{
				LibraryInstances[DeviceId] = std::move(Gamepad);
				Policy.DispatchNewGamepad(DeviceId);
			}
		}
	}

} // namespace GamepadCore
