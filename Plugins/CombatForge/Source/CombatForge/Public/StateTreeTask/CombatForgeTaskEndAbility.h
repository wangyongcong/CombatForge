// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "GameplayTagContainer.h"
#include "CombatForgeTaskEndAbility.generated.h"

struct FStateTreeTransitionResult;

/**
 * Cancels active gameplay abilities that match the configured ability tag when the owning state exits.
 */
USTRUCT(meta = (DisplayName = "End Ability", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskEndAbility : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskEndAbility();

	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category = "Ability")
	FGameplayTag AbilityTag;
};
