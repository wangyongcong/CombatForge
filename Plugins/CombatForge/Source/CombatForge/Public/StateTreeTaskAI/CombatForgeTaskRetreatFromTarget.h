// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTaskAI/CombatForgeTaskStrafe.h"
#include "CombatForgeTaskRetreatFromTarget.generated.h"

class UNavigationSystemV1;

USTRUCT()
struct FCombatForgeTaskMoveAwayFromTargetInstanceData : public FCombatForgeTaskStrafeInstanceData
{
	GENERATED_BODY()

	/** Target distance at which retreat movement stops. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float FarDistance = 700.0f;

	/** Acceptance radius used for the retreat movement request. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.0f;

	/** Movement input scale used while retreating. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MoveInputSpeed = 0.7f;

	/** Extent used when projecting the retreat destination onto the navmesh. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FVector NavProjectionExtent = FVector(100.0f, 100.0f, 300.0f);

	/** Remain active after reaching FarDistance so retreat can resume if the target closes again. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bKeepRunning = true;

	/** Stop the current AI movement request when this task exits. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bStopOnExit = true;

	UPROPERTY(Transient)
	TObjectPtr<UNavigationSystemV1> NavigationSystem = nullptr;

	UPROPERTY(Transient)
	bool bPreviousRequestedMoveUseAcceleration = false;

};

USTRUCT(meta = (DisplayName = "Retreat From Target", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskRetreatFromTarget : public FCombatForgeTaskStrafe
{
	GENERATED_BODY()

	FCombatForgeTaskRetreatFromTarget();

	using FInstanceDataType = FCombatForgeTaskMoveAwayFromTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateMove(FStateTreeExecutionContext& Context) const;
	bool UpdateRetreatGoal(FStateTreeExecutionContext& Context, AActor& MovementGoalActor,
		AActor& Target, const FVector& DirectionToTarget) const;
	EStateTreeRunStatus StartRetreat(FStateTreeExecutionContext& Context, AActor& MovementGoalActor) const;
};
