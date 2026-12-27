// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "CombatForgeAttributeSet.generated.h"

/**
 * Granted by whatever effect represents the shielded state. CombatForge removes every effect
 * carrying this tag once Shield reaches zero, so the buff ends when the shield breaks rather
 * than when its duration expires.
 */
UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayEffect_Buff_Shield);

/** Opt-in for shields that also absorb posture damage. */
COMBATFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayEffect_Buff_Shield_AbsorbsSecondaryDamage);

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

struct FGameplayEffectModCallbackData;

UCLASS()
class COMBATFORGE_API UCombatForgeAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Monotonically identifies the most recent execution of the Damage meta attribute. */
	uint64 GetDamageResolutionSequence() const { return DamageResolutionSequence; }
	float GetLastResolvedIncomingDamage() const { return LastResolvedIncomingDamage; }
	float GetLastResolvedShieldDamage() const { return LastResolvedShieldDamage; }

	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData Health = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData MaxHealth = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, MaxHealth)

	/** Remaining damage capacity provided by the active shield. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "Combat Attributes")
	FGameplayAttributeData Shield = 0.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, Shield)

	/** Initial capacity of the current shield application, used to normalize shield presentation. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldCapacity, Category = "Combat Attributes")
	FGameplayAttributeData ShieldCapacity = 0.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, ShieldCapacity)

	/** Transient positive damage resolved against Shield before Health, then reset to zero. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData Damage = 0.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, Damage)

	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData Stamina = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, Stamina)

	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData MaxStamina = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, MaxStamina)

	/** Remaining posture. Reaching zero allows incoming hits to stagger this character. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData Posture = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, Posture)

	/** Posture damage required to break this character's posture. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes")
	FGameplayAttributeData MaxPosture = 100.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, MaxPosture)

	/** Fraction of incoming posture damage prevented. 0.0 means no reduction, 1.0 means full reduction. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	FGameplayAttributeData PostureDamageReduction = 0.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, PostureDamageReduction)

	/** Fraction of incoming melee damage prevented. 0.0 means no reduction, 1.0 means full reduction. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	FGameplayAttributeData MeleeDamageReduction = 0.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, MeleeDamageReduction)

	/** Scale applied to the melee damage this character deals. 1.0 means unchanged, 1.5 means half again as much. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat Attributes", meta = (ClampMin = "0.0"))
	FGameplayAttributeData MeleeDamageMultiplier = 1.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, MeleeDamageMultiplier)

	UPROPERTY(BlueprintReadOnly, Category = "Movement Attributes")
	FGameplayAttributeData WalkSpeed = 400.0f;
	ATTRIBUTE_ACCESSORS(UCombatForgeAttributeSet, WalkSpeed)

private:
	UFUNCTION()
	void OnRep_Shield(const FGameplayAttributeData& OldShield);

	UFUNCTION()
	void OnRep_ShieldCapacity(const FGameplayAttributeData& OldShieldCapacity);

	void BroadcastHealthChanged(AActor* InstigatorActor, float OldHealth, float NewHealth) const;
	void BroadcastPostureChanged(AActor* InstigatorActor, float OldPosture, float NewPosture) const;

	uint64 DamageResolutionSequence = 0;
	float LastResolvedIncomingDamage = 0.0f;
	float LastResolvedShieldDamage = 0.0f;
};
