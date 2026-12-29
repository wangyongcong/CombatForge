// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeMeleeAbility.h"
#include "Ability/CombatForgeSummonAbility.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeSummonedEntityInterface.h"
#include "CombatForgeSpawnerTestTypes.generated.h"

UCLASS(Transient, NotBlueprintable, Hidden)
class ACombatForgeTestSpawn : public AActor, public ICombatForgeSummonedEntityInterface
{
	GENERATED_BODY()

public:
	virtual void OnSummoned_Implementation(AActor* Summoner, AActor* Target, int32 SummonIndex) override
	{
		Index = SummonIndex;
	}

	virtual void OnSummonEnded_Implementation() override { bEnded = true; }

	bool bEnded = false;
	int32 Index = INDEX_NONE;
};

UCLASS(Transient, NotBlueprintable, Hidden)
class UCombatForgeTestTimedSpawner : public UCombatForgeTimedSpawner
{
	GENERATED_BODY()

public:
	UCombatForgeTestTimedSpawner()
	{
		SpawnEntries.AddDefaulted_GetRef().ActorClass = ACombatForgeTestSpawn::StaticClass();
		InitialSpawnCount = 1;
		MaxAliveCount = 1;
	}
};

UCLASS(Transient, NotBlueprintable, Hidden)
class UCombatForgeTestMeleeAbility : public UCombatForgeMeleeAbility
{
	GENERATED_BODY()

public:
	void Configure(FGameplayTag EventTag)
	{
		SpawnGameplayEventTag = EventTag;
		Spawners.Add(NewObject<UCombatForgeTestTimedSpawner>(this));
	}
};

UCLASS(Transient, NotBlueprintable, Hidden)
class UCombatForgeTestSummonAbility : public UCombatForgeSummonAbility
{
	GENERATED_BODY()

public:
	UCombatForgeTestSummonAbility(const FObjectInitializer& Initializer)
		: Super(Initializer)
	{
		SetAssetTags(FGameplayTagContainer(CombatForgeTags::CombatForge_Event_SpecialAttack));
	}

	void UseEndCallback() { EndAction = ECombatForgeSummonEndAction::None; }

	void Configure()
	{
		HoldTime = 0.1f;
		Spawners.Add(NewObject<UCombatForgeTestTimedSpawner>(this));
	}
};
