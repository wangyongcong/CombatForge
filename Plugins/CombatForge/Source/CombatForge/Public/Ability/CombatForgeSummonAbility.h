// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGameplayAbility.h"
#include "Common/CombatForgeSpawner.h"
#include "GameplayTagContainer.h"
#include "CombatForgeSummonAbility.generated.h"

class AActor;
class ACombatForgeCharacter;
class UAbilityTask_WaitGameplayEvent;
class UAnimInstance;
class UAnimMontage;
class UCombatForgeSpawner;

UENUM(BlueprintType)
enum class ECombatForgeSummonEndAction : uint8
{
	None UMETA(DisplayName = "None"),
	Destroy UMETA(DisplayName = "Destroy"),
	SendStateTreeEvent UMETA(DisplayName = "Send StateTree Event")
};

/** Plays a summon montage and owns the lifetime of actors spawned at the summon point. */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeSummonAbility : public UCombatForgeGameplayAbility
{
	GENERATED_BODY()

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
		const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Optional montage played before summoning. Add a Gameplay Event notify with SummonGameplayEventTag to summon mid-montage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon Animation")
	TObjectPtr<UAnimMontage> SummonMontage;

	/** Seconds the spawned summons stay managed by this ability before EndAction is applied. Zero uses the montage's natural end. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (ClampMin = "0.0"))
	float HoldTime = 0.0f;

	/** Optional montage section to jump to after HoldTime expires. If unset, the montage is stopped immediately. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon Animation",
		meta = (EditCondition = "HoldTime > 0.0"))
	FName EndMontageSectionName = NAME_None;

	/** Gameplay event emitted from the montage notify to spawn summons. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	FGameplayTag SummonGameplayEventTag;

	/** If true, every summon gameplay event starts the spawners again, so one montage can summon several times. If false, only the first event summons. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	bool bSummonOnEveryEvent = false;

	/** If true, the ability ends when the summon montage ends. Disable this when summons should stay managed by the active ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	bool bEndAbilityAfterSummonMontage = true;

	/** What happens to spawned actors when this ability ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon")
	ECombatForgeSummonEndAction EndAction = ECombatForgeSummonEndAction::Destroy;

	/** Event sent to each summoned actor's StateTree when EndAction is SendStateTreeEvent. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summon", meta = (EditCondition = "EndAction == ECombatForgeSummonEndAction::SendStateTreeEvent", EditConditionHides))
	FGameplayTag EndStateTreeEventTag;

	/** Runtime spawners started at the summon point. Use these for timed, capped, weighted, or area-based spawning. */
	UPROPERTY(EditDefaultsOnly, Instanced, BlueprintReadOnly, Category = "Summon")
	TArray<TObjectPtr<UCombatForgeSpawner>> Spawners;

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Summon")
	void OnSummonActor(AActor* SummonedActor);
	virtual void OnSummonActor_Implementation(AActor* SummonedActor);

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Summon")
	void OnSummonFinished();
	virtual void OnSummonFinished_Implementation();

	/** Ends the active summon ability from Blueprint or summoned actor callbacks. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	void EndSummonAbility(bool bWasCancelled);

private:
	void RegisterSpawnedSummon(AActor* SummonedActor, int32 SummonIndex);

	UFUNCTION()
	void HandleSummonGameplayEvent(FGameplayEventData Payload);

	void HandleSummonMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void HandleHoldTimeElapsed();
	void SummonActors();
	void BeginSummonHold();
	void CompleteSummonHold();
	void FinishSummonMontage();
	void CleanupSummon(ACombatForgeCharacter* Character, bool bWasCancelled);
	void ApplySummonEndAction();
	void ClearSummonMontageDelegate();

	UPROPERTY(Transient)
	TObjectPtr<UAbilityTask_WaitGameplayEvent> SummonEventTask;

	UPROPERTY(Transient)
	TObjectPtr<UAnimInstance> SummonAnimInstance;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveSummonMontage;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> SpawnedSummons;

	UPROPERTY(Transient)
	FCombatForgeSpawnerGroup SpawnerGroup;

	FTimerHandle HoldTimerHandle;
	bool bSummonPointReached = false;
	bool bFinishingSummon = false;
	bool bHoldActive = false;
	bool bHoldCompleted = false;
	bool bEndActionApplied = false;
	bool bEndingMontageAfterHold = false;
};
