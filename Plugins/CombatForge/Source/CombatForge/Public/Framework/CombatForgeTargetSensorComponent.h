// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/SphereComponent.h"
#include "Engine/HitResult.h"
#include "Templates/Function.h"
#include "CombatForgeTargetSensorComponent.generated.h"

UCLASS(ClassGroup=(CombatForge), meta=(BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeTargetSensorComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UCombatForgeTargetSensorComponent();

	virtual void OnRegister() override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Targeting")
	void EnableSensor();

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Targeting")
	void DisableSensor();

	UFUNCTION(BlueprintPure, Category = "CombatForge|Targeting")
	bool IsSensorEnabled() const { return bSensorEnabled; }

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Targeting")
	void GetValidCandidates(TArray<AActor*>& OutCandidates);

	bool IsValidCandidate(const AActor* Candidate) const;

	void ForEachValidCandidate(TFunctionRef<void(AActor&)> Callback);

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleCandidateDestroyed(AActor* DestroyedActor);

	void RefreshCandidates();
	void AddCandidate(AActor* Candidate);
	void RemoveCandidate(AActor* Candidate);
	void ClearCandidates();
	bool IsTargetableCandidate(const AActor* Candidate, const AActor* SourceActor) const;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> Candidates;

	uint8 bSensorEnabled : 1 = false;
};
