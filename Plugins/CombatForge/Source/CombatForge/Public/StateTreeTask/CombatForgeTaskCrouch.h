// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskCrouch.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

/**
 * Handles crouch movement and crouch state while active.
 */
USTRUCT(meta = (DisplayName = "Crouch", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskCrouch : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskCrouch();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
