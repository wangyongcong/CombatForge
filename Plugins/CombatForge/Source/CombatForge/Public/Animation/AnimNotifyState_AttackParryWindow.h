// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_AttackParryWindow.generated.h"

/** Marks the interval where this attack can be parried by a defender's parry volume. */
UCLASS(meta = (DisplayName = "Attack Parry Window"))
class COMBATFORGE_API UAnimNotifyState_AttackParryWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_AttackParryWindow();

	/** Whether this attack parry window should count as a perfect parry if the player accepts it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parry")
	bool bIsPerfectParryWindow = false;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
