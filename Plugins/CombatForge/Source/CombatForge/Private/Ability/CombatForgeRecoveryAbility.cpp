// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeRecoveryAbility.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameplayEffect.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeRecoveryAbility)

UCombatForgeRecoveryAbility::UCombatForgeRecoveryAbility(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

bool UCombatForgeRecoveryAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (!ActorInfo->AvatarActor.IsValid() || !ActorInfo->AvatarActor->IsA<ACombatForgeCharacter>()
		|| RecoveryEffectClass == nullptr || !RecoveredAttribute.IsValid()
		|| !MaxRecoveredAttribute.IsValid() || RecoveredAttribute == MaxRecoveredAttribute)
	{
		return false;
	}

	const UGameplayEffect* RecoveryEffect = RecoveryEffectClass->GetDefaultObject<UGameplayEffect>();
	if (RecoveryEffect == nullptr)
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = ActorInfo->AbilitySystemComponent.Get();
	return AbilitySystemComponent->HasAttributeSetForAttribute(RecoveredAttribute)
		&& AbilitySystemComponent->HasAttributeSetForAttribute(MaxRecoveredAttribute);
}

void UCombatForgeRecoveryAbility::OnAvatarSet(
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnAvatarSet(ActorInfo, Spec);

	if (ActorInfo != nullptr && ActorInfo->AbilitySystemComponent.IsValid()
		&& ActorInfo->AvatarActor.IsValid() && ActorInfo->AvatarActor->HasAuthority())
	{
		ActorInfo->AbilitySystemComponent->TryActivateAbility(Spec.Handle, false);
	}
}

void UCombatForgeRecoveryAbility::OnAbilityStarted(
	ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);

	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(RecoveredAttribute).AddUObject(
		this, &UCombatForgeRecoveryAbility::HandleRecoveredAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(MaxRecoveredAttribute).AddUObject(
		this, &UCombatForgeRecoveryAbility::HandleMaxRecoveredAttributeChanged);

	if (!IsFullyRecovered())
	{
		bUseDepletedRecovery = IsDepleted();
		RestartRecoveryDelay();
	}
}

void UCombatForgeRecoveryAbility::OnAbilityEnding(
	ACombatForgeCharacter* Character, bool bWasCancelled)
{
	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(RecoveredAttribute).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(MaxRecoveredAttribute).RemoveAll(this);

	Character->GetWorldTimerManager().ClearTimer(RecoveryDelayTimerHandle);
	StopRecoveryEffect();

	Super::OnAbilityEnding(Character, bWasCancelled);
}

void UCombatForgeRecoveryAbility::HandleRecoveredAttributeChanged(
	const FOnAttributeChangeData& ChangeData)
{
	if (ChangeData.NewValue < ChangeData.OldValue)
	{
		StopRecoveryEffect();
		bUseDepletedRecovery = ChangeData.NewValue <= 0.0f;
		RestartRecoveryDelay();
		return;
	}

	if (IsFullyRecovered())
	{
		GetCharacter()->GetWorldTimerManager().ClearTimer(RecoveryDelayTimerHandle);
		StopRecoveryEffect();
	}
}

void UCombatForgeRecoveryAbility::HandleMaxRecoveredAttributeChanged(
	const FOnAttributeChangeData& ChangeData)
{
	(void)ChangeData;

	if (IsFullyRecovered())
	{
		GetCharacter()->GetWorldTimerManager().ClearTimer(RecoveryDelayTimerHandle);
		StopRecoveryEffect();
	}
	else if (!RecoveryEffectHandle.IsValid())
	{
		bUseDepletedRecovery = IsDepleted();
		RestartRecoveryDelay();
	}
}

void UCombatForgeRecoveryAbility::RestartRecoveryDelay()
{
	ACombatForgeCharacter* Character = GetCharacter();
	if (IsFullyRecovered())
	{
		return;
	}

	FTimerManager& TimerManager = Character->GetWorldTimerManager();
	TimerManager.ClearTimer(RecoveryDelayTimerHandle);
	const float ActiveRecoveryDelay = GetActiveRecoveryDelay();
	if (ActiveRecoveryDelay <= 0.0f)
	{
		StartRecoveryEffect();
		return;
	}

	TimerManager.SetTimer(RecoveryDelayTimerHandle, this,
		&UCombatForgeRecoveryAbility::StartRecoveryEffect, ActiveRecoveryDelay, false);
}

void UCombatForgeRecoveryAbility::StartRecoveryEffect()
{
	ACombatForgeCharacter* Character = GetCharacter();
	if (IsFullyRecovered() || RecoveryEffectHandle.IsValid())
	{
		return;
	}

	const TSubclassOf<UGameplayEffect> ActiveRecoveryEffectClass = GetActiveRecoveryEffectClass();
	const UGameplayEffect* RecoveryEffect = ActiveRecoveryEffectClass->GetDefaultObject<UGameplayEffect>();
	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	RecoveryEffectHandle = AbilitySystemComponent->ApplyGameplayEffectToSelf(
		RecoveryEffect, GetAbilityLevel(), AbilitySystemComponent->MakeEffectContext());

	if (IsActive() && bUseDepletedRecovery && RecoveryEffect->DurationPolicy == EGameplayEffectDurationType::Instant
		&& !IsDepleted() && !IsFullyRecovered())
	{
		bUseDepletedRecovery = false;
		RestartRecoveryDelay();
	}
}

void UCombatForgeRecoveryAbility::StopRecoveryEffect()
{
	if (!RecoveryEffectHandle.IsValid())
	{
		return;
	}

	const FActiveGameplayEffectHandle EffectHandle = RecoveryEffectHandle;
	RecoveryEffectHandle.Invalidate();
	GetAbilitySystemComponentFromActorInfo()->RemoveActiveGameplayEffect(EffectHandle);
}

bool UCombatForgeRecoveryAbility::IsFullyRecovered() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	const float CurrentValue = AbilitySystemComponent->GetNumericAttribute(RecoveredAttribute);
	const float MaxValue = AbilitySystemComponent->GetNumericAttribute(MaxRecoveredAttribute);
	return CurrentValue >= MaxValue - KINDA_SMALL_NUMBER;
}

bool UCombatForgeRecoveryAbility::IsDepleted() const
{
	return GetAbilitySystemComponentFromActorInfo()->GetNumericAttribute(RecoveredAttribute) <= 0.0f;
}

float UCombatForgeRecoveryAbility::GetActiveRecoveryDelay() const
{
	return bUseDepletedRecovery && bUseDepletedRecoveryDelay
		? DepletedRecoveryDelay
		: RecoveryDelay;
}

TSubclassOf<UGameplayEffect> UCombatForgeRecoveryAbility::GetActiveRecoveryEffectClass() const
{
	return bUseDepletedRecovery && DepletedRecoveryEffectClass != nullptr
		? DepletedRecoveryEffectClass
		: RecoveryEffectClass;
}
