// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/CombatForgeCharacterState.h"
#include "GameplayTagContainer.h"
#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskConfigureState.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

/**
 * Updates shared character state with the runtime entering state's tag.
 * Intended to run on EnterState and keep running without ticking.
 */
USTRUCT(meta = (DisplayName = "Configure State", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskConfigureState : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskConfigureState();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
