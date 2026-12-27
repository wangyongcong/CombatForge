// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_AttackTransitionWindow.generated.h"

/**
 * Opens/closes attack transition window for CombatForge attack task.
 */
UCLASS(meta = (DisplayName = "Attack Transition Window"))
class COMBATFORGE_API UAnimNotifyState_AttackTransitionWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_AttackTransitionWindow();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
