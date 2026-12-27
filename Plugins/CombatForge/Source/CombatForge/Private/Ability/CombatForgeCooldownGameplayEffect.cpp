// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeCooldownGameplayEffect.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeCooldownGameplayEffect)

UCombatForgeCooldownGameplayEffect::UCombatForgeCooldownGameplayEffect(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(1.0f));
}
