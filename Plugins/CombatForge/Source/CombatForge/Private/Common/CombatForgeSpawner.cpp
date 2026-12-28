// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeSpawner.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Framework/CombatForgeCharacter.h"
#include "GameFramework/Pawn.h"
#include "GenericTeamAgentInterface.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSpawner)

UWorld* UCombatForgeSpawner::GetWorld() const
{
	if (AActor* Owner = OwnerActor.Get())
	{
		return Owner->GetWorld();
	}

	return nullptr;
}

void UCombatForgeSpawner::StartSpawner(AActor* InOwnerActor, APawn* InInstigatorPawn)
{
	if (!OwnerActor.IsExplicitlyNull())
	{
		OnStopSpawner(true);
	}
	OwnerActor = InOwnerActor;
	InstigatorPawn = InInstigatorPawn;
	OnStartSpawner();
}

void UCombatForgeSpawner::StopSpawner(bool bWasCancelled)
{
	OnActorSpawned.Clear();
	OnStopSpawner(bWasCancelled);
	OwnerActor = nullptr;
	InstigatorPawn = nullptr;
}

void UCombatForgeSpawner::OnStartSpawner_Implementation()
{
}

void UCombatForgeSpawner::OnStopSpawner_Implementation(bool bWasCancelled)
{
	(void)bWasCancelled;
}

AActor* UCombatForgeSpawner::SpawnOne()
{
	return SpawnEntry(ChooseSpawnEntry());
}

AActor* UCombatForgeSpawner::SpawnEntry(const FCombatForgeSpawnEntry& Entry)
{
	UWorld* World = GetWorld();
	AActor* Owner = OwnerActor.Get();
	if (World == nullptr || Owner == nullptr || Entry.ActorClass == nullptr)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = Entry.bSetOwnerToSpawnerOwner ? Owner : nullptr;
	SpawnParameters.Instigator = Entry.bSetInstigatorToSpawnerInstigator ? InstigatorPawn.Get() : nullptr;
	SpawnParameters.SpawnCollisionHandlingOverride = Entry.SpawnCollisionHandling;

	const FTransform SpawnTransform = ApplySpawnPlacement(ResolveSpawnTransform(), Entry.Placement);
	AActor* SpawnedActor = World->SpawnActor<AActor>(Entry.ActorClass, SpawnTransform, SpawnParameters);
	if (SpawnedActor == nullptr)
	{
		return nullptr;
	}

	if (const IGenericTeamAgentInterface* OwnerTeamAgent = Cast<IGenericTeamAgentInterface>(Owner))
	{
		if (IGenericTeamAgentInterface* SpawnedTeamAgent = Cast<IGenericTeamAgentInterface>(SpawnedActor))
		{
			SpawnedTeamAgent->SetGenericTeamId(OwnerTeamAgent->GetGenericTeamId());
		}
	}

	OnActorSpawned.Broadcast(SpawnedActor);
	return SpawnedActor;
}

FTransform UCombatForgeSpawner::ResolveSpawnTransform() const
{
	AActor* Owner = OwnerActor.Get();
	if (Owner == nullptr)
	{
		return FTransform::Identity;
	}

	FTransform OriginTransform = Owner->GetActorTransform();
	if (SpawnLocationMode == ECombatForgeSpawnLocationMode::OwnerSocket && !SpawnSocketName.IsNone())
	{
		if (const ACombatForgeCharacter* SourceCharacter = Cast<ACombatForgeCharacter>(Owner))
		{
			if (const USkeletalMeshComponent* MeshComponent = SourceCharacter->GetMesh();
				MeshComponent != nullptr && MeshComponent->DoesSocketExist(SpawnSocketName))
			{
				OriginTransform = MeshComponent->GetSocketTransform(SpawnSocketName);
			}
		}
	}
	else if (SpawnLocationMode == ECombatForgeSpawnLocationMode::RandomAroundOwner)
	{
		const float MaxDistance = FMath::Max(RandomMinDistance, RandomMaxDistance);
		const float MinDistance = FMath::Min(RandomMinDistance, MaxDistance);
		const float Distance = FMath::RandRange(MinDistance, MaxDistance);
		const float AngleRadians = FMath::RandRange(0.0f, 2.0f * PI);
		const FVector Offset(FMath::Cos(AngleRadians) * Distance, FMath::Sin(AngleRadians) * Distance, RandomZOffset);

		OriginTransform.SetLocation(Owner->GetActorLocation() + Offset);
		OriginTransform.SetRotation(Owner->GetActorQuat());
	}

	return RelativeSpawnTransform * OriginTransform;
}

