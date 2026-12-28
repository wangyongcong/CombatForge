// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskStrafe.generated.h"

COMBATFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_TaskStrafe);

USTRUCT()
struct FCombatForgeTaskStrafeInstanceData : public FCombatForgeTaskDataAI
{
	GENERATED_BODY()

	/** Identifies this task as the owner of its active facing request. */
	UPROPERTY(EditAnywhere, Category = "Facing")
	FGameplayTag SourceTag = CombatForge_Source_TaskStrafe;

	/** Rotation mode used while facing the locked target during strafe movement. */
	UPROPERTY(EditAnywhere, Category = "Facing")
	ECombatForgeTurnMode TurnMode = ECombatForgeTurnMode::TurnSpeed;

	/** Maximum turn speed in degrees per second when TurnMode is TurnSpeed. */
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingTurnSpeed = 720.0f;

	/** Exponential decay rate used when TurnMode is Decay. */
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingDecayRate = 8.0f;

	/** Skip rotation when current yaw is already within this error from the desired yaw. */
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0"))
	float FacingToleranceDegrees = 1.0f;

	/** Higher-priority facing requests replace lower-priority requests. */
	UPROPERTY(EditAnywhere, Category = "Facing")
	int32 Priority = 0;
};

USTRUCT(meta = (DisplayName = "Strafe", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskStrafe : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskStrafe();

	using FInstanceDataType = FCombatForgeTaskStrafeInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	EStateTreeRunStatus UpdateFacing(FStateTreeExecutionContext& Context) const;
};
