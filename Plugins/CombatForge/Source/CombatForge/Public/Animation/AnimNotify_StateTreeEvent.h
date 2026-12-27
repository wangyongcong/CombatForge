// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"
#include "AnimNotify_StateTreeEvent.generated.h"

/**
 * Emits a gameplay tag event to the owning CombatForge character's StateTree.
 */
UCLASS(meta = (DisplayName = "StateTree Event"))
class COMBATFORGE_API UAnimNotify_StateTreeEvent : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	FInstancedStruct Payload;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
