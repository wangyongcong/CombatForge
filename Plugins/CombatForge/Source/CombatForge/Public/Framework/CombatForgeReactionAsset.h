// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CombatForgeReactionAsset.generated.h"

class UAnimMontage;

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeReactionConfig
{
	GENERATED_BODY()

public:
	/** One-shot montage that enters the reaction pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	TObjectPtr<UAnimMontage> StartMontage;

	/** In-place montage loop held for OngoingDuration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	TObjectPtr<UAnimMontage> OngoingMontage;

	/** One-shot montage that returns the character to normal locomotion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	TObjectPtr<UAnimMontage> EndMontage;

	/**
	 * Seconds the reaction holds after the most recent hit from the same attack.
	 * A sustained attack that keeps re-hitting restarts this countdown, so the reaction lasts
	 * until its hits stop. For a single-hit attack this is simply how long OngoingMontage plays.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit", meta = (ClampMin = "0.0"))
	float OngoingDuration = 2.0f;

	/** Runtime state tag owned by the task for the complete reaction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	FGameplayTag ReactionStateTag;

	/** Stops locomotion and prevents CharacterMovement input from producing movement during the reaction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	bool bBlockMovement = true;

	/** Prevents movement-driven character rotation while the reaction is active. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	bool bBlockRotation = true;

	/** Documents that the owning StateTree branch must not process normal player commands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	bool bBlockPlayerCommands = true;
};

/**
 * One complete special hit reaction variant, selected as a unit so that the Start, Ongoing and End
 * montages always belong to the same directional set.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Special Hit Reaction"))
class COMBATFORGE_API UCombatForgeReactionAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Reaction sequence played when a Chooser table selects this variant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Special Hit")
	FCombatForgeReactionConfig ReactionConfig;
};
