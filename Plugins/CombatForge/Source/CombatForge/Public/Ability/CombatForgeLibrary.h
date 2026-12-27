// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeLibrary.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeHitSpec
{
	GENERATED_BODY()

	/** Instant damage effect. Use SetByCaller with DamageSetByCallerTag when the effect expects a runtime damage value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/** SetByCaller tag used to pass Damage to DamageEffectClass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (Categories = "SetByCaller"))
	FGameplayTag DamageSetByCallerTag;

	/** Base health damage applied through DamageEffectClass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0"))
	float Damage = 0.0f;

	/** Multiplier associated with the trace that produced this hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0"))
	float TraceDamageMultiplier = 1.0f;

	/** Normalized charge strength supplied by a charge attack. Zero means the hit is not charged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NormalizedCharge = 0.0f;

	/** Attack-authored modifiers passed to hit receivers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	FGameplayTagContainer HitModifierTags;

	/** True for the first processed hit against this target during the current ability activation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bFirstHitPerTargetInActivation = false;

	/** Allows this hit to publish its reaction event while the victim has hyper armor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bBypassHyperArmor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	FGameplayTag HitTag = FGameplayTag::EmptyTag;

	/** Instant posture damage effect. Use SetByCaller with PostureDamageSetByCallerTag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	TSubclassOf<UGameplayEffect> PostureDamageEffectClass;

	/** SetByCaller tag used to pass negative posture damage to PostureDamageEffectClass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (Categories = "SetByCaller"))
	FGameplayTag PostureDamageSetByCallerTag;

	/** Base posture removed from the target when this hit connects. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0"))
	float PostureDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	TArray<TSubclassOf<UGameplayEffect>> ExtraEffectClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	ECombatForgeKnockbackMode KnockbackMode = ECombatForgeKnockbackMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0"))
	float KnockbackStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (ClampMin = "0.0"))
	float KnockUpStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (Categories = "GameplayCue"))
	FGameplayTag ImpactCueTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bUseImpactTimeDilation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseImpactTimeDilation"))
	FCombatForgeTimeDilationRequest ImpactTimeDilation;

	/** Selects which actors are slowed when this hit is confirmed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseImpactTimeDilation"))
	ECombatForgeHitStopScope ImpactTimeDilationScope = ECombatForgeHitStopScope::Participants;

	/** Prevents authored hit stop from playing when the hit did not produce the required gameplay result. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseImpactTimeDilation"))
	ECombatForgeHitStopTrigger ImpactTimeDilationTrigger = ECombatForgeHitStopTrigger::DamageOrPosture;

	/** Shakes only the target's visual mesh when this hit is successfully processed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bUseImpactVisualShake = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseImpactVisualShake"))
	FCombatForgeVisualShakeRequest ImpactVisualShake;

	/** Shakes only the attacker's visual mesh when this hit is successfully processed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bUseAttackerVisualShake = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseAttackerVisualShake"))
	FCombatForgeVisualShakeRequest AttackerVisualShake;

	/** Fully stops the attacker and the target when this hit is successfully processed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit")
	bool bUseImpactVisualFreeze = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit", meta = (EditCondition = "bUseImpactVisualFreeze"))
	FCombatForgeVisualFreezeRequest ImpactVisualFreeze;

	bool UsesImpactVisuals() const
	{
		return bUseImpactVisualShake || bUseAttackerVisualShake || bUseImpactVisualFreeze;
	}
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeHitProcessResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	bool bProcessed = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	bool bConsumedByHitHandler = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	float AppliedDamage = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	float AppliedHealthDamage = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	float AppliedShieldDamage = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	float AppliedPostureDamage = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	float TargetPosture = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit")
	FCombatForgeHitEventPayload HitPayload;
};

UCLASS()
class COMBATFORGE_API UCombatForgeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit")
	static FCombatForgeHitProcessResult ProcessHit(AActor* SourceActor, AActor* HitActor,
		const FHitResult& HitResult, const FCombatForgeHitSpec& HitSpec);

	/** Pure policy check exposed for deterministic validation and non-melee hit producers. */
	static bool ShouldApplyImpactTimeDilation(const FCombatForgeHitProcessResult& Result,
		const FCombatForgeHitSpec& HitSpec);

	/** Fraction of resolved incoming damage that was not absorbed by Shield. */
	static float CalculateShieldPassThroughFraction(float ResolvedIncomingDamage, float ResolvedShieldDamage);

	/** Plays the shakes and freeze enabled in HitSpec on the attacker and the target without processing a hit. */
	static void ApplyImpactVisuals(AActor* SourceActor, AActor* HitActor, const FCombatForgeHitSpec& HitSpec);

	/** Adds the enabled parts of Visuals to HitSpec, with the owner as the attacker; disabled parts keep the HitSpec values. */
	static void AddImpactVisuals(FCombatForgeHitSpec& HitSpec, const FCombatForgeImpactVisuals& Visuals);

private:
	static void ApplyExtraEffects(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
		AActor* SourceActor, const FCombatForgeHitSpec& HitSpec);
	static void ExecuteImpactCue(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
		AActor* SourceActor, AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload,
		const FCombatForgeHitSpec& HitSpec);
	static FGameplayTag FindShieldHitCueTag(const UAbilitySystemComponent* TargetASC);
	static void ExecuteShieldHitCue(UAbilitySystemComponent* TargetASC, const FGameplayTag& ShieldHitCueTag,
		AActor* SourceActor, AActor* HitActor, const FCombatForgeHitEventPayload& HitPayload,
		float AppliedShieldDamage);
	static void ApplyImpactTimeDilation(AActor* SourceActor, AActor* HitActor,
		const FCombatForgeHitSpec& HitSpec);
};
