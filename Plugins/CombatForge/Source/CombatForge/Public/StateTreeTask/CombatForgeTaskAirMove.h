// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskCommon.h"
#include "CombatForgeTaskAirMove.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

/**
 * Applies flying steering input and temporary flying movement tuning while active.
 */
USTRUCT(meta = (DisplayName = "Air Move", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskAirMove : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskAirMove();

	UPROPERTY(EditAnywhere, Category = "Air Move")
	float SpeedScaled = 1.0f;

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
