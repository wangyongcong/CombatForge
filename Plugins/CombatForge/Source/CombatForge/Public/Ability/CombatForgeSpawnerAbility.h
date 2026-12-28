// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "Common/CombatForgeSpawner.h"
#include "CombatForgeSpawnerAbility.generated.h"

class UAbilityTask_WaitGameplayEvent;

/** Owns runtime spawners and their shared spawn index for one ability activation. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeSpawnerAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	/** Each trigger starts fresh copies. Earlier copies keep running until stopped or the ability ends. */
	UPROPERTY(EditDefaultsOnly, Instanced, BlueprintReadOnly, Category = "Spawn")
	TArray<TObjectPtr<UCombatForgeSpawner>> Spawners;

	void WaitForSpawnEvent(FGameplayTag EventTag);
	void StartSpawners();
	void StopSpawners(bool bWasCancelled);

	UFUNCTION()
	virtual void HandleSpawnGameplayEvent(FGameplayEventData Payload);

	virtual void HandleSpawnedActor(AActor* SpawnedActor);
	virtual void OnSpawningEnded() {}

private:
	UFUNCTION()
	void HandleSpawnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	UPROPERTY(Transient)
	TObjectPtr<UAbilityTask_WaitGameplayEvent> SpawnEventTask;

	UPROPERTY(Transient)
	FCombatForgeSpawnerGroup SpawnerGroup;

	bool bSpawning = false;
	int32 SpawnCount = 0;
};
