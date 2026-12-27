// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NativeGameplayTags.h"
#include "Framework/CombatForgeCharacterState.h"
#include "AnimNotifyState_FacingWindow.generated.h"

class ACombatForgeCharacter;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_AnimNotify);

/**
 * Allows attack montages to request character facing during a timed animation window.
 */
UCLASS(meta = (DisplayName = "Facing Window"))
class COMBATFORGE_API UAnimNotifyState_FacingWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_FacingWindow();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

protected:
	UPROPERTY(EditInstanceOnly, Category = "Setup")
	FGameplayTag SourceTag = CombatForge_Source_AnimNotify;

	UPROPERTY(EditInstanceOnly, Category = "Setup")
	EFacingTargetType TargetType = EFacingTargetType::LockedOnTarget;

	UPROPERTY(EditAnywhere, Category = "Setup")
	FName FacingSocketName;

	/** Signed yaw offset applied after calculating the socket-to-target direction. */
	UPROPERTY(EditInstanceOnly, Category = "Setup", meta = (ClampMin = "-180.0", ClampMax = "180.0", EditCondition = "TargetType == EFacingTargetType::LockedOnTarget", EditConditionHides))
	float AngleOffset = 0.0f;

	UPROPERTY(EditInstanceOnly, Category = "Setup")
	ECombatForgeTurnMode TurnMode = ECombatForgeTurnMode::TurnSpeed;

	UPROPERTY(EditInstanceOnly, Category = "Setup", meta = (ClampMin = "0.0", EditCondition = "TurnMode == ECombatForgeTurnMode::TurnSpeed", EditConditionHides))
	float TurnSpeed = 180.0f;

	UPROPERTY(EditInstanceOnly, Category = "Setup", meta = (ClampMin = "0.0", EditCondition = "TurnMode == ECombatForgeTurnMode::Decay", EditConditionHides))
	float DecayRate = 8.0f;

	UPROPERTY(EditInstanceOnly, Category = "Setup", meta = (ClampMin = "0.0"))
	float ToleranceDegrees = 1.0f;

	UPROPERTY(EditInstanceOnly, Category = "Setup")
	int32 Priority = 0;
};
