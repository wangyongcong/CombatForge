// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeTimeDilationSubsystem.generated.h"

UCLASS()
class COMBATFORGE_API UCombatForgeTimeDilationSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void RequestGlobalTimeDilation(const FCombatForgeTimeDilationRequest& Request);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void ClearGlobalTimeDilation();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Time Dilation")
	bool IsGlobalTimeDilationActive() const { return bGlobalTimeDilationActive; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	uint8 bGlobalTimeDilationActive : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	float ActiveTimeScale = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	int32 ActivePriority = 0;

private:
	double EndRealTimeSeconds = 0.0;
	float OriginalGlobalTimeDilation = 1.0f;
};
