// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeTaskBase.h"
#include "NativeGameplayTags.h"
#include "CombatForgeTaskFaceTarget.generated.h"

enum class EStateTreeRunStatus : uint8;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_TaskFaceTarget);

USTRUCT()
struct FCombatForgeTaskFaceTargetInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Facing")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, Category = "Facing")
	FGameplayTag SourceTag = CombatForge_Source_TaskFaceTarget;

	UPROPERTY(EditAnywhere, Category = "Facing")
	ECombatForgeTurnMode TurnMode = ECombatForgeTurnMode::TurnSpeed;

	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingTurnSpeed = 360.0f;

	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingDecayRate = 8.0f;

	/** Optional socket used to offset the facing origin laterally, useful for weapon-hand or shoulder alignment. */
	UPROPERTY(EditAnywhere, Category = "Facing")
	FName FacingSocketName;

	/** Skip rotation when current yaw is already within this error from the desired yaw. */
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingToleranceDegrees = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Facing")
	int32 Priority = 10;
};

USTRUCT(meta = (DisplayName = "Face Target", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskFaceTarget : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskFaceTarget();

	using FInstanceDataType = FCombatForgeTaskFaceTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateFacing(FStateTreeExecutionContext& Context) const;
};
