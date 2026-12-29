// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeAttributeSet.h"
#include "Ability/CombatForgeRecoveryAbility.h"
#include "GameplayEffect.h"
#include "CombatForgeAbilityLifecycleTestTypes.generated.h"

UCLASS(Transient, NotBlueprintable, Hidden)
class UCombatForgeTestFailedCommit : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	virtual bool CommitAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo, FGameplayTagContainer* OptionalRelevantTags) override
	{
		bCommitAttempted = true;
		return false;
	}

	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override
	{
		bEndingCalled = true;
	}

	bool bCommitAttempted = false;
	bool bEndingCalled = false;
};

UCLASS(NotBlueprintable, Hidden)
class UCombatForgeTestInstantRecovery : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UCombatForgeTestInstantRecovery()
	{
		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = UCombatForgeAttributeSet::GetStaminaAttribute();
		Modifier.ModifierMagnitude = FScalableFloat(10.f);
	}
};

UCLASS(NotBlueprintable, Hidden)
class UCombatForgeTestOngoingEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UCombatForgeTestOngoingEffect()
	{
		DurationPolicy = EGameplayEffectDurationType::Infinite;
	}
};

UCLASS(Transient, NotBlueprintable, Hidden)
class UCombatForgeTestRecovery : public UCombatForgeRecoveryAbility
{
	GENERATED_BODY()

public:
	UCombatForgeTestRecovery(const FObjectInitializer& Initializer) : Super(Initializer)
	{
		RecoveredAttribute = UCombatForgeAttributeSet::GetStaminaAttribute();
		MaxRecoveredAttribute = UCombatForgeAttributeSet::GetMaxStaminaAttribute();
		RecoveryDelay = 0.01f;
		RecoveryEffectClass = UCombatForgeTestOngoingEffect::StaticClass();
		DepletedRecoveryEffectClass = UCombatForgeTestInstantRecovery::StaticClass();
	}
};
