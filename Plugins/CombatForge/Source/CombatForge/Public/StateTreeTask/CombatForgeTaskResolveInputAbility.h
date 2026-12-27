// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "GameplayTagContainer.h"
#include "StateTreeTypes.h"
#include "CombatForgeTaskResolveInputAbility.generated.h"

class ACombatForgeCharacter;

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeAbilityTagList
{
	GENERATED_BODY()

	/** Ability tags evaluated in priority order until one activates successfully. */
	UPROPERTY(EditAnywhere, Category = "Ability", meta = (Categories = "GameplayAbility"))
	TArray<FGameplayTag> AbilityTags;
};

/**
 * Resolves input events to ordered ability tags, activates the first eligible ability,
 * and optionally requests a StateTree transition.
 */
USTRUCT(meta = (DisplayName = "Resolve Input Ability", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskResolveInputAbility : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskResolveInputAbility();

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	/** Input event tags mapped to ordered ability tags. */
	UPROPERTY(EditAnywhere, Category = "Ability", meta = (Categories = "CombatForge.Event"))
	TMap<FGameplayTag, FCombatForgeAbilityTagList> AbilityMappings;

	/** Transition target requested after the mapped ability activates successfully. */
	UPROPERTY(EditAnywhere, Category = "Ability")
	FStateTreeStateLink TransitionTarget;

private:
	bool TryActivateAbility(ACombatForgeCharacter* Character, FGameplayTag AbilityTag) const;
	void RequestAbilityTransition(FStateTreeExecutionContext& Context) const;
};
