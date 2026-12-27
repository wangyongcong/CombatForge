// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskMoveTowardTarget.generated.h"

USTRUCT()
struct FCombatForgeTaskMoveTowardTargetInstanceData : public FCombatForgeTaskDataAI
{
	GENERATED_BODY()

	/** Distance where the task starts blending down from full movement input scale toward SlowSpeedScale. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float SlowDownDistance = 700.0f;

	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float SlowDownResumeHysteresis = 100.0f;

	/** Distance where the task stops moving toward the target. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float StopDistance = 350.0f;

	/** Distance required before movement resumes after stopping by StopDistance. Should usually be greater than StopDistance to prevent edge jitter. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float StopResumeHysteresis = 100.0f;

	/** Acceptance radius used for the AI MoveToActor request. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.0f;

	/** Movement input scale used near StopDistance before the task fully stops. Values are clamped to [0, 1]. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float SlowSpeedScale = 0.35f;

	/** Remain active after reaching StopDistance so movement can resume if the target moves away. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bKeepRunning = true;

	/** If true, stops the current AI movement request when this task exits. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bStopOnExit = true;

	UPROPERTY(Transient)
	bool bPreviousRequestedMoveUseAcceleration = false;

	UPROPERTY(Transient)
	bool bSlowDown = false;

	UPROPERTY(Transient)
	bool bStopped = false;
};

USTRUCT(meta = (DisplayName = "Move Toward Target", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskMoveTowardTarget : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskMoveTowardTarget();

	using FInstanceDataType = FCombatForgeTaskMoveTowardTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateMove(FStateTreeExecutionContext& Context, float DeltaTime) const;
	bool StartMove(FStateTreeExecutionContext& Context) const;
	void StopMove(FStateTreeExecutionContext& Context) const;
};
