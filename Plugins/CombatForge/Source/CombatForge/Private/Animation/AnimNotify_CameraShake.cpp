// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotify_CameraShake.h"

#include "Camera/CameraModifier_CameraShake.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Shakes/DefaultCameraShakeBase.h"
#include "Shakes/PerlinNoiseCameraShakePattern.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimNotify_CameraShake)

UAnimNotify_CameraShake::UAnimNotify_CameraShake()
{
#if WITH_EDITORONLY_DATA
	bShouldFireInEditor = false;
#endif
}

void UAnimNotify_CameraShake::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp == nullptr || Scale <= 0.0f || (!bUseNotifySettings && CameraShakeClass == nullptr))
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(MeshComp, 0);
	if (PlayerController != nullptr && PlayerController->IsLocalController()
		&& PlayerController->PlayerCameraManager != nullptr)
	{
		TSubclassOf<UCameraShakeBase> ShakeClass = CameraShakeClass;
		if (ShakeClass == nullptr)
		{
			ShakeClass = UDefaultCameraShakeBase::StaticClass();
		}

		FAddCameraShakeParams Params(Scale, PlaySpace, UserPlaySpaceRotation);
		if (bUseNotifySettings)
		{
			const float SafeDuration = FMath::Max(0.01f, Duration);
			const float SafeBlendInTime = FMath::Max(0.0f, BlendInTime);
			const float SafeBlendOutTime = FMath::Max(0.0f, BlendOutTime);
			const FVector NotifyLocationAmplitude = LocationAmplitude;
			const float SafeLocationFrequency = FMath::Max(0.0f, LocationFrequency);
			const FRotator NotifyRotationAmplitude = RotationAmplitude;
			const float SafeRotationFrequency = FMath::Max(0.0f, RotationFrequency);
			const float SafeFOVAmplitude = FMath::Max(0.0f, FOVAmplitude);
			const float SafeFOVFrequency = FMath::Max(0.0f, FOVFrequency);

			Params.DurationOverride = SafeDuration;
			Params.Initializer.BindLambda(
				[SafeDuration, SafeBlendInTime, SafeBlendOutTime, NotifyLocationAmplitude,
					SafeLocationFrequency, NotifyRotationAmplitude, SafeRotationFrequency,
					SafeFOVAmplitude, SafeFOVFrequency](UCameraShakeBase* ShakeInstance)
				{
					UPerlinNoiseCameraShakePattern* Pattern =
						ShakeInstance->ChangeRootShakePattern<UPerlinNoiseCameraShakePattern>();
					Pattern->Duration = SafeDuration;
					Pattern->BlendInTime = SafeBlendInTime;
					Pattern->BlendOutTime = SafeBlendOutTime;

					Pattern->LocationAmplitudeMultiplier = 1.0f;
					Pattern->LocationFrequencyMultiplier = 1.0f;
					Pattern->X.Amplitude = NotifyLocationAmplitude.X;
					Pattern->Y.Amplitude = NotifyLocationAmplitude.Y;
					Pattern->Z.Amplitude = NotifyLocationAmplitude.Z;
					Pattern->X.Frequency = SafeLocationFrequency;
					Pattern->Y.Frequency = SafeLocationFrequency;
					Pattern->Z.Frequency = SafeLocationFrequency;

					Pattern->RotationAmplitudeMultiplier = 1.0f;
					Pattern->RotationFrequencyMultiplier = 1.0f;
					Pattern->Pitch.Amplitude = NotifyRotationAmplitude.Pitch;
					Pattern->Yaw.Amplitude = NotifyRotationAmplitude.Yaw;
					Pattern->Roll.Amplitude = NotifyRotationAmplitude.Roll;
					Pattern->Pitch.Frequency = SafeRotationFrequency;
					Pattern->Yaw.Frequency = SafeRotationFrequency;
					Pattern->Roll.Frequency = SafeRotationFrequency;

					Pattern->FOV.Amplitude = SafeFOVAmplitude;
					Pattern->FOV.Frequency = SafeFOVFrequency;
				});
		}

		PlayerController->PlayerCameraManager->StartCameraShake(ShakeClass, Params);
	}
}
