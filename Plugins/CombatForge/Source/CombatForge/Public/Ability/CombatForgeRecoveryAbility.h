// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "AttributeSet.h"
#include "Engine/TimerHandle.h"
#include "GameplayEffectTypes.h"
#include "CombatForgeRecoveryAbility.generated.h"

class UGameplayEffect;
struct FOnAttributeChangeData;

/** Passive ability that starts periodic attribute recovery after a resettable delay. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeRecoveryAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	UCombatForgeRecoveryAbility(const FObjectInitializer& Initializer);

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
		const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Attribute restored by this ability, for example Posture or Stamina. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery")
	FGameplayAttribute RecoveredAttribute;

	/** Attribute defining the fully recovered value, for example MaxPosture or MaxStamina. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery")
	FGameplayAttribute MaxRecoveredAttribute;

	/** Time after the most recent attribute loss before recovery starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery", meta = (ClampMin = "0.0"))
	float RecoveryDelay = 3.0f;

	/** Infinite periodic effect that increases RecoveredAttribute. Removed when the attribute is full or lost again. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery")
	TSubclassOf<UGameplayEffect> RecoveryEffectClass;

	/** Whether depletion to zero uses DepletedRecoveryDelay instead of RecoveryDelay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery Depleted")
	bool bUseDepletedRecoveryDelay = false;

	/** Time before recovery starts after the recovered attribute reaches zero. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery Depleted",
		meta = (ClampMin = "0.0", EditCondition = "bUseDepletedRecoveryDelay"))
	float DepletedRecoveryDelay = 3.0f;

	/** Optional effect used when recovery starts after depletion to zero. May be instant or ongoing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recovery Depleted")
	TSubclassOf<UGameplayEffect> DepletedRecoveryEffectClass;

private:
	void HandleRecoveredAttributeChanged(const FOnAttributeChangeData& ChangeData);
	void HandleMaxRecoveredAttributeChanged(const FOnAttributeChangeData& ChangeData);
	void RestartRecoveryDelay();
	void StartRecoveryEffect();
	void StopRecoveryEffect();
	bool IsFullyRecovered() const;
	bool IsDepleted() const;
	float GetActiveRecoveryDelay() const;
	TSubclassOf<UGameplayEffect> GetActiveRecoveryEffectClass() const;

	FTimerHandle RecoveryDelayTimerHandle;
	FActiveGameplayEffectHandle RecoveryEffectHandle;
	bool bUseDepletedRecovery = false;
};
