// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayEffect.h"
#include "CombatForgeCooldownGameplayEffect.generated.h"

/** Shared duration effect used by CombatForge abilities with a generic cooldown. */
UCLASS(NotBlueprintable)
class COMBATFORGE_API UCombatForgeCooldownGameplayEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UCombatForgeCooldownGameplayEffect(const FObjectInitializer& ObjectInitializer);
};
