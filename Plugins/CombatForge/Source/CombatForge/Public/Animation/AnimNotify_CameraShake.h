// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "Camera/CameraTypes.h"
#include "AnimNotify_CameraShake.generated.h"

class UCameraShakeBase;

/** Starts a camera shake for the single-player camera at an exact point in an animation or montage. */
UCLASS(meta = (DisplayName = "Camera Shake"))
class COMBATFORGE_API UAnimNotify_CameraShake : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_CameraShake();

	/** Optional camera shake asset. When Notify Settings are enabled, its pattern is overridden per play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	/** Multiplier applied to the shake amplitude. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float Scale = 1.0f;

	/** Coordinate space used to play the shake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake")
	ECameraShakePlaySpace PlaySpace = ECameraShakePlaySpace::CameraLocal;

	/** Rotation of the custom play space. Used only with User Defined play space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake", meta = (EditCondition = "PlaySpace == ECameraShakePlaySpace::UserDefined", EditConditionHides))
	FRotator UserPlaySpaceRotation = FRotator::ZeroRotator;

	/** Uses the values below for this notify instance instead of editing the shared shake asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings")
	bool bUseNotifySettings = true;

	/** Total shake duration in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.01", UIMin = "0.01", EditCondition = "bUseNotifySettings", EditConditionHides))
	float Duration = 0.18f;

	/** Time used to blend into the shake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings", EditConditionHides))
	float BlendInTime = 0.02f;

	/** Time used to blend out of the shake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings", EditConditionHides))
	float BlendOutTime = 0.08f;

	/** Camera-local translation amplitude in centimeters (X forward, Y right, Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (EditCondition = "bUseNotifySettings", EditConditionHides))
	FVector LocationAmplitude = FVector(0.5f, 1.5f, 1.0f);

	/** Translation noise frequency in Hz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings", EditConditionHides))
	float LocationFrequency = 25.0f;

	/** Rotation amplitude in degrees (Pitch, Yaw, Roll). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (EditCondition = "bUseNotifySettings", EditConditionHides))
	FRotator RotationAmplitude = FRotator(0.8f, 0.6f, 0.25f);

	/** Rotation noise frequency in Hz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings", EditConditionHides))
	float RotationFrequency = 25.0f;

	/** Field-of-view amplitude in degrees. Leave at zero to disable FOV shake. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings", EditConditionHides))
	float FOVAmplitude = 0.0f;

	/** Field-of-view noise frequency in Hz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Shake|Notify Settings", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bUseNotifySettings && FOVAmplitude > 0.0", EditConditionHides))
	float FOVFrequency = 25.0f;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
