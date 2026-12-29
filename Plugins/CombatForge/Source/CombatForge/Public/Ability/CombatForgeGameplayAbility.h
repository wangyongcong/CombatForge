// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameplayTagContainer.h"
#include "Common/CombatForgeGameplayTags.h"
#include "CombatForgeGameplayAbility.generated.h"

class ACombatForgeCharacter;

USTRUCT(BlueprintType, meta = (DisplayName = "Ability Event Payload", Category = "CombatForge|EventPayload"))
struct FCombatForgeAbilityEventPayload
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FGameplayTag AbilityTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bWasCancelled = false;
};

UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCombatForgeGameplayAbility(const FObjectInitializer& Initializer);

	/** Base weight used when this ability participates in weighted selection. Zero excludes the ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float Weight = 1.0f;

	/** Whether an active global cooldown prevents this ability from activating. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooldown")
	bool bAffectedByGlobalCooldown = false;

	/** Global cooldown duration applied on commit. Zero does not apply a global cooldown. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooldown", meta = (ClampMin = "0.0", Units = "s"))
	float GlobalCooldownSeconds = 0.0f;

	/** Global cooldown tag used for blocking and application. Empty uses CombatForge.Cooldown.Global. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooldown")
	FGameplayTag GlobalCooldownTag = CombatForgeTags::CombatForge_Cooldown_Global;

	/** Generic cooldown duration applied on commit. Zero uses the inherited GAS cooldown configuration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooldown", meta = (ClampMin = "0.0", Units = "s"))
	float CooldownSeconds = 0.0f;

	/** Cooldown tag used by CooldownSeconds. Empty uses the ability's primary asset tag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cooldown")
	FGameplayTag CooldownTag;

	/** Gives an active defensive ability an opportunity to consume an incoming hit. */
	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Ability")
	ECombatForgeHitHandleResult OnHit(const FCombatForgeHitEventPayload& HitPayload);
	virtual ECombatForgeHitHandleResult OnHit_Implementation(const FCombatForgeHitEventPayload& HitPayload);

	/** Returns the first valid asset tag used as this ability's gameplay identity. */
	FGameplayTag GetPrimaryAbilityTag() const;

	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

protected:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Ability")
	ACombatForgeCharacter* GetCharacter() const;

	/** Called after the ability commits successfully. Character is guaranteed to be valid. */
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData);

	/** Blueprint extension point called after the ability commits successfully. */
	UFUNCTION(BlueprintImplementableEvent, Category = "CombatForge|Ability", DisplayName = "On Ability Started",
		meta = (ScriptName = "OnAbilityStarted"))
	void K2_OnAbilityStarted(ACombatForgeCharacter* Character, bool bTriggeredByEvent,
		const FGameplayEventData& TriggerEventData);

	/** Called only for an activation that reached OnAbilityStarted. Character is guaranteed to be valid. */
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled);

	// GAS may clear or replace the avatar before the activation is cleaned up.
	TWeakObjectPtr<ACombatForgeCharacter> ActivationCharacter;

private:
	FGameplayTag GetResolvedCooldownTag() const;
	FGameplayTag GetResolvedGlobalCooldownTag() const;
	void ApplyCooldownEffect(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
		FGameplayTag GrantedTag, float Duration) const;
	void TryBeginAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData);
	void CleanupAbilityState(ACombatForgeCharacter* Character, bool bWasCancelled);

	mutable FGameplayTagContainer GenericCooldownTags;
	bool bStarted = false;
	bool bEventPublished = false;
};
