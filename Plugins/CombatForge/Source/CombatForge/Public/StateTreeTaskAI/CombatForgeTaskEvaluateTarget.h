// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "Framework/CombatForgeEnemyState.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "CombatForgeTaskEvaluateTarget.generated.h"

class AActor;
struct FStateTreeTransitionResult;

USTRUCT()
struct FCombatForgeTargetMovementSample
{
	GENERATED_BODY()

	UPROPERTY()
	float Time = 0.0f;

	UPROPERTY()
	float Distance = 0.0f;

	UPROPERTY()
	bool bFacingEnemy = false;
};

USTRUCT()
struct FCombatForgeTaskEvaluateTargetInstanceData : public FCombatForgeTaskDataAI
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float PointBlankDistance = 150.0f;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float CloseDistance = 350.0f;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float MidDistance = 700.0f;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float FarDistance = 1200.0f;

	/** Maximum height above the enemy that ground-reaching abilities can hit. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float GroundReachHeight = 150.0f;

	/** Maximum height above the enemy that mid-air abilities can hit. Greater heights are unreachable. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MidAirReachHeight = 400.0f;

	/** Duration of target movement history used to classify its movement trend. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MovementTrendDuration = 2.0f;

	/** Minimum net distance change required to classify the target as approaching or moving away. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float MinimumTrendDistance = 200.0f;

	/** Minimum fraction of movement that must agree with the net distance trend. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float RequiredTrendConsistency = 0.7f;

	/** Minimum fraction of the trend window spent facing toward or away from the enemy. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float RequiredFacingConsistency = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Output")
	float Distance = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Output")
	EDistanceBand DistanceBand = EDistanceBand::OutOfRange;

	/** Non-negative vertical distance from the enemy origin to the target origin. */
	UPROPERTY(EditAnywhere, Category = "Output")
	float VerticalDistance = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Output")
	EHeightBand HeightBand = EHeightBand::Ground;

	UPROPERTY(EditAnywhere, Category = "Output")
	FVector Direction = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Output")
	ECombatForgeDirection RelativeDirection = ECombatForgeDirection::Front;

	/** Enemy-local classification of the target's recent movement for StateTree bindings and Chooser filtering. */
	UPROPERTY(EditAnywhere, Category = "Output")
	ETargetMovementTrend MovementTrend = ETargetMovementTrend::Holding;

	UPROPERTY(Transient)
	TArray<FCombatForgeTargetMovementSample> MovementSamples;

	UPROPERTY(Transient)
	float MovementEvaluationTime = 0.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> MovementSampleTarget;
};

USTRUCT(meta = (DisplayName = "Evaluate Target Info", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskEvaluateTarget : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskEvaluateTarget();

	using FInstanceDataType = FCombatForgeTaskEvaluateTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	EStateTreeRunStatus UpdateTargetInfo(FStateTreeExecutionContext& Context, float DeltaTime) const;
};
