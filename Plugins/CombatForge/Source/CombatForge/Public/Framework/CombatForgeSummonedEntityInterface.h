// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Interface.h"
#include "CombatForgeSummonedEntityInterface.generated.h"

class AActor;

UINTERFACE(BlueprintType)
class COMBATFORGE_API UCombatForgeSummonedEntityInterface : public UInterface
{
	GENERATED_BODY()
};

class COMBATFORGE_API ICombatForgeSummonedEntityInterface
{
	GENERATED_BODY()

public:
	/**
	 * Called right after the summon is spawned. Summon Index is its position among everything the summoning
	 * ability has spawned in its current activation: 0 for the first, 1 for the second, and so on. Use it for
	 * ordered patterns, such as a fan of projectiles.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "CombatForge|Summon")
	void OnSummoned(AActor* Summoner, AActor* Target, int32 SummonIndex);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "CombatForge|Summon")
	void OnSummonEnded();
};
