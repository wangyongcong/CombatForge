// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026
// Acknowledgement: USB Audio Haptics logic based on research and code shared by yncat (https://github.com/yncat)
// in Issue #105: https://github.com/rafaelvaloto/Unreal-Dualsense/issues/105

#include "Subsystems/AudioHapticsListener.h"
#include "AudioResampler.h"
#include "GCore/Interfaces/Segregations/IGamepadHaptics.h"

FAudioHapticsListener::FAudioHapticsListener(int32 InDeviceId, USoundSubmix* InSubmix, bool IsWireless, float Vol, float LowPassUsb, float LowPassWireless)
	: VolumeMultiplier(Vol)
	, kLowPassAlphaUSB(LowPassUsb)
	, kLowPassAlphaWireless(LowPassWireless)
	, Submix(InSubmix)
	, DeviceId(InDeviceId)
	, bIsWireless(IsWireless)
{
	AudioPacketQueue.Empty();
	AudioPacketQueueUSB.Empty();

	if (bIsWireless)
	{
		// Audio bluetooth haptics requires
	}
}

void FAudioHapticsListener::OnNewSubmixBuffer(const USoundSubmix* OwningSubmix, float* AudioData, int32 NumSamples,
											int32 NumChannels, const int32 SampleRate, double AudioClock)
{
	if (Submix != OwningSubmix || !Submix)
	{
		return;
	}
	
	if (!bIsWireless) // USB
	{
		if (NumSamples <= 0)
		{
			return;
		}

		if (!AudioData)
		{
			return;
		}
		
		int inFrames = NumSamples / NumChannels;
		std::vector<float> AudioDataResampled;
		AudioDataResampled.reserve(NumSamples);
		for (int32 OutFrame = 0; OutFrame < inFrames; OutFrame++)
		{
			int32 LeftIdx = OutFrame * NumChannels;
			int32 RightIdx = LeftIdx + 1;

			if (LeftIdx >= NumSamples || RightIdx >= NumSamples)
			{
				break;
			}
			
			float AudioLeft = AudioData[LeftIdx];
			float AudioRight = AudioData[RightIdx];
			
			AudioLeft *= VolumeMultiplier;
			AudioRight *= VolumeMultiplier;
			
			// Low-pass filter
			LowPassState_Left = (1.0f - kLowPassAlphaUSB) * AudioLeft + kLowPassAlphaUSB * LowPassState_Left;
			LowPassState_Right = (1.0f - kLowPassAlphaUSB) * AudioRight + kLowPassAlphaUSB * LowPassState_Right;

			// High-pass effect
			float LeftHaptic = AudioLeft - LowPassState_Left;
			float RightHaptic = AudioRight - LowPassState_Right;

			AudioLeft = FMath::Clamp(AudioLeft, -1.0f, 1.0f);
			AudioRight = FMath::Clamp(AudioRight, -1.0f, 1.0f);
			
			AudioDataResampled.push_back(AudioLeft);
			AudioDataResampled.push_back(AudioRight);
			AudioDataResampled.push_back(LeftHaptic);
			AudioDataResampled.push_back(RightHaptic);
		}
		
		if (AudioDataResampled.size() > 0)
		{
			AudioPacketQueueUSB.Enqueue(AudioDataResampled);
			AudioDataResampled.clear();
		}
		
		return;
	}
}

void FAudioHapticsListener::ConsumeHapticsQueue(IGamepadHaptics* AudioHaptics)
{
	if (AudioHaptics && !bIsWireless)
	{
		std::vector<float> QSampleQuad;
		QSampleQuad.reserve(1024*2);
		while (AudioPacketQueueUSB.Dequeue(QSampleQuad))
		{
			if (QSampleQuad.empty())
			{
				break;
			}
			
			if (QSampleQuad.size() >= 2048) // 40ms de áudio a 48kHz stereo
			{
				AudioHaptics->AudioHapticUpdate(QSampleQuad);
				QSampleQuad.clear();
			}
		}
		AudioPacketQueueUSB.Empty();
	}
}
