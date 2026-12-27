// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_AttackInputWindow.generated.h"

/**
 * Opens/closes attack input buffering window for CombatForge attack task.
 */
UCLASS(meta = (DisplayName = "Attack Input Window"))
class COMBATFORGE_API UAnimNotifyState_AttackInputWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_AttackInputWindow();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
