// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "CombatForgeSpawner.generated.h"

class AActor;
class APawn;

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatForgeSpawnerActorSpawnedSignature, AActor*);

UENUM(BlueprintType)
enum class ECombatForgeSpawnLocationMode : uint8
{
	OwnerTransform UMETA(DisplayName = "Owner Transform"),
	OwnerSocket UMETA(DisplayName = "Owner Socket"),
	RandomAroundOwner UMETA(DisplayName = "Random Around Owner"),
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeSpawnPlacement
{
	GENERATED_BODY()

	/** Per-entry transform applied after the spawner resolves its base spawn transform. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	FTransform RelativeTransform = FTransform::Identity;

	/** If true, traces downward and moves the spawn point onto the first blocking ground hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	bool bProjectToGround = false;

	/** Collision channel used when projecting the spawn point to ground. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement",
		meta = (EditCondition = "bProjectToGround", EditConditionHides))
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_Visibility;

	/** Distance above the adjusted spawn point where the ground trace starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0.0",
		EditCondition = "bProjectToGround", EditConditionHides))
	float GroundTraceUpDistance = 200.0f;

	/** Distance below the adjusted spawn point where the ground trace ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement", meta = (ClampMin = "0.0",
		EditCondition = "bProjectToGround", EditConditionHides))
	float GroundTraceDownDistance = 500.0f;

	/** Vertical offset added after a ground hit is found. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement",
		meta = (EditCondition = "bProjectToGround", EditConditionHides))
	float GroundOffset = 0.0f;
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeSpawnEntry
{
	GENERATED_BODY()

	/** Actor class to spawn. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner")
	TSubclassOf<AActor> ActorClass;

	/** Spawned actor owner is set to the spawner owner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner")
	bool bSetOwnerToSpawnerOwner = true;

	/** Spawned actor instigator is set to the spawner instigator. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner")
	bool bSetInstigatorToSpawnerInstigator = true;

	/** Collision handling method used for this spawned actor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner")
	ESpawnActorCollisionHandlingMethod SpawnCollisionHandling =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	/** Relative selection weight when a spawner chooses one entry from several candidates. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0.0"))
	float Weight = 1.0f;

	/** Per-entry placement adjustment applied after the spawner chooses the base spawn location. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Placement")
	FCombatForgeSpawnPlacement Placement;
};

UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class COMBATFORGE_API UCombatForgeSpawner : public UObject
{
	GENERATED_BODY()

public:
	virtual UWorld* GetWorld() const override;

	FCombatForgeSpawnerActorSpawnedSignature OnActorSpawned;

	void StartSpawner(AActor* InOwnerActor, APawn* InInstigatorPawn);
	void StopSpawner(bool bWasCancelled);

protected:
	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Spawner")
	void OnStartSpawner();
	virtual void OnStartSpawner_Implementation();

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Spawner")
	void OnStopSpawner(bool bWasCancelled);
	virtual void OnStopSpawner_Implementation(bool bWasCancelled);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Spawner")
	AActor* SpawnOne();

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Spawner")
	AActor* SpawnEntry(const FCombatForgeSpawnEntry& Entry);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Spawner")
	FTransform ResolveSpawnTransform() const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Spawner")
	FTransform ApplySpawnPlacement(const FTransform& SpawnTransform, const FCombatForgeSpawnPlacement& Placement) const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Spawner")
	FCombatForgeSpawnEntry ChooseSpawnEntry() const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner")
	TArray<FCombatForgeSpawnEntry> SpawnEntries;

	/** How this spawner chooses the location for each spawned actor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location")
	ECombatForgeSpawnLocationMode SpawnLocationMode = ECombatForgeSpawnLocationMode::OwnerTransform;

	/** Socket used when SpawnLocationMode is OwnerSocket. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location",
		meta = (EditCondition = "SpawnLocationMode == ECombatForgeSpawnLocationMode::OwnerSocket", EditConditionHides))
	FName SpawnSocketName = NAME_None;

	/**
	 * Local transform offset applied after resolving the owner, socket or random transform. Its
	 * location and rotation are in that transform's axes: the socket's own axes in Owner Socket mode.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location")
	FTransform RelativeSpawnTransform = FTransform::Identity;

	/** Minimum horizontal distance from the owner when SpawnLocationMode is RandomAroundOwner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location", meta = (ClampMin = "0.0",
		EditCondition = "SpawnLocationMode == ECombatForgeSpawnLocationMode::RandomAroundOwner", EditConditionHides))
	float RandomMinDistance = 300.0f;

	/** Maximum horizontal distance from the owner when SpawnLocationMode is RandomAroundOwner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location", meta = (ClampMin = "0.0",
		EditCondition = "SpawnLocationMode == ECombatForgeSpawnLocationMode::RandomAroundOwner", EditConditionHides))
	float RandomMaxDistance = 600.0f;

	/** Vertical offset from the owner when SpawnLocationMode is RandomAroundOwner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Location",
		meta = (EditCondition = "SpawnLocationMode == ECombatForgeSpawnLocationMode::RandomAroundOwner", EditConditionHides))
	float RandomZOffset = 0.0f;

	TWeakObjectPtr<AActor> OwnerActor;
	TWeakObjectPtr<APawn> InstigatorPawn;
};

UCLASS(BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class COMBATFORGE_API UCombatForgeImmediateSpawner : public UCombatForgeSpawner
{
	GENERATED_BODY()

protected:
	virtual void OnStartSpawner_Implementation() override;
};

UCLASS(BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class COMBATFORGE_API UCombatForgeTimedSpawner : public UCombatForgeSpawner
{
	GENERATED_BODY()

protected:
	virtual void OnStartSpawner_Implementation() override;
	virtual void OnStopSpawner_Implementation(bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Timing", meta = (ClampMin = "0"))
	int32 MaxTotalSpawnCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Timing", meta = (ClampMin = "0"))
	int32 MaxAliveCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Timing", meta = (ClampMin = "0"))
	int32 InitialSpawnCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Timing", meta = (ClampMin = "0.01"))
	float SpawnIntervalSeconds = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner Timing", meta = (ClampMin = "1"))
	int32 SpawnBatchSize = 1;

private:
	UFUNCTION()
	void HandleSpawnTimer();

	UFUNCTION()
	void HandleSpawnedActorDestroyed(AActor* DestroyedActor);

	void ScheduleNextSpawn();
	void CleanupSpawnedActors();
	bool CanSpawnMore() const;
	int32 GetAliveSpawnCount() const;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> SpawnedActors;

	FTimerHandle SpawnTimerHandle;
	int32 TotalSpawnedCount = 0;
	bool bSpawnerActive = false;
};

DECLARE_DELEGATE_TwoParams(FCombatForgeSpawnerGroupActorSpawnedSignature, AActor*, int32);

/**
 * Runs an owner's spawner templates. Each Start runs a fresh copy of every template, so the templates are never
 * modified and copies from earlier starts keep running alongside, each with its own timing and caps.
 */
USTRUCT()
struct COMBATFORGE_API FCombatForgeSpawnerGroup
{
	GENERATED_BODY()

	/** Called for every actor a running copy spawns, with its index among everything spawned since the last ResetSpawnIndex. */
	FCombatForgeSpawnerGroupActorSpawnedSignature OnActorSpawned;

	/** Copies every template into Outer and starts the copy. */
	void Start(const TArray<TObjectPtr<UCombatForgeSpawner>>& Templates, UObject* Outer, AActor* InOwnerActor,
		APawn* InInstigatorPawn);

	/** Stops and releases every running copy. Spawned actors are left alone and the spawn index keeps counting. */
	void Stop(bool bWasCancelled);

	/** Restarts the spawn index at 0. */
	void ResetSpawnIndex();

private:
	void HandleActorSpawned(AActor* SpawnedActor);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCombatForgeSpawner>> ActiveSpawners;

	int32 SpawnCount = 0;
};
