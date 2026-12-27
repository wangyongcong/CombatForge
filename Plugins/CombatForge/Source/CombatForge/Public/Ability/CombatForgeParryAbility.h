// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeParryAbility.generated.h"

class UGameplayEffect;

/** Applies posture damage when the active player parry accepts an incoming attack. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeParryAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	UCombatForgeParryAbility(const FObjectInitializer& ObjectInitializer);

	virtual ECombatForgeHitHandleResult OnHit_Implementation(const FCombatForgeHitEventPayload& HitPayload) override;

protected:
	/** Blueprint extension point called after this ability successfully parries an incoming hit. */
	UFUNCTION(BlueprintImplementableEvent, Category = "CombatForge|Parry")
	void OnParry(bool IsPostureBroken, FVector HitLocation, FVector HitNormal);

	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** True for a parryable hit while both characters are in a parry window and the attacker is inside the parry cone. */
	bool CanParryHit(const FCombatForgeHitEventPayload& HitPayload, const ACombatForgeCharacter& SourceCharacter) const;

	/** Applies the configured normal or posture-break hit stop and impact visuals to both parry participants. */
	void ApplyParryImpact(bool bIsPostureBroken, ACombatForgeCharacter* SourceCharacter) const;

	/** Full horizontal parry cone in degrees, centered on the character's forward direction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float ParryAcceptanceAngle = 120.0f;

	/** Instant additive effect whose posture modifier uses CombatForge.SetByCaller.PostureDamage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry")
	TSubclassOf<UGameplayEffect> PostureDamageEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry", meta = (Categories = "SetByCaller"))
	FGameplayTag DamageSetByCallerTag;

	/** Posture removed from the target by a partial parry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry", meta = (ClampMin = "0.0"))
	float PostureDamage = 40.0f;

	/** Enables actor time dilation for both combatants after a successful parry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Impact")
	uint8 bUseParryImpactTimeDilation : 1 = false;

	/** Actor time dilation applied to the defender and attacker after a successful parry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Impact",
		meta = (EditCondition = "bUseParryImpactTimeDilation"))
	FCombatForgeTimeDilationRequest ParryImpactTimeDilation;

	/** Shakes and freeze after a successful parry. The owner is the defender; the target is the attacker. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Impact")
	FCombatForgeImpactVisuals ParryImpactVisuals;

	/** Enables actor time dilation after a parry that breaks the attacker's posture. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Break Impact")
	uint8 bUseParryBreakImpactTimeDilation : 1 = false;

	/** Actor time dilation applied to the defender and attacker after a posture-breaking parry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Break Impact",
		meta = (EditCondition = "bUseParryBreakImpactTimeDilation"))
	FCombatForgeTimeDilationRequest ParryBreakImpactTimeDilation;

	/** Uses ParryBreakImpactVisuals instead of ParryImpactVisuals after a posture-breaking parry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Break Impact")
	uint8 bUseParryBreakImpactVisuals : 1 = false;

	/** Shakes and freeze after a posture-breaking parry. The owner is the defender; the target is the attacker. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Break Impact",
		meta = (EditCondition = "bUseParryBreakImpactVisuals"))
	FCombatForgeImpactVisuals ParryBreakImpactVisuals;

private:
	void ApplyParryHitStop(bool bIsPostureBroken, ACombatForgeCharacter* SourceCharacter) const;
	void ApplyParryImpactVisuals(bool bIsPostureBroken, ACombatForgeCharacter* SourceCharacter) const;
	void ApplyImpactTimeDilation(const FCombatForgeTimeDilationRequest& Request,
		ACombatForgeCharacter* SourceCharacter) const;
};
