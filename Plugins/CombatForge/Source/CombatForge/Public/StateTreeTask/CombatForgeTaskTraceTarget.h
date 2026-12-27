// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskTraceTarget.generated.h"

class AActor;
class UCombatForgeTargetSensorComponent;
struct FStateTreeTransitionResult;

USTRUCT()
struct FCombatForgeTaskTraceTargetInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
	float MaxDistance = 1000.0f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float ConeAngleDegrees = 90.0f;

	UPROPERTY(EditAnywhere, Category = "Output")
	TObjectPtr<AActor> Target = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCombatForgeTargetSensorComponent> TargetSensor = nullptr;
};

USTRUCT(meta = (DisplayName = "Trace Target", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskTraceTarget : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskTraceTarget();

	using FInstanceDataType = FCombatForgeTaskTraceTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus UpdateTarget(FStateTreeExecutionContext& Context) const;
};
