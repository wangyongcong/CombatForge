// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "AnimNotifyState_CharacterStateTag.generated.h"

/** Adds a counted runtime tag to CharacterState for this animation interval. */
UCLASS(meta = (DisplayName = "Character State Tag"))
class COMBATFORGE_API UAnimNotifyState_CharacterStateTag : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_CharacterStateTag();

	/** Runtime state tag owned for the duration of this notify window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "State")
	FGameplayTag StateTag;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
