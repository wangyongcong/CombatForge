// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskGroundMove.generated.h"

enum class EStateTreeRunStatus : uint8;

/** Apply camera-relative movement while the Move state is active. */
USTRUCT(meta = (DisplayName = "Ground Move", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskGroundMove : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	/** Multiplier applied to movement input before Character Movement consumes it. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float SpeedScaled = 1.0f;

	static void ApplyMovement(ACombatForgeCharacter& Character, float InputScale, bool bAllowSprint);

	FCombatForgeTaskGroundMove();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
