// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "CombatForgeAbilityActivationGate.generated.h"

UENUM()
enum class ECombatForgeAbilityActivationGateState : uint8
{
	Pending,
	Activated,
	Failed
};

/** Optional component hook consulted after AI chooses an ability and before GAS activates it. */
UINTERFACE(MinimalAPI)
class UCombatForgeAbilityActivationGate : public UInterface
{
	GENERATED_BODY()
};

class COMBATFORGE_API ICombatForgeAbilityActivationGate
{
	GENERATED_BODY()

public:
	/** Return false when this gate does not handle the selected ability. */
	virtual bool BeginAbilityActivation(FGameplayAbilitySpecHandle Handle, FGameplayTag AbilityTag) = 0;
	virtual ECombatForgeAbilityActivationGateState GetAbilityActivationState(FGameplayAbilitySpecHandle Handle) const = 0;
	virtual void CancelAbilityActivation(FGameplayAbilitySpecHandle Handle) = 0;
};
