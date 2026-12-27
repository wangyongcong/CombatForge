// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/CombatForgeSplineMover.h"
#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskPatrol.generated.h"

struct FStateTreeTransitionResult;

USTRUCT()
struct FCombatForgeTaskPatrolInstanceData : public FCombatForgeTaskDataAI
{
	GENERATED_BODY()

	/** Spline movement settings used to drive the patrol path. */
	UPROPERTY(EditAnywhere)
	FCombatForgeSplineMoveParams MoveParams;

	/** If true, stops the active patrol movement when this task exits. */
	UPROPERTY(EditAnywhere)
	bool bStopOnExit = true;
};

USTRUCT(meta = (DisplayName = "AI Patrol", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskPatrol : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskPatrolInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	EStateTreeRunStatus StartPatrol(FStateTreeExecutionContext& Context) const;
};
