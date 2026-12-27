// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"
#include "AnimNotifyState_StateTreeEvent.generated.h"

/**
 * Emits gameplay tag events to the owning CombatForge character's StateTree on notify state begin/end/tick.
 */
UCLASS(meta = (DisplayName = "StateTree Event State"))
class COMBATFORGE_API UAnimNotifyState_StateTreeEvent : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	FGameplayTag BeginEventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	FGameplayTag EndEventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	bool bSendTickEvent = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree", meta = (EditCondition = "bSendTickEvent"))
	FGameplayTag TickEventTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State Tree")
	FInstancedStruct Payload;

	virtual void NotifyBegin(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, const FAnimNotifyEventReference& EventReference) override;
};
