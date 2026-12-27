// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeAttributeSet.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeGameplayMessages.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeAttributeSet)

UE_DEFINE_GAMEPLAY_TAG(GameplayEffect_Buff_Shield, "GameplayEffect.Buff.Shield");
UE_DEFINE_GAMEPLAY_TAG(GameplayEffect_Buff_Shield_AbsorbsSecondaryDamage,
	"GameplayEffect.Buff.Shield.AbsorbsSecondaryDamage");

void UCombatForgeAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UCombatForgeAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCombatForgeAttributeSet, ShieldCapacity, COND_None, REPNOTIFY_Always);
}

#define CLAMP_ATTRIBUTE(Getter, Setter, MinValue, MaxValue) \
{ \
	const float ClampedValue = FMath::Clamp(Getter(), MinValue, MaxValue); \
	if (!FMath::IsNearlyEqual(Getter(), ClampedValue)) \
	{ \
		Setter(ClampedValue); \
	} \
}
#define CLAMP_MIN_ATTRIBUTE(Getter, Setter, MinValue) \
	if (Getter() < MinValue) { Setter(MinValue); }

#define CLAMP_MAX_ATTRIBUTE(Getter, Setter, MaxValue) \
	if (Getter() > MaxValue) { Setter(MaxValue); }

#define X_CLAMP_MIN_ATTRIBUTE(AttributeName, MinValue) CLAMP_MIN_ATTRIBUTE(Get##AttributeName, Set##AttributeName, MinValue)

#define X_CLAMP_MAX_ATTRIBUTE(AttributeName, MaxValue) CLAMP_MAX_ATTRIBUTE(Get##AttributeName, Set##AttributeName, MaxValue)

#define X_CLAMP_ATTRIBUTE(AttributeName, MinValue, MaxValue) CLAMP_ATTRIBUTE(Get##AttributeName, Set##AttributeName, MinValue, MaxValue)

void UCombatForgeAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetDamageAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetPostureAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxPosture());
	}
	else if (Attribute == GetMaxPostureAttribute())
	{
		NewValue = FMath::Max(1.0f, NewValue);
	}
	else if (Attribute == GetMeleeDamageReductionAttribute() || Attribute == GetPostureDamageReductionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 1.0f);
	}
	else if (Attribute == GetMeleeDamageMultiplierAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetMaxHealthAttribute() || Attribute == GetMaxStaminaAttribute() || Attribute == GetWalkSpeedAttribute())
	{
		NewValue = FMath::Max(1.0f, NewValue);
	}
}

void UCombatForgeAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		X_CLAMP_ATTRIBUTE(Health, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetMaxStaminaAttribute())
	{
		X_CLAMP_ATTRIBUTE(Stamina, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetMaxPostureAttribute())
	{
		SetPosture(FMath::Clamp(GetPosture(), 0.0f, GetMaxPosture()));
	}
}

void UCombatForgeAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float HealthBeforeClamp = GetHealth();
		const float OldHealth = HealthBeforeClamp - Data.EvaluatedData.Magnitude;
		X_CLAMP_ATTRIBUTE(Health, 0.0f, GetMaxHealth());
		const float NewHealth = GetHealth();
		if (NewHealth != OldHealth)
		{
			BroadcastHealthChanged(Data.EffectSpec.GetContext().GetOriginalInstigator(), OldHealth, NewHealth);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		const float IncomingDamage = FMath::Max(0.0f, GetDamage());
		SetDamage(0.0f);

		float CurShield = GetShield();
		const float AbsorbedDamage = FMath::Min(CurShield, IncomingDamage);
		LastResolvedIncomingDamage = IncomingDamage;
		LastResolvedShieldDamage = AbsorbedDamage;
		++DamageResolutionSequence;
		SetShield(CurShield - AbsorbedDamage);

		if (CurShield > 0.0f && GetShield() <= 0.0f)
		{
			if (UAbilitySystemComponent* AbilitySystemComponent = GetOwningAbilitySystemComponent())
			{
				const FGameplayTagContainer ShieldTags(GameplayEffect_Buff_Shield);
				AbilitySystemComponent->RemoveActiveEffectsWithGrantedTags(ShieldTags);
			}
		}

		const float HealthDamage = IncomingDamage - AbsorbedDamage;
		if (HealthDamage > 0.0f)
		{
			const float OldHealth = GetHealth();
			SetHealth(FMath::Clamp(OldHealth - HealthDamage, 0.0f, GetMaxHealth()));
			const float NewHealth = GetHealth();
			if (NewHealth != OldHealth)
			{
				BroadcastHealthChanged(Data.EffectSpec.GetContext().GetOriginalInstigator(), OldHealth, NewHealth);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
	{
		X_CLAMP_MIN_ATTRIBUTE(Shield, 0.0f);
		if (Data.EvaluatedData.Magnitude > 0.0f)
		{
			SetShieldCapacity(GetShield());
		}
	}
	else if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
	{
		X_CLAMP_ATTRIBUTE(Stamina, 0.0f, GetMaxStamina());
	}
	else if (Data.EvaluatedData.Attribute == GetPostureAttribute())
	{
		const float PostureBeforeClamp = GetPosture();
		const float OldPosture = PostureBeforeClamp - Data.EvaluatedData.Magnitude;
		X_CLAMP_ATTRIBUTE(Posture, 0.0f, GetMaxPosture());
		const float NewPosture = GetPosture();
		if (NewPosture != OldPosture)
		{
			BroadcastPostureChanged(Data.EffectSpec.GetContext().GetOriginalInstigator(), OldPosture, NewPosture);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetMeleeDamageReductionAttribute()
		|| Data.EvaluatedData.Attribute == GetPostureDamageReductionAttribute())
	{
		if (Data.EvaluatedData.Attribute == GetMeleeDamageReductionAttribute())
		{
			X_CLAMP_ATTRIBUTE(MeleeDamageReduction, 0.0f, 1.0f);
		}
		else
		{
			X_CLAMP_ATTRIBUTE(PostureDamageReduction, 0.0f, 1.0f);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		X_CLAMP_MIN_ATTRIBUTE(MaxHealth, 1.0f);
		X_CLAMP_ATTRIBUTE(Health, 0.0f, GetMaxHealth());
	}
	else if (Data.EvaluatedData.Attribute == GetMaxStaminaAttribute())
	{
		X_CLAMP_MIN_ATTRIBUTE(MaxStamina, 1.0f);
		X_CLAMP_ATTRIBUTE(Stamina, 0.0f, GetMaxStamina());
	}
	else if (Data.EvaluatedData.Attribute == GetMaxPostureAttribute())
	{
		SetMaxPosture(FMath::Max(1.0f, GetMaxPosture()));
		SetPosture(FMath::Clamp(GetPosture(), 0.0f, GetMaxPosture()));
	}
}

void UCombatForgeAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldShield)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCombatForgeAttributeSet, Shield, OldShield);
}

void UCombatForgeAttributeSet::OnRep_ShieldCapacity(const FGameplayAttributeData& OldShieldCapacity)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCombatForgeAttributeSet, ShieldCapacity, OldShieldCapacity);
}

void UCombatForgeAttributeSet::BroadcastHealthChanged(AActor* InstigatorActor, float OldHealth, float NewHealth) const
{
	if (UAbilitySystemComponent* AbilitySystemComponent = GetOwningAbilitySystemComponent())
	{
		if (AActor* TargetActor = AbilitySystemComponent->GetAvatarActor())
		{
			FMessageHealthChanged Message;
			Message.Target = TargetActor;
			Message.Instigator = InstigatorActor;
			Message.OldHealth = OldHealth;
			Message.NewHealth = NewHealth;
			Message.MaxHealth = GetMaxHealth();

			UGameplayMessageSubsystem::Get(TargetActor).BroadcastMessage(
				CombatForgeMessages::GameplayMessage_HealthChanged,
				Message);
		}
	}
}

void UCombatForgeAttributeSet::BroadcastPostureChanged(
	AActor* InstigatorActor, float OldPosture, float NewPosture) const
{
	if (UAbilitySystemComponent* AbilitySystemComponent = GetOwningAbilitySystemComponent())
	{
		if (AActor* TargetActor = AbilitySystemComponent->GetAvatarActor())
		{
			FMessagePostureChanged Message;
			Message.Target = TargetActor;
			Message.Instigator = InstigatorActor;
			Message.OldPosture = OldPosture;
			Message.NewPosture = NewPosture;
			Message.MaxPosture = GetMaxPosture();

			UGameplayMessageSubsystem::Get(TargetActor).BroadcastMessage(
				CombatForgeMessages::GameplayMessage_PostureChanged,
				Message);
		}
	}
}

#undef CLAMP_ATTRIBUTE
