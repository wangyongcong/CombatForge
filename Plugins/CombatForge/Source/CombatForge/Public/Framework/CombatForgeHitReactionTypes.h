// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Common/CombatForgeHitTypes.h"
#include "Common/CombatForgeTypes.h"
#include "CombatForgeHitReactionTypes.generated.h"

class AActor;
class ACombatForgeCharacter;

UENUM(BlueprintType)
enum class ECombatForgeHitReactionVariant : uint8
{
	V1 UMETA(DisplayName = "V1"),
	V2 UMETA(DisplayName = "V2")
};

namespace CombatForgeKnockback
{
	/**
	 * Applies knockback with explicit values, for callers that source mode and strength from their own
	 * configuration rather than from the hit. Direction prefers SourceActor, falling back to HitNormal.
	 */
	COMBATFORGE_API void Apply(ACombatForgeCharacter& Character, ECombatForgeKnockbackMode Mode,
		float Strength, float KnockUpStrength, const FVector& HitNormal, const AActor* SourceActor);
}

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeKnockbackConfig
{
	GENERATED_BODY()

	/** Tags on the victim that suppress knockback entirely. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback")
	FGameplayTagContainer ImmunityTags;

	/** Tags on the victim that scale knockback by BlockingScale instead of suppressing it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback")
	FGameplayTagContainer BlockingTags;

	/** Multiplier applied to knockback strength while the victim carries a blocking tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knockback", meta = (ClampMin = "0.0"))
	float BlockingScale = 0.5f;

	/** Applies the hit's knockback to the victim, preferring SourceActor over the hit normal for direction. */
	void Apply(ACombatForgeCharacter& Character, const FCombatForgeHitData& HitData, const AActor* SourceActor) const;
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeHitQuery
{
	GENERATED_BODY()

	/**
	 * Attack identity taken from the hit event, matched by hit reaction Chooser tables.
	 * Held as a container because the Chooser Gameplay Tag column only binds to FGameplayTagContainer.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Hit Reaction")
	FGameplayTagContainer HitTags;

	/** Incoming attack direction relative to the victim's facing, resolved from the hit event. */
	UPROPERTY(BlueprintReadOnly, Category = "Hit Reaction")
	ECombatForgeDirection HitDirection = ECombatForgeDirection::Front;

	/** Weapon currently equipped by the reacting character. */
	UPROPERTY(BlueprintReadOnly, Category = "Hit Reaction")
	FGameplayTag EquippedWeapon;

	/** Alternating reaction variant selected for this hit. */
	UPROPERTY(BlueprintReadOnly, Category = "Hit Reaction")
	ECombatForgeHitReactionVariant Variant = ECombatForgeHitReactionVariant::V1;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Parry Event Payload", Category = "CombatForge|EventPayload"))
struct COMBATFORGE_API FCombatForgeParryEventPayload
{
	GENERATED_BODY()

	/** Attack type from the accepted hit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parry")
	FGameplayTag AttackType = FGameplayTag::EmptyTag;
};
