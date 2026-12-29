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
	int64 RequestGlobalTimeDilation(const FCombatForgeTimeDilationRequest& Request);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void CancelGlobalTimeDilation(int64 Handle);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void ClearGlobalTimeDilation();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Time Dilation")
	bool IsGlobalTimeDilationActive() const { return bGlobalTimeDilationActive; }

	FSimpleMulticastDelegate OnGlobalScaleChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	uint8 bGlobalTimeDilationActive : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	float ActiveTimeScale = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	int32 ActivePriority = 0;

private:
	void RefreshTimeDilation();

	FCombatForgeTimeDilationStack Requests;
	float OriginalGlobalTimeDilation = 1.0f;
};
