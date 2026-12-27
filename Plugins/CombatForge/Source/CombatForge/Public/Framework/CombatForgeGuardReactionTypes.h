// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "CombatForgeGuardReactionTypes.generated.h"

/** Gameplay outcome used when selecting a guard reaction montage. */
UENUM(BlueprintType)
enum class ECombatForgeGuardResult : uint8
{
	Normal UMETA(DisplayName = "Normal Block"),
	Broken UMETA(DisplayName = "Guard Broken")
};

/** Complete Chooser context for selecting a weapon- and direction-specific guard reaction. */
USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeGuardReactionQuery
{
	GENERATED_BODY()

	/** Incoming attack direction relative to the guarding character. */
	UPROPERTY(BlueprintReadOnly, Category = "Guard Reaction")
	ECombatForgeDirection HitDirection = ECombatForgeDirection::Front;

	/** Whether this was a normal block or a guard break. */
	UPROPERTY(BlueprintReadOnly, Category = "Guard Reaction")
	ECombatForgeGuardResult GuardResult = ECombatForgeGuardResult::Normal;

	/** Weapon type currently equipped by the guarding character. */
	UPROPERTY(BlueprintReadOnly, Category = "Guard Reaction")
	FGameplayTag EquippedWeapon;
};