FTransform UCombatForgeSpawner::ApplySpawnPlacement(
	const FTransform& SpawnTransform, const FCombatForgeSpawnPlacement& Placement) const
{
	FTransform AdjustedTransform = Placement.RelativeTransform * SpawnTransform;
	if (!Placement.bProjectToGround)
	{
		return AdjustedTransform;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return AdjustedTransform;
	}

	const FVector TraceOrigin = AdjustedTransform.GetLocation();
	const FVector TraceStart = TraceOrigin + FVector::UpVector * Placement.GroundTraceUpDistance;
	const FVector TraceEnd = TraceOrigin - FVector::UpVector * Placement.GroundTraceDownDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatForgeSpawnerGroundTrace), false);
	if (AActor* Owner = OwnerActor.Get())
	{
		QueryParams.AddIgnoredActor(Owner);
	}

	FHitResult HitResult;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, Placement.GroundTraceChannel, QueryParams))
	{
		AdjustedTransform.SetLocation(HitResult.ImpactPoint + FVector::UpVector * Placement.GroundOffset);
	}

	return AdjustedTransform;
}

FCombatForgeSpawnEntry UCombatForgeSpawner::ChooseSpawnEntry() const
{
	if (SpawnEntries.IsEmpty())
	{
		return FCombatForgeSpawnEntry();
	}

	float TotalWeight = 0.0f;
	for (const FCombatForgeSpawnEntry& Entry : SpawnEntries)
	{
		TotalWeight += FMath::Max(Entry.Weight, 0.0f);
	}

	if (TotalWeight <= 0.0f)
	{
		return SpawnEntries[0];
	}

	float WeightCursor = FMath::FRandRange(0.0f, TotalWeight);
	for (const FCombatForgeSpawnEntry& Entry : SpawnEntries)
	{
		WeightCursor -= FMath::Max(Entry.Weight, 0.0f);
		if (WeightCursor <= 0.0f)
		{
			return Entry;
		}
	}

	return SpawnEntries.Last();
}

void UCombatForgeImmediateSpawner::OnStartSpawner_Implementation()
{
	for (const FCombatForgeSpawnEntry& Entry : SpawnEntries)
	{
		SpawnEntry(Entry);
	}
}

void UCombatForgeTimedSpawner::OnStartSpawner_Implementation()
{
	bSpawnerActive = true;
	TotalSpawnedCount = 0;
	SpawnBatch(InitialSpawnCount);
	ScheduleNextSpawn();
}

void UCombatForgeTimedSpawner::OnStopSpawner_Implementation(bool bWasCancelled)
{
	(void)bWasCancelled;
	bSpawnerActive = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}
	for (const TWeakObjectPtr<AActor>& SpawnedActor : SpawnedActors)
	{
		if (AActor* Actor = SpawnedActor.Get())
		{
			Actor->OnDestroyed.RemoveDynamic(this, &ThisClass::HandleSpawnedActorDestroyed);
		}
	}
	SpawnedActors.Reset();
}

void UCombatForgeTimedSpawner::HandleSpawnTimer()
{
	if (!bSpawnerActive)
	{
		return;
	}

	CleanupSpawnedActors();
	SpawnBatch(SpawnBatchSize);
	ScheduleNextSpawn();
}

