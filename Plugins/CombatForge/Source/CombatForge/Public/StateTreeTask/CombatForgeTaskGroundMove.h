// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskGroundMove.generated.h"

enum class EStateTreeRunStatus : uint8;

/**
 * Ground movement task placeholder.
 * Uses shared CombatForge task common data and ticks every frame while active.
 */
USTRUCT(meta = (DisplayName = "Ground Move", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskGroundMove : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Task")
	float SpeedScaled = 1;

	FCombatForgeTaskGroundMove();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
