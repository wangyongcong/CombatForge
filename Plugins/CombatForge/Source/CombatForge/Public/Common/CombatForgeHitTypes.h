// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CombatForgeHitTypes.generated.h"

class AActor;

UENUM(BlueprintType)
enum class ECombatForgeHitHandleResult : uint8
{
	Continue UMETA(DisplayName = "Continue"),
	Consume UMETA(DisplayName = "Consume")
};

UENUM(BlueprintType)
enum class ECombatForgeKnockbackMode : uint8
{
	None UMETA(DisplayName = "None"),
	GroundedImpulse UMETA(DisplayName = "Grounded Impulse"),
	Launch UMETA(DisplayName = "Launch")
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeHitData
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FVector HitNormal = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FName HitBoneName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FGameplayTag HitTag = FGameplayTag::EmptyTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	ECombatForgeKnockbackMode KnockbackMode = ECombatForgeKnockbackMode::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float KnockbackStrength = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float KnockUpStrength = 0.0f;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Hit Event Payload", Category = "CombatForge|EventPayload"))
struct COMBATFORGE_API FCombatForgeHitEventPayload
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FCombatForgeHitData HitData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float Damage = 0.0f;

	/** Damage multiplier supplied by the melee trace that produced this hit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float TraceDamageMultiplier = 1.0f;

	/** Normalized charge strength supplied by a charge attack. Zero means the hit is not charged. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float NormalizedCharge = 0.0f;

	/** Attack-authored modifiers carried by this hit, such as a full charge. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FGameplayTagContainer HitModifierTags;

	/** True for the first processed hit against this target during the current ability activation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	bool bFirstHitPerTargetInActivation = false;

	/** Allows this hit to publish its reaction event while the victim has hyper armor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	bool bBypassHyperArmor = false;

	/** Target posture after this hit's posture damage has been applied. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	float Posture = 0.0f;
};
