// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_MovementMode.generated.h"

/**
 *
 */
UCLASS(meta = (DisplayName = "Movement Mode"))
class COMBATFORGE_API UAnimNotifyState_MovementMode : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	TEnumAsByte<EMovementMode> MovementMode = EMovementMode::MOVE_Flying;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Parameter")
	TEnumAsByte<EMovementMode> MovementModeEnd = EMovementMode::MOVE_Falling;

	virtual void NotifyBegin(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, const FAnimNotifyEventReference& EventReference) override;
};
