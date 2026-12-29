// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeAICharacter.h"
#include "CombatForgeEnemyCharacter.generated.h"

class UCombatForgeEnemyState;
class UPathFollowingComponent;
class USplineComponent;

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeEnemyCharacter : public ACombatForgeAICharacter
{
	GENERATED_BODY()

public:
	ACombatForgeEnemyCharacter(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Parry")
	void SetAttackParryWindowActive(bool bActive, bool bPerfectParry);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	inline UCombatForgeEnemyState* GetEnemyState() const
	{
		return (UCombatForgeEnemyState*)(SharedCharacterState);
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	inline AActor* GetPatrolPathActor() const
	{
		return PatrolPathActor;
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	void SetPatrolPathActor(AActor* InPatrolPathActor);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	USplineComponent* GetPatrolSplineComponent() const;

	/** Patrol route assigned to this enemy in the level. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<AActor> PatrolPathActor;
};
