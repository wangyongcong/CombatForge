// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeAIMover.h"
#include "CombatForgeSplineMover.generated.h"

class UNavigationSystemV1;
class USplineComponent;

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeSplineMoveParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TObjectPtr<USplineComponent> SplinePath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float MinLookAheadDistance = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float MaxLookAheadDistance = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float AcceptanceRadius = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float SpringActivationDistance = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float SmoothSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	FVector NavProjectionExtent = FVector(100.0f, 100.0f, 300.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	bool bReverseDirection = false;
};

UCLASS()
class COMBATFORGE_API UCombatForgeSplineMover : public UCombatForgeAIMover
{
	GENERATED_BODY()

public:
	void SetParams(const FCombatForgeSplineMoveParams& InParams);
	virtual bool Start(ACombatForgeAIController& InController) override;
	virtual void Tick(float DeltaTime) override;

private:
	bool UpdateGoal(float DeltaTime);
	bool RequestMoveToGoal() const;
	float InterpGoalDistance(float DesiredGoalDistance, float DeltaTime) const;
	float WrapGoalDistance(float Distance) const;

	UPROPERTY(Transient)
	FCombatForgeSplineMoveParams Params;

	UPROPERTY(Transient)
	TObjectPtr<UNavigationSystemV1> NavigationSystem;

	UPROPERTY(Transient)
	float SplineLength = 0.0f;

	UPROPERTY(Transient)
	float GoalDistance = 0.0f;
};
