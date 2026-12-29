// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeGameplayAbility.h"

#include "Ability/CombatForgeCooldownGameplayEffect.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Ability/CombatForgeAttributeSet.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeGameplayAbility)

UCombatForgeGameplayAbility::UCombatForgeGameplayAbility(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

ECombatForgeHitHandleResult UCombatForgeGameplayAbility::OnHit_Implementation(const FCombatForgeHitEventPayload&)
{
	return ECombatForgeHitHandleResult::Continue;
}

#if WITH_EDITOR
EDataValidationResult UCombatForgeGameplayAbility::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (bHasBlueprintActivate || bHasBlueprintActivateFromEvent)
	{
		Context.AddWarning(FText::FromString(TEXT(
			"CombatForge abilities should implement On Ability Started instead of GAS Activate Ability events.")));
	}
	return Result;
}
#endif

const FGameplayTagContainer* UCombatForgeGameplayAbility::GetCooldownTags() const
{
	const FGameplayTagContainer* ParentCooldownTags = Super::GetCooldownTags();
	GenericCooldownTags.Reset();
	if (ParentCooldownTags != nullptr)
	{
		GenericCooldownTags.AppendTags(*ParentCooldownTags);
	}

	if (CooldownSeconds > 0.0f)
	{
		const FGameplayTag ResolvedCooldownTag = GetResolvedCooldownTag();
		if (ResolvedCooldownTag.IsValid())
		{
			GenericCooldownTags.AddTag(ResolvedCooldownTag);
		}
	}

	if (bAffectedByGlobalCooldown)
	{
		GenericCooldownTags.AddTag(GetResolvedGlobalCooldownTag());
	}

	return GenericCooldownTags.IsEmpty() ? ParentCooldownTags : &GenericCooldownTags;
}

void UCombatForgeGameplayAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (CooldownSeconds <= 0.0f)
	{
		Super::ApplyCooldown(Handle, ActorInfo, ActivationInfo);
	}
	else
	{
		ApplyCooldownEffect(Handle, ActorInfo, ActivationInfo, GetResolvedCooldownTag(), CooldownSeconds);
	}

	if (GlobalCooldownSeconds > 0.0f)
	{
		ApplyCooldownEffect(Handle, ActorInfo, ActivationInfo, GetResolvedGlobalCooldownTag(),
			GlobalCooldownSeconds);
	}
}

FGameplayTag UCombatForgeGameplayAbility::GetResolvedCooldownTag() const
{
	return CooldownTag.IsValid() ? CooldownTag : GetPrimaryAbilityTag();
}

FGameplayTag UCombatForgeGameplayAbility::GetResolvedGlobalCooldownTag() const
{
	return GlobalCooldownTag.IsValid()
		? GlobalCooldownTag
		: CombatForgeTags::CombatForge_Cooldown_Global;
}

void UCombatForgeGameplayAbility::ApplyCooldownEffect(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayTag GrantedTag, const float Duration) const
{
	if (!ensureMsgf(GrantedTag.IsValid(), TEXT("Ability %s requires a valid cooldown tag."),
		*GetClass()->GetName()))
	{
		return;
	}

	FGameplayEffectSpecHandle CooldownSpec = MakeOutgoingGameplayEffectSpec(
		Handle,
		ActorInfo,
		ActivationInfo,
		UCombatForgeCooldownGameplayEffect::StaticClass(),
		GetAbilityLevel(Handle, ActorInfo));
	if (!CooldownSpec.IsValid())
	{
		return;
	}

	CooldownSpec.Data->SetDuration(Duration, true);
	CooldownSpec.Data->DynamicGrantedTags.AddTag(GrantedTag);
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, CooldownSpec);
}

void UCombatForgeGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                  const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                  const FGameplayEventData* TriggerEventData)
{
	ActivationCharacter = GetCharacter();
	if (TriggerEventData && bHasBlueprintActivateFromEvent)
	{
		// A Blueprinted ActivateAbility function must call CommitAbility somewhere in its execution chain.
		K2_ActivateAbilityFromEvent(*TriggerEventData);
	}
	else if (bHasBlueprintActivate)
	{
		// A Blueprinted ActivateAbility function must call CommitAbility somewhere in its execution chain.
		K2_ActivateAbility();
	}
	else if (bHasBlueprintActivateFromEvent)
	{
		constexpr bool bReplicateEndAbility = false;
		constexpr bool bWasCancelled = true;
		EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
	else
	{
		TryBeginAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	}
}

void UCombatForgeGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ACombatForgeCharacter* Character = ActivationCharacter.Get())
	{
		if (bStarted)
		{
			bStarted = false;
			OnAbilityEnding(Character, bWasCancelled);
		}
		CleanupAbilityState(Character, bWasCancelled);
	}

	ActivationCharacter.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

ACombatForgeCharacter* UCombatForgeGameplayAbility::GetCharacter() const
{
	return Cast<ACombatForgeCharacter>(GetAvatarActorFromActorInfo());
}

void UCombatForgeGameplayAbility::TryBeginAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACombatForgeCharacter* Character = ActivationCharacter.Get();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		constexpr bool bReplicateEndAbility = true;
		constexpr bool bWasCancelled = true;
		EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
		return;
	}

	if (!IsActive())
	{
		return;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	const FGameplayTag AbilityTag = GetPrimaryAbilityTag();
	if (AbilityTag.IsValid())
	{
		const FName EventOrigin = GetClass()->GetFName();
		FCombatForgeAbilityEventPayload Payload;
		Payload.AbilityTag = AbilityTag;
		CharacterState->AddStateTag(AbilityTag);
		// CF_LOG(TEXT("AbilityStarted %s"), *AbilityTag.ToString());
		bEventPublished = true;
		Character->SendEvent(CombatForgeTags::CombatForge_Event_AbilityStarted,
			FConstStructView::Make(Payload), EventOrigin);
		if (!IsActive())
		{
			return;
		}
	}

	bStarted = true;
	OnAbilityStarted(Character, TriggerEventData);

	if (!IsActive())
	{
		return;
	}
	const FGameplayEventData EmptyEventData;
	K2_OnAbilityStarted(Character, TriggerEventData != nullptr,
		TriggerEventData != nullptr ? *TriggerEventData : EmptyEventData);
}

void UCombatForgeGameplayAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
}

void UCombatForgeGameplayAbility::CleanupAbilityState(ACombatForgeCharacter* Character, const bool bWasCancelled)
{
	if (bEventPublished)
	{
		UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		const FGameplayTag AbilityTag = GetPrimaryAbilityTag();
		if (AbilityTag.IsValid())
		{
			const FName EventOrigin = GetClass()->GetFName();
			FCombatForgeAbilityEventPayload Payload;
			Payload.AbilityTag = AbilityTag;
			Payload.bWasCancelled = bWasCancelled;
			CharacterState->RemoveStateTag(AbilityTag);
			// CF_LOG(TEXT("AbilityStopped %s"), *AbilityTag.ToString());
			Character->SendEvent(CombatForgeTags::CombatForge_Event_AbilityStopped,
				FConstStructView::Make(Payload), EventOrigin);
		}
		bEventPublished = false;
	}
}

void UCombatForgeGameplayAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
}

FGameplayTag UCombatForgeGameplayAbility::GetPrimaryAbilityTag() const
{
    for (const FGameplayTag& AssetTag : GetAssetTags())
    {
        if (AssetTag.IsValid())
            return AssetTag;
    }

    return FGameplayTag();
}
