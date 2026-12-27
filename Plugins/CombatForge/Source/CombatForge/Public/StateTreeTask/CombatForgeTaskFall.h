// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskFall.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

/**
 * Handles common airborne descent movement and in-air steering while falling.
 * Excludes multi-air behaviors such as double-jump and jetpack.
 */
USTRUCT(meta = (DisplayName = "Fall", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskFall : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	static constexpr float DefaultFloorQueryDistance = 2000.0f;

	UPROPERTY(EditAnywhere, Category = "Fall", meta = (ClampMin = "0.0"))
	float FloorLineDistance = DefaultFloorQueryDistance;

	UPROPERTY(EditAnywhere, Category = "Fall", meta = (ClampMin = "0.0"))
	float FloorSweepDistance = DefaultFloorQueryDistance;

	FCombatForgeTaskFall();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
