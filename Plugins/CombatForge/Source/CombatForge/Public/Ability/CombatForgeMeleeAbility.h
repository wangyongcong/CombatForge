// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "Ability/CombatForgeWarpTarget.h"
#include "ActiveMeleeTraceInfo.h"
#include "Common/CombatForgeSpawner.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameplayEffectTypes.h"
#include "NativeGameplayTags.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeMeleeAbility.generated.h"

class ACombatForgeCharacter;
class UAbilitySystemComponent;
class UAbilityTask_WaitGameplayEvent;
class UGameplayEffect;
class UMeleeTraceComponent;
class UMotionWarpingComponent;
class URootMotionModifier_Warp;
struct FCombatForgeHitSpec;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(CombatForge_Source_MeleeAbility);

UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeMeleeAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	UCombatForgeMeleeAbility(const FObjectInitializer& Initializer);

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Called after a melee hit has been fully processed. */
	virtual void OnMeleeHitTarget(AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload);

	/** Gives specialized melee abilities a chance to reject a trace contact before damage is processed. */
	virtual bool ShouldProcessMeleeHit(AActor* HitActor) const;

	/** Allows specialized melee abilities to attach additional data before the hit is processed. */
	virtual void ModifyHitSpec(FCombatForgeHitSpec& HitSpec) const;

	/** Allows specialized melee abilities to suppress repeated hit stop for selected hit specs. */
	virtual bool ShouldLimitHitStopToOncePerTarget(const FCombatForgeHitSpec& HitSpec) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage", meta = (Categories = "SetByCaller"))
	FGameplayTag DamageSetByCallerTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	float BaseDamage = 0.0f;

	/** Instant additive effect whose posture modifier uses PostureDamageSetByCallerTag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Posture")
	TSubclassOf<UGameplayEffect> PostureDamageEffectClass;

	/** SetByCaller tag used to pass negative posture damage to PostureDamageEffectClass. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Posture", meta = (Categories = "SetByCaller"))
	FGameplayTag PostureDamageSetByCallerTag;

	/** Base posture removed from the target when this attack connects. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Posture", meta = (ClampMin = "0.0"))
	float PostureDamage = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability")
	TArray<TSubclassOf<UGameplayEffect>> ExtraEffectClasses;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Direction")
	uint8 bChangeAttackDirection : 1 = false;

	/** Rotation mode used when adjusting the character toward the captured attack direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Direction", meta = (EditCondition = "bChangeAttackDirection"))
	ECombatForgeTurnMode AttackDirectionRotationMode = ECombatForgeTurnMode::Instant;

	/** Turn speed in degrees per second used when the rotation mode is TurnSpeed. Zero rotates immediately. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Direction", meta = (ClampMin = "0.0", EditCondition = "bChangeAttackDirection && AttackDirectionRotationMode == ECombatForgeTurnMode::TurnSpeed", EditConditionHides))
	float AttackDirectionTurnSpeed = 360.0f;

	/** Exponential decay rate used when the rotation mode is Decay. Zero rotates immediately. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Direction", meta = (ClampMin = "0.0", EditCondition = "bChangeAttackDirection && AttackDirectionRotationMode == ECombatForgeTurnMode::Decay", EditConditionHides))
	float DecayRate = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
	ECombatForgeKnockbackMode KnockbackMode = ECombatForgeKnockbackMode::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (ClampMin = "0.0"))
	float KnockbackStrength = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (ClampMin = "0.0", EditCondition = "KnockbackMode == ECombatForgeKnockbackMode::Launch"))
	float KnockUpStrength = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (Categories = "GameplayCue"))
	FGameplayTag ImpactCueTag;

	/**
	 * Warp points published while this ability plays. Each name must match the Warp Target Name of a motion warping
	 * notify in the montage; abilities without entries here never touch the motion warping component.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion Warp")
	TArray<FCombatForgeWarpTargetDef> WarpTargetDefs;

	/**
	 * Gameplay event, sent by a Gameplay Event notify in the attack montage, that starts Spawners. Every event starts
	 * them again, so several notifies spawn several times. Leave empty for a plain melee attack.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn")
	FGameplayTag SpawnGameplayEventTag;

	/**
	 * Spawners started on each Spawn Gameplay Event, such as a projectile thrown at a set frame of the attack. Spawned
	 * actors receive OnSummoned with their index in this activation and outlive the ability; running spawners stop
	 * when the ability ends.
	 */
	UPROPERTY(EditDefaultsOnly, Instanced, BlueprintReadOnly, Category = "Spawn")
	TArray<TObjectPtr<UCombatForgeSpawner>> Spawners;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
	uint8 bUseImpactTimeDilation : 1 = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (EditCondition = "bUseImpactTimeDilation"))
	FCombatForgeTimeDilationRequest ImpactTimeDilation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (EditCondition = "bUseImpactTimeDilation"))
	ECombatForgeHitStopScope ImpactTimeDilationScope = ECombatForgeHitStopScope::Participants;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (EditCondition = "bUseImpactTimeDilation"))
	ECombatForgeHitStopTrigger ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::DamageOrPosture;

	/** Uses a separate time-dilation request for matching melee trace hit tags. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction",
		meta = (EditCondition = "bUseImpactTimeDilation"))
	uint8 bUseImpactTimeDilationOverride : 1 = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction",
		meta = (EditCondition = "bUseImpactTimeDilation && bUseImpactTimeDilationOverride", Categories = "HitReaction"))
	FGameplayTagContainer ImpactTimeDilationOverrideHitTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction",
		meta = (EditCondition = "bUseImpactTimeDilation && bUseImpactTimeDilationOverride"))
	FCombatForgeTimeDilationRequest ImpactTimeDilationOverride;

	/**
	 * Allows only the first qualifying hit stop against each target during one ability activation.
	 * Repeated contacts still process damage, posture damage, cues, and other hit reactions.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction",
		meta = (EditCondition = "bUseImpactTimeDilation", DisplayName = "Hit Stop Once Per Target Per Activation"))
	uint8 bHitStopOncePerTargetPerActivation : 1 = false;

	/** Prevents one multi-hit trace window from restarting hit stop on the same target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction",
		meta = (EditCondition = "bUseImpactTimeDilation"))
	uint8 bHitStopOncePerTargetPerTrace : 1 = false;

	/**
	 * Shakes and freeze on each processed hit that passes the filters below.
	 * The owner is the attacker; the target is the struck actor.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
	FCombatForgeImpactVisuals ImpactVisuals;

	/**
	 * Limits impact visuals to matching melee trace hit tags.
	 * An empty container allows every processed hit from this ability.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction", meta = (Categories = "HitReaction"))
	FGameplayTagContainer ImpactVisualShakeHitTags;

	/** Prevents one multi-hit trace window from restarting impact visuals on the same target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
	uint8 bImpactVisualShakeOncePerTargetPerTrace : 1 = false;

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Hit")
	float CalculateDamage(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC) const;
	virtual float CalculateDamage_Implementation(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "CombatForge|Hit", DisplayName = "OnHitTarget", meta = (ScriptName = "OnHitTarget"))
	void K2_OnHitTarget(AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload);

	void UpdateAttackDirection(ACombatForgeCharacter* Character) const;

private:
	UFUNCTION()
	void HandleMeleeTraceHit(UMeleeTraceComponent* ThisComponent, AActor* HitActor, const FVector& HitLocation,
		const FVector& HitNormal, FName HitBoneName, FGameplayTag HitTag, FMeleeTraceInstanceHandle TraceHandle);

	void BindMeleeTrace(ACombatForgeCharacter* Character);
	void UnbindMeleeTrace();

	/** Publishes the warp points of every window that is open this frame, just before the modifiers consume them. */
	UFUNCTION()
	void HandleWarpPreUpdate(UMotionWarpingComponent* MotionWarpingComp);

	void BindMotionWarping(ACombatForgeCharacter* Character);
	void UnbindMotionWarping();

	/** Whether an already open window should recalculate its point this frame. */
	bool ShouldUpdateWarpTarget(const FCombatForgeWarpTargetDef& Def, const URootMotionModifier_Warp& WarpModifier) const;

	void PublishWarpTarget(UMotionWarpingComponent& MotionWarpingComp, const FCombatForgeWarpTargetDef& Def,
		const URootMotionModifier_Warp& WarpModifier, FCombatForgeWarpWindowState& WindowState);

	/** Whether a candidate target is close enough to be worth warping to, for the modes that have an alternative. */
	bool CanWarpToTarget(const FCombatForgeWarpTargetDef& Def, const URootMotionModifier_Warp& WarpModifier,
		const FCombatForgeWarpWindowState& WindowState, const ACombatForgeCharacter& Character,
		const AActor& Target) const;

	const FCombatForgeWarpTargetDef* FindWarpTargetDef(FName WarpTargetName) const;

	UFUNCTION()
	void HandleSpawnGameplayEvent(FGameplayEventData Payload);

	void HandleSpawnedActor(AActor* SpawnedActor, int32 SpawnIndex);

	UPROPERTY(Transient)
	TObjectPtr<UAbilityTask_WaitGameplayEvent> SpawnEventTask;

	UPROPERTY(Transient)
	FCombatForgeSpawnerGroup SpawnerGroup;

	UPROPERTY(Transient)
	TObjectPtr<ACombatForgeCharacter> BoundCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UMeleeTraceComponent> BoundMeleeTraceComponent;

	UPROPERTY(Transient)
	TObjectPtr<UMotionWarpingComponent> BoundMotionWarpingComponent;

	/** Warp target names whose window was open last frame, used to detect window entry. */
	TSet<FName> LiveWarpTargetNames;

	/** State captured for each open window, keyed by warp target name. */
	TMap<FName, FCombatForgeWarpWindowState> WarpWindowStates;

	/** Targets which already received a qualifying attack-authored hit stop during the current activation. */
	TSet<TWeakObjectPtr<AActor>> HitStopTargetsThisActivation;

	/** Targets stopped by each live trace handle; separate hit windows can each produce one hit stop. */
	TMap<uint32, TSet<TWeakObjectPtr<AActor>>> HitStopTargetsByTrace;

	/** Targets shaken by each live trace handle; separate hit windows can each produce one shake. */
	TMap<uint32, TSet<TWeakObjectPtr<AActor>>> VisualShakeTargetsByTrace;

	/** Targets which already received a processed hit during the current ability activation. */
	TSet<TWeakObjectPtr<AActor>> HitTargetsThisActivation;

	bool bHasBlueprintOnHitTarget = false;
};
