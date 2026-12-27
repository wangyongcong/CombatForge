// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "AnimNotifyState_SpecialAbilityLock.generated.h"

/** Defines the protected window of a special ability and blocks selected ability types for its duration. */
UCLASS(meta = (DisplayName = "Special Ability Lock"))
class COMBATFORGE_API UAnimNotifyState_SpecialAbilityLock : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_SpecialAbilityLock();

	/** Runtime character-state tag used by systems such as weapon switching. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Ability")
	FGameplayTag StateTag;

	/** Ability asset tags that cannot activate during this notify window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Ability")
	FGameplayTagContainer BlockedAbilityTags;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
