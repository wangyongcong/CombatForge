// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTaskAI/CombatForgeTaskStrafe.h"
#include "CombatForgeTaskCircleAroundTarget.generated.h"

class UNavigationSystemV1;

USTRUCT()
struct FCombatForgeTaskCircleAroundTargetInstanceData : public FCombatForgeTaskStrafeInstanceData
{
	GENERATED_BODY()

	/** Movement input scale used while moving to a generated circling destination. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float CircleInputSpeed = 0.35f;

	/** Radius of the target-centered circle used to generate circling destinations. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float CirclingDistance = 500.0f;

	/** Minimum angular displacement in degrees used when choosing the next circling destination. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float MinAngularDisplacementDegrees = 30.0f;

	/** Maximum angular displacement in degrees used when choosing the next circling destination. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float MaxAngularDisplacementDegrees = 45.0f;

	/** Maximum idle time after reaching a circling destination. The actual stay duration is randomized in [0, StaySeconds]. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float StaySeconds = 1.0f;

	/** Acceptance radius used for MoveToActor requests against the movement goal actor. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.0f;

	/** Extent used when projecting generated circling destinations onto the navmesh. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FVector NavProjectionExtent = FVector(100.0f, 100.0f, 300.0f);

	/** If true, stops the current AI movement request when this task exits. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bStopOnExit = true;

	UPROPERTY(Transient)
	TObjectPtr<UNavigationSystemV1> NavigationSystem = nullptr;

	UPROPERTY(Transient)
	bool bPreviousRequestedMoveUseAcceleration = false;

	UPROPERTY(Transient)
	bool bHasCircleDestination = false;

	UPROPERTY(Transient)
	bool bHasStartedCircleMove = false;

	UPROPERTY(Transient)
	bool bIsStaying = false;

	UPROPERTY(Transient)
	float StayTimeRemaining = 0.0f;
};

USTRUCT(meta = (DisplayName = "Circle Around Target", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskCircleAroundTarget : public FCombatForgeTaskStrafe
{
	GENERATED_BODY()

	FCombatForgeTaskCircleAroundTarget();

	using FInstanceDataType = FCombatForgeTaskCircleAroundTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateMove(FStateTreeExecutionContext& Context, ACombatForgeCharacter& Character, AActor& Target, float DeltaTime) const;
	bool StartCircle(FStateTreeExecutionContext& Context, AActor& MovementGoalActor) const;
	bool SetCircleDestination(FStateTreeExecutionContext& Context, AActor& MovementGoalActor, AActor& Target, const FVector& CurrentDirection) const;
	bool SetMovementGoalLocation(AActor& MovementGoalActor, const FVector& DesiredLocation) const;
	void SetMoveInputScale(FStateTreeExecutionContext& Context, float MoveInputScale) const;
	void ResetMoveInputScale(FStateTreeExecutionContext& Context) const;
	void StopMove(FStateTreeExecutionContext& Context) const;
};
