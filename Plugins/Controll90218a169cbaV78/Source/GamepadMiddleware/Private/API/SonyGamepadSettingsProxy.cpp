// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#include "API/SonyGamepadSettingsProxy.h"
#include "API/SonyGamepadProxyHelpers.h"

#if PLATFORM_WASM
#include <emscripten.h>
#endif

using namespace SonyGamepadProxyHelpers;
void USonyGamepadSettingsProxy::DualSenseSettings(int32 ControllerId, FDualSenseFeatureReport Value)
{
	FDualSenseLibrary* Gamepad = static_cast<FDualSenseLibrary*>(GetTriggerInterface(ControllerId));
	if (!Gamepad)
	{
		return;
	}

	uint8_t Speaker = 0;
	uint8_t Headset = 0;
	uint8_t Mute = 0;
	if (Value.AudioHeadset == EDualSenseAudioFeatureReport::On)
	{
		Headset = 1;
	}
	if (Value.AudioSpeaker == EDualSenseAudioFeatureReport::On)
	{
		Speaker = 1;
	}
	if (Value.MicStatus == EDualSenseAudioFeatureReport::On)
	{
		Mute = 1;
	}
	
	Gamepad->DualSenseSettings(
	    Mute,
	    Headset,
	    Speaker,
	    static_cast<std::uint8_t>(Value.MicVolume),
	    static_cast<std::uint8_t>(Value.AudioVolume),
	    static_cast<std::uint8_t>(Value.AudioVolume),
	    static_cast<std::uint8_t>(Value.VibrationMode),
	    static_cast<std::uint8_t>(Value.RumbleStiffness),
	    static_cast<std::uint8_t>(Value.TriggerStiffness) + 1
	);
}

void USonyGamepadSettingsProxy::DualSenseReportSettings(int32 ControllerId, FDualSenseAudioSettings Audio, FDualSenseRumbleSettings Report)
{
	FDualSenseLibrary* Gamepad = static_cast<FDualSenseLibrary*>(GetTriggerInterface(ControllerId));
	if (!Gamepad)
	{
		return;
	}

	uint8_t Speaker = 0;
	uint8_t Headset = 0;
	uint8_t Mute = 0;
	if (Audio.AudioHeadset == EDualSenseAudioFeatureReport::On)
	{
		Headset = 1;
	}
	if (Audio.AudioSpeaker == EDualSenseAudioFeatureReport::On)
	{
		Speaker = 1;
	}
	if (Audio.MicStatus == EDualSenseAudioFeatureReport::On)
	{
		Mute = 1;
	}

	Gamepad->DualSenseSettings(
	    Mute,
	    Headset,
	    Speaker,
	    static_cast<std::uint8_t>(Audio.MicVolume),
	    static_cast<std::uint8_t>(Audio.SpeakerVolume),
	    static_cast<std::uint8_t>(Audio.HeadsetVolume),
	    static_cast<std::uint8_t>(Report.VibrationMode),
	    static_cast<std::uint8_t>(Report.RumbleStiffness),
	    static_cast<uint8_t>(Report.TriggerStiffness) + 1
	);
}

void USonyGamepadSettingsProxy::MadgwickBeta(const float Value)
{
	PluginSettings::MadgwickBeta = Value;
}

void USonyGamepadSettingsProxy::PollInterval(const float Value)
{
	PluginSettings::PollInterval = Value;
}

void USonyGamepadSettingsProxy::SetLowPassAlphaUSB(const float Value)
{
	if (Value > 0)
	{
		PluginSettings::kLowPassAlphaUSB = Value;
	}
}

void USonyGamepadSettingsProxy::SetLowPassAlphaWireless(const float Value)
{
	if (Value > 0)
	{
		PluginSettings::kLowPassAlphaWireless = Value;
	}
}

void USonyGamepadSettingsProxy::RequestWebHIDPermission()
{
#if PLATFORM_WASM
	MAIN_THREAD_EM_ASM({
		const createWebHIDToast = () => {
			if (document.getElementById('webhid-toast')) return;

			if (!document.head || !document.body) {
				requestAnimationFrame(createWebHIDToast);
				return;
			}

			const style = document.createElement('style');
			style.textContent = `
				[id="webhid-toast"] {
					position: fixed; top: 124px; left: 16px; z-index: 9999;
					display: inline-flex; align-items: center; gap: 14px;
					background: rgb(18 20 23); border: 1px solid rgb(115 89 41); border-radius: 10px;
					padding: 10px 14px 10px 18px; color: rgb(232 213 149);
					font-family: system-ui;
					font-size: 16px; font-weight: 600; cursor: pointer; user-select: none;
				}
				[id="webhid-toast"].hidden { display: none; }
				[id="webhid-close-btn"] {
					display: inline-flex; align-items: center; justify-content: center;
					width: 30px; height: 30px; padding: 0; background: rgb(38 41 46); border: none;
					border-radius: 6px; color: rgb(255 255 255); font-size: 18px; line-height: 1; cursor: pointer;
				}
			`;
			document.head.appendChild(style);

			const toast = document.createElement('div');
			toast.id = 'webhid-toast';
			toast.innerHTML = '<span>Click to connect a gamepad </span><button id="webhid-close-btn" type="button">&times;</button>';
			document.body.appendChild(toast);

			document.getElementById('webhid-close-btn').onclick = (e) => {
				e.stopPropagation();
				toast.classList.add('hidden');
			};

			toast.onclick = async () => {
				if (!window.GCWebHID || typeof window.GCWebHID.requestDevice !== 'function') {
					return;
				}

				try {
					await window.GCWebHID.requestDevice();
					if (Array.isArray(window.GCWebHID.devices) && window.GCWebHID.devices.some(d => d !== null)) {
						toast.classList.add('hidden');
					}
				} catch (error) {
					void error;
				}
			};
		};

		createWebHIDToast();
	});
#endif
}
