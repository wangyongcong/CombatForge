// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Common/CombatForgeTypes.h"
#include "Framework/CombatForgeSplineMover.h"
#include "CombatForgeAIController.generated.h"

class UCombatForgeAIMover;
class UStateTreeAIComponent;

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeAIController : public AAIController
{
	GENERATED_BODY()

public:
	ACombatForgeAIController(const FObjectInitializer& ObjectInitializer);
	virtual void Tick(float DeltaTime) override;

	inline UStateTreeAIComponent* GetStateTreeComponent() const
	{
		return StateTree;
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	AActor* GetMovementGoalActor() const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	bool StartSplineMove(const FCombatForgeSplineMoveParams& Params);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|AI")
	void StopActiveMover(bool bStopMovement);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Team")
	ECombatForgeTeamId GetCombatTeamId() const;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void CreateMovementGoalActor();
	void DestroyMovementGoalActor();
	bool SetActiveMover(UCombatForgeAIMover* NewMover);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	TObjectPtr<UStateTreeAIComponent> StateTree;

	UPROPERTY(Transient)
	TObjectPtr<AActor> MovementGoalActor;

	UPROPERTY(Transient)
	TObjectPtr<UCombatForgeAIMover> ActiveMover;

	UPROPERTY(Transient)
	TObjectPtr<UCombatForgeSplineMover> SplineMover;
};
