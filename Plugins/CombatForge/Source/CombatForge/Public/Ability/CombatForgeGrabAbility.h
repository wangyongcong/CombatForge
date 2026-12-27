// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "Ability/CombatForgeLibrary.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "CombatForgeGrabAbility.generated.h"

class ACombatForgeCharacter;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_GrabAbility);

/** Base ability that selects and caches a valid target for a grab interaction. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeGrabAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/** Target selected when this ability was activated. */
	UFUNCTION(BlueprintPure, Category = "CombatForge|Grab")
	ACombatForgeCharacter* GetGrabTarget() const { return GrabTarget; }

	/**
	 * Processes a hit dealt by this grab and adds the impact visuals configured on this ability.
	 * Grab abilities use it instead of ProcessHit so every grab hit shares one set of shake and freeze settings.
	 */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Grab")
	FCombatForgeHitProcessResult ProcessGrabHit(AActor* HitActor, const FHitResult& HitResult,
		FCombatForgeHitSpec HitSpec);

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Maximum horizontal distance at which a target can be grabbed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Targeting", meta = (ClampMin = "0.0"))
	float MaximumGrabDistance = 200.0f;

	/** Full horizontal targeting cone in degrees, centered on the character's forward direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Targeting", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float GrabConeAngleDegrees = 90.0f;

	/** State tag a target must hold to be eligible for this grab. Empty allows any target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Targeting")
	FGameplayTag RequiredTargetTag;

	/**
	 * Shakes and freeze played on every grab hit and on each CombatForge.Event.ImpactVisuals.
	 * The owner is the grabbing character; the target is the grabbed character.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
	FCombatForgeImpactVisuals ImpactVisuals;

	/**
	 * Chooses the closest eligible target, preferring a valid lock-on target while locked on.
	 * Characters without a target sensor, such as AI, can only grab their tracked target.
	 */
	ACombatForgeCharacter* SelectGrabTarget(const FGameplayAbilityActorInfo* ActorInfo) const;

private:
	/** Replays the impact visuals on CombatForge.Event.ImpactVisuals, for strikes that deal no hit. */
	UFUNCTION()
	void HandleImpactVisualsEvent(FGameplayEventData Payload);

	bool IsValidGrabTarget(const ACombatForgeCharacter& Character, ACombatForgeCharacter& Candidate) const;
	static void RequestFacingCharacters(ACombatForgeCharacter& Character, ACombatForgeCharacter& Target);

	UPROPERTY(Transient)
	TObjectPtr<ACombatForgeCharacter> GrabTarget = nullptr;
};
