// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "GameplayTagContainer.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskAttack.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

USTRUCT()
struct COMBATFORGE_API FCombatForgeAbilityEventBinding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (Categories = "CombatForge.Event"))
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (Categories = "GameplayAbility"))
	FGameplayTag AbilityTag;
};


USTRUCT(meta = (DisplayName = "Attack", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskAttack : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskAttack();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	virtual bool TryActivateChainAttack(ACombatForgeCharacter* Character, FGameplayTag Event) const;

	UPROPERTY(EditAnywhere, Category = "Attack")
	TArray<FCombatForgeAbilityEventBinding> NextChainedAttack;
};
