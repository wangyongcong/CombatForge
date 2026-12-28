// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeSpawnerAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeSummonedEntityInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSpawnerAbility)

void UCombatForgeSpawnerAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	SpawnCount = 0;
	if (!Spawners.IsEmpty())
	{
		bSpawning = true;
		Character->OnEndPlay.AddDynamic(this, &ThisClass::HandleSpawnOwnerEndPlay);
	}
}

void UCombatForgeSpawnerAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	// Stop runtime copies even if the original character is already gone.
	if (bSpawning)
	{
		if (ACombatForgeCharacter* Character = ActivationCharacter.Get())
		{
			Character->OnEndPlay.RemoveDynamic(this, &ThisClass::HandleSpawnOwnerEndPlay);
		}
		bSpawning = false;
		StopSpawners(bWasCancelled);
		OnSpawningEnded();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCombatForgeSpawnerAbility::OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilitySpec& Spec)
{
	Super::OnAvatarSet(ActorInfo, Spec);
	if (bSpawning && ActivationCharacter.Get() != ActorInfo->AvatarActor.Get())
	{
		EndAbility(CurrentSpecHandle, ActorInfo, CurrentActivationInfo, false, true);
	}
}

void UCombatForgeSpawnerAbility::HandleSpawnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, true);
}

void UCombatForgeSpawnerAbility::WaitForSpawnEvent(FGameplayTag EventTag)
{
	if (EventTag.IsValid() && !Spawners.IsEmpty())
	{
		SpawnEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, EventTag, nullptr, false, true);
		SpawnEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleSpawnGameplayEvent);
		SpawnEventTask->ReadyForActivation();
	}
}

void UCombatForgeSpawnerAbility::HandleSpawnGameplayEvent(FGameplayEventData Payload)
{
	StartSpawners();
}

void UCombatForgeSpawnerAbility::StartSpawners()
{
	if (ACombatForgeCharacter* Character = ActivationCharacter.Get())
	{
		SpawnerGroup.Start(Spawners, this, Character, Character,
			FCombatForgeSpawnerActorSpawnedSignature::FDelegate::CreateUObject(this, &ThisClass::HandleSpawnedActor));
	}
}

void UCombatForgeSpawnerAbility::HandleSpawnedActor(AActor* SpawnedActor)
{
	const int32 SpawnIndex = SpawnCount++;
	if (SpawnedActor->GetClass()->ImplementsInterface(UCombatForgeSummonedEntityInterface::StaticClass()))
	{
		ICombatForgeSummonedEntityInterface::Execute_OnSummoned(SpawnedActor, ActivationCharacter.Get(), nullptr, SpawnIndex);
	}
}

void UCombatForgeSpawnerAbility::StopSpawners(bool bWasCancelled)
{
	if (SpawnEventTask != nullptr)
	{
		SpawnEventTask->EndTask();
		SpawnEventTask = nullptr;
	}
	SpawnerGroup.Stop(bWasCancelled);
}
