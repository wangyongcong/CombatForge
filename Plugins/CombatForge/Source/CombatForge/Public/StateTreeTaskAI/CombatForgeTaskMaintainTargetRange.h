// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTaskAI/CombatForgeTaskStrafe.h"
#include "CombatForgeTaskMaintainTargetRange.generated.h"

class UNavigationSystemV1;
class UPathFollowingComponent;

USTRUCT()
struct FCombatForgeTaskMaintainTargetRangeInstanceData : public FCombatForgeTaskStrafeInstanceData
{
	GENERATED_BODY()

	/** Lower bound of the preferred target distance band. The task retreats when the target is closer than this distance. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MinDistance = 350.0f;

	/** Upper bound of the preferred target distance band. The task approaches when the target is farther than this distance. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MaxDistance = 700.0f;

	/** Acceptance radius used for MoveToActor requests against the movement goal actor. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.0f;

	/** Maximum movement input scale this task can write to the enemy state. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MaxInputSpeed = 1.0f;

	/** If true, approach speed scales up based on how far the target is beyond MaxDistance. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bScaleForwardSpeedByDistance = true;

	/** Maximum movement input scale used while approaching the target. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float ForwardInputSpeed = 1.0f;

	/** Interpolation factor applied when increasing movement input while approaching. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ForwardAcceleration = 1.0f;

	/** If true, retreat speed scales up based on how far the target is inside MinDistance. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bScaleBackwardSpeedByDistance = true;

	/** Maximum movement input scale used while retreating from the target. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float BackwardInputSpeed = 0.7f;

	/** Interpolation factor applied when increasing movement input while retreating. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BackwardAcceleration = 1.0f;

	/** Interpolation speed used when smoothing updates to the movement goal actor location. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MovementGoalInterpSpeed = 8.0f;

	/** Extent used when projecting generated retreat destinations onto the navmesh. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FVector NavProjectionExtent = FVector(100.0f, 100.0f, 300.0f);

	/** Remain active inside the preferred range so movement can resume when the target leaves it. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bKeepRunning = true;

	/** If true, stops the current AI movement request when this task exits. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bStopOnExit = true;

	UPROPERTY(Transient)
	TObjectPtr<UNavigationSystemV1> NavigationSystem = nullptr;

	UPROPERTY(Transient)
	bool bPreviousRequestedMoveUseAcceleration = false;

	UPROPERTY(Transient)
	bool bHasMovementGoalLocation = false;
};

USTRUCT(meta = (DisplayName = "Maintain Target Range", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskMaintainTargetRange : public FCombatForgeTaskStrafe
{
	GENERATED_BODY()

	FCombatForgeTaskMaintainTargetRange();

	using FInstanceDataType = FCombatForgeTaskMaintainTargetRangeInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateMove(FStateTreeExecutionContext& Context, ACombatForgeCharacter& Character, AActor& Target, float DeltaTime) const;
	bool StartApproach(FStateTreeExecutionContext& Context, AActor& MovementGoalActor) const;
	bool StartRetreat(FStateTreeExecutionContext& Context, AActor& MovementGoalActor) const;
	bool UpdateRangeGoal(FStateTreeExecutionContext& Context, AActor& MovementGoalActor, AActor& Target, const FVector& DirectionToTarget, float DeltaTime) const;
	bool SetMovementGoalLocation(FStateTreeExecutionContext& Context, AActor& MovementGoalActor, const FVector& DesiredLocation, float DeltaTime) const;
	void SetMoveInputScale(FStateTreeExecutionContext& Context, float MoveInputScale) const;
};
