// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeAIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "CombatForgeEnemyController.generated.h"

class ACombatForgeEnemyCharacter;
class ACombatForgeCharacter;
class UCombatForgeEnemyState;

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeEnemyController : public ACombatForgeAIController
{
	GENERATED_BODY()

public:
	ACombatForgeEnemyController(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UFUNCTION()
	void OnTargetPerceptionForgotten(AActor* Actor);

	void BindPerceptionComponent();
	void UnbindPerceptionComponent();
	void SetCombatTarget(ACombatForgeCharacter* NewTarget);
	void UnbindCombatTargetDeath();
	void OnCombatTargetDeath(ACombatForgeCharacter* DeadTarget);
	void RefreshTargetFromPerception();
	void UpdateTargetFromPerception(AActor* Actor, const FAIStimulus& Stimulus);
	bool IsValidTarget(const AActor* Candidate) const;
	float CalculateTargetScore(const ACombatForgeCharacter& Candidate) const;
	bool ShouldUpdateTarget(const ACombatForgeCharacter& Candidate, const ACombatForgeCharacter* CurrentTarget) const;
	void OnPathFollowingPostProcessMove(UPathFollowingComponent* Component, FVector& MoveInput);

	UPROPERTY(Transient)
	TObjectPtr<ACombatForgeEnemyCharacter> EnemyCharacter;

	TWeakObjectPtr<ACombatForgeCharacter> ObservedTarget;
	FDelegateHandle TargetDeathDelegateHandle;
};
