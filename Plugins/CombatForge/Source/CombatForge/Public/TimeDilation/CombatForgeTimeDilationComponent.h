// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "TimeDilation/CombatForgeTimeDilationTypes.h"
#include "CombatForgeTimeDilationComponent.generated.h"

UCLASS(ClassGroup=(CombatForge), meta=(BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeTimeDilationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatForgeTimeDilationComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	int64 RequestActorTimeDilation(const FCombatForgeTimeDilationRequest& Request);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void CancelActorTimeDilation(int64 Handle);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Time Dilation")
	void ClearActorTimeDilation();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Time Dilation")
	bool IsActorTimeDilationActive() const { return bActorTimeDilationActive; }

	/** Starts a decaying render-mesh shake without moving the owning actor or its collision. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit Stop")
	void RequestVisualHitStopShake(float Amplitude, float Frequency, float Duration, int32 Priority = 0);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit Stop")
	void ClearVisualHitStopShake();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Hit Stop")
	bool IsVisualHitStopShakeActive() const { return bVisualHitStopShakeActive; }

	/** Temporarily freezes the actor, then restores the underlying time-dilation request. */
	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit Stop")
	void RequestVisualHitStopFreeze(float Duration, int32 Priority = 0);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Hit Stop")
	void ClearVisualHitStopFreeze();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Hit Stop")
	bool IsVisualHitStopFreezeActive() const { return bVisualHitStopFreezeActive; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	uint8 bActorTimeDilationActive : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	float ActiveTimeScale = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Time Dilation")
	int32 ActivePriority = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Hit Stop")
	uint8 bVisualHitStopShakeActive : 1 = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Hit Stop")
	uint8 bVisualHitStopFreezeActive : 1 = false;

private:
	void RemoveAppliedVisualShakeOffset();
	void UpdateTickEnabled();
	void RefreshTimeDilation();

	FCombatForgeTimeDilationStack Requests;
	float OriginalCustomTimeDilation = 1.0f;
	double VisualShakeStartTime = 0.0;
	double VisualShakeEndTime = 0.0;
	float VisualShakeAmplitude = 0.0f;
	float VisualShakeFrequency = 0.0f;
	int32 VisualShakePriority = 0;
	FVector AppliedVisualShakeOffset = FVector::ZeroVector;
	double VisualFreezeEndTime = 0.0;
	int32 VisualFreezePriority = 0;

	UPROPERTY(Transient)
	TObjectPtr<class USkeletalMeshComponent> VisualShakeMesh;
};
