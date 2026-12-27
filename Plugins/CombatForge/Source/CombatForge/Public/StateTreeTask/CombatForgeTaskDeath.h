// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTask/CombatForgeTaskBase.h"
#include "CombatForgeTaskDeath.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

/**
 * Applies the shared runtime state for a dead CombatForge character.
 * The task intentionally remains running so that a Death state is terminal until an external
 * respawn or StateTree reset explicitly leaves it.
 */
USTRUCT(meta = (DisplayName = "Death", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskDeath : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskDeath();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;

	/** Cancels every active Gameplay Ability when death begins. */
	UPROPERTY(EditAnywhere, Category = "Death")
	bool bCancelActiveAbilities = true;

	/** Immediately clears the character movement velocity. */
	UPROPERTY(EditAnywhere, Category = "Death")
	bool bStopMovement = true;

	/** Sets CharacterMovement to MOVE_None after stopping the character. */
	UPROPERTY(EditAnywhere, Category = "Death", meta = (EditCondition = "bStopMovement"))
	bool bDisableMovement = true;

	/** Clears the current lock-on target and exits lock-on movement mode. */
	UPROPERTY(EditAnywhere, Category = "Death")
	bool bClearLockOn = true;

	/**
	 * Disables all actor collision. Disabled by default because a player capsule with no collision
	 * can fall through the level. Prefer disabling combat hit boxes separately in the Death state.
	 */
	UPROPERTY(EditAnywhere, Category = "Death")
	bool bDisableActorCollision = false;
};