void UCombatForgeTimedSpawner::SpawnBatch(int32 Count)
{
	for (int32 Index = 0; Index < Count && CanSpawnMore(); ++Index)
	{
		AActor* SpawnedActor = SpawnOne();
		// Spawn callbacks can cancel the ability before SpawnOne returns.
		if (!bSpawnerActive)
		{
			return;
		}
		if (SpawnedActor == nullptr)
		{
			continue;
		}

		++TotalSpawnedCount;
		if (IsValid(SpawnedActor))
		{
			SpawnedActors.Add(SpawnedActor);
			SpawnedActor->OnDestroyed.AddDynamic(this, &ThisClass::HandleSpawnedActorDestroyed);
		}
	}
}

void UCombatForgeTimedSpawner::HandleSpawnedActorDestroyed(AActor* DestroyedActor)
{
	SpawnedActors.RemoveAllSwap([DestroyedActor](const TWeakObjectPtr<AActor>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == DestroyedActor;
	});

	// Only wake a dormant spawner. Rescheduling while a spawn is already pending replaces
	// that timer, delaying the next spawn by another full interval on every death.
	UWorld* World = GetWorld();
	if (bSpawnerActive && CanSpawnMore()
		&& World != nullptr && !World->GetTimerManager().IsTimerActive(SpawnTimerHandle))
	{
		ScheduleNextSpawn();
	}
}

void UCombatForgeTimedSpawner::ScheduleNextSpawn()
{
	if (!bSpawnerActive || !CanSpawnMore())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		SpawnTimerHandle, this, &ThisClass::HandleSpawnTimer, FMath::Max(SpawnIntervalSeconds, 0.01f), false);
}

void UCombatForgeTimedSpawner::CleanupSpawnedActors()
{
	SpawnedActors.RemoveAllSwap([](const TWeakObjectPtr<AActor>& Entry)
	{
		return !Entry.IsValid();
	});
}

bool UCombatForgeTimedSpawner::CanSpawnMore() const
{
	if (MaxTotalSpawnCount > 0 && TotalSpawnedCount >= MaxTotalSpawnCount)
	{
		return false;
	}

	if (MaxAliveCount > 0 && GetAliveSpawnCount() >= MaxAliveCount)
	{
		return false;
	}

	return true;
}

int32 UCombatForgeTimedSpawner::GetAliveSpawnCount() const
{
	int32 AliveCount = 0;
	for (const TWeakObjectPtr<AActor>& SpawnedActor : SpawnedActors)
	{
		if (SpawnedActor.IsValid())
		{
			++AliveCount;
		}
	}

	return AliveCount;
}

void FCombatForgeSpawnerGroup::Start(const TArray<TObjectPtr<UCombatForgeSpawner>>& Templates, UObject* Outer,
	AActor* InOwnerActor, APawn* InInstigatorPawn, const FCombatForgeSpawnerActorSpawnedSignature::FDelegate& OnActorSpawned)
{
	for (UCombatForgeSpawner* Template : Templates)
	{
		if (Template == nullptr)
		{
			continue;
		}

		UCombatForgeSpawner* RuntimeSpawner = DuplicateObject<UCombatForgeSpawner>(Template, Outer);
		if (RuntimeSpawner == nullptr)
		{
			continue;
		}

		const int32 RuntimeIndex = ActiveSpawners.Add(RuntimeSpawner);
		RuntimeSpawner->OnActorSpawned.Add(OnActorSpawned);
		RuntimeSpawner->StartSpawner(InOwnerActor, InInstigatorPawn);
		if (!ActiveSpawners.IsValidIndex(RuntimeIndex) || ActiveSpawners[RuntimeIndex] != RuntimeSpawner)
		{
			break;
		}
	}
}

void FCombatForgeSpawnerGroup::Stop(bool bWasCancelled)
{
	auto StoppingSpawners = MoveTemp(ActiveSpawners);
	for (UCombatForgeSpawner* ActiveSpawner : StoppingSpawners)
	{
		if (ActiveSpawner != nullptr)
		{
			ActiveSpawner->StopSpawner(bWasCancelled);
		}
	}
}
