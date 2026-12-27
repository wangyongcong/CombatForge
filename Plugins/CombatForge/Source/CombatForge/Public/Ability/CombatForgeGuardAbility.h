// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "Engine/TimerHandle.h"
#include "Framework/CombatForgeCharacterState.h"
#include "NativeGameplayTags.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeGuardAbility.generated.h"

class UGameplayEffect;
class UCombatForgeActionInput;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_GuardAbility);

/** Intercepts frontal hits and continuously spends stamina while guard is held. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeGuardAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
		const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual ECombatForgeHitHandleResult OnHit_Implementation(const FCombatForgeHitEventPayload& HitPayload) override;

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Extension point for game-specific consequences of an accepted guard hit. */
	virtual void HandleBlockResult();

	/**
	 * Keeps the guard accepting hits for this long after the button is
	 * released, so a quick tap still blocks an attack that lands a few frames later. 0 keeps the old behaviour.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.0", Units = "s"))
	float GuardReleaseGraceSeconds = 0.0f;

	/** Full horizontal guard cone in degrees, centered on the character's forward direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float GuardAngleRange = 360.0f;

	/** Turns the character's yaw toward the attacker when a hit is guarded. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard")
	uint8 bFaceAttackerOnGuard : 1 = false;

	/** Rotation mode used to face the attacker after a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (EditCondition = "bFaceAttackerOnGuard", EditConditionHides))
	ECombatForgeTurnMode FaceAttackerTurnMode = ECombatForgeTurnMode::TurnSpeed;

	/** Turn speed in degrees per second used when facing the attacker with TurnSpeed mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.0", EditCondition = "bFaceAttackerOnGuard && FaceAttackerTurnMode == ECombatForgeTurnMode::TurnSpeed", EditConditionHides))
	float FaceAttackerTurnSpeed = 360.0f;

	/** Stamina removed whenever an incoming hit is successfully guarded. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.0"))
	float StaminaCost = 0.0f;

	/** Stamina removed per second while the guard ability remains active. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.0"))
	float StaminaDrainPerSecond = 10.0f;

	/** How often the continuous stamina drain is applied. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (ClampMin = "0.01", Units = "s"))
	float StaminaDrainInterval = 0.1f;

	/** Instant additive effect used by both hit cost and continuous drain. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard")
	TSubclassOf<UGameplayEffect> StaminaCostEffectClass;

	/** SetByCaller tag used by StaminaCostEffectClass to modify stamina. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard", meta = (Categories = "SetByCaller"))
	FGameplayTag StaminaCostSetByCallerTag;

	/** Gameplay cue executed on a successful guard that leaves stamina remaining. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact", meta = (Categories = "GameplayCue"))
	FGameplayTag GuardedImpactCueTag;

	/** Enables actor time dilation for a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact")
	uint8 bUseGuardedImpactTimeDilation : 1 = false;

	/** Actor time dilation applied to both characters after a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact", meta = (EditCondition = "bUseGuardedImpactTimeDilation"))
	FCombatForgeTimeDilationRequest GuardedImpactTimeDilation;

	/** Knockback mode applied to the guarding character after a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact")
	ECombatForgeKnockbackMode GuardedKnockbackMode = ECombatForgeKnockbackMode::None;

	/** Horizontal knockback strength applied after a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact", meta = (ClampMin = "0.0", EditCondition = "GuardedKnockbackMode != ECombatForgeKnockbackMode::None"))
	float GuardedKnockbackStrength = 0.0f;

	/** Upward launch strength applied after a successful guard. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Impact", meta = (ClampMin = "0.0", EditCondition = "GuardedKnockbackMode == ECombatForgeKnockbackMode::Launch"))
	float GuardedKnockUpStrength = 0.0f;

	/** Gameplay cue executed when a guarded hit exhausts stamina. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact", meta = (Categories = "GameplayCue"))
	FGameplayTag GuardBreakImpactCueTag;

	/** Enables actor time dilation when guard is broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact")
	uint8 bUseGuardBreakImpactTimeDilation : 1 = false;

	/** Actor time dilation applied to both characters when guard is broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact", meta = (EditCondition = "bUseGuardBreakImpactTimeDilation"))
	FCombatForgeTimeDilationRequest GuardBreakImpactTimeDilation;

	/** Knockback mode applied to the guarding character when guard is broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact")
	ECombatForgeKnockbackMode GuardBreakKnockbackMode = ECombatForgeKnockbackMode::None;

	/** Horizontal knockback strength applied when guard is broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact", meta = (ClampMin = "0.0", EditCondition = "GuardBreakKnockbackMode != ECombatForgeKnockbackMode::None"))
	float GuardBreakKnockbackStrength = 0.0f;

	/** Upward launch strength applied when guard is broken. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guard Break Impact", meta = (ClampMin = "0.0", EditCondition = "GuardBreakKnockbackMode == ECombatForgeKnockbackMode::Launch"))
	float GuardBreakKnockUpStrength = 0.0f;

private:
	bool IsWithinGuardAngle(const ACombatForgeCharacter* Character, const AActor* SourceActor) const;
	const UCombatForgeActionInput* GetActionInput() const;
	void StartStaminaDrain();
	void StopStaminaDrain();
	void HandleStaminaDrainTick();
	void ApplyStaminaCost(float Cost);
	void ExecuteImpactCue(FGameplayTag CueTag, const FCombatForgeHitEventPayload& HitPayload) const;
	void ApplyImpactTimeDilation(const FCombatForgeTimeDilationRequest& Request,
		const FCombatForgeHitEventPayload& HitPayload) const;
	void ApplyKnockback(ECombatForgeKnockbackMode Mode, float Strength, float KnockUpStrength,
		const FCombatForgeHitEventPayload& HitPayload) const;
	void FaceAttacker(const FCombatForgeHitEventPayload& HitPayload) const;

	FTimerHandle StaminaDrainTimerHandle;
	bool bGuardBreakTriggered = false;
};
