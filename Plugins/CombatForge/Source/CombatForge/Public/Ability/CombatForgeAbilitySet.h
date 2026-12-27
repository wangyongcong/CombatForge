// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpecHandle.h"
#include "CombatForgeAbilitySet.generated.h"

class UGameplayAbility;

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeAbilitySetEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability Set")
	TSubclassOf<UGameplayAbility> AbilityClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability Set", meta = (ClampMin = "1"))
	int32 AbilityLevel = 1;
};

USTRUCT()
struct COMBATFORGE_API FCombatForgeGrantedAbilitySet
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<const class UCombatForgeAbilitySet> AbilitySet = nullptr;

	UPROPERTY(Transient)
	TArray<FGameplayAbilitySpecHandle> AbilityHandles;
};

UCLASS(BlueprintType)
class COMBATFORGE_API UCombatForgeAbilitySet : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability Set")
	TArray<FCombatForgeAbilitySetEntry> Abilities;
};
