// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Ability/CombatForgeLibrary.h"
#include "Framework/CombatForgeSummonedEntityInterface.h"
#include "GameFramework/Actor.h"
#include "CombatForgeSummonedActor.generated.h"

class ACombatForgeCharacter;
class UAbilitySystemComponent;

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeSummonedActor : public AActor, public ICombatForgeSummonedEntityInterface
{
	GENERATED_BODY()

public:
	ACombatForgeSummonedActor(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	ACombatForgeCharacter* GetMasterCharacter() const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	UAbilitySystemComponent* GetMasterAbilitySystemComponent() const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	bool IsMasterValid() const;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	bool LineTraceAndProcessHit(FVector Start, FVector End, TEnumAsByte<ECollisionChannel> TraceChannel,
		const FCombatForgeHitSpec& HitSpec, FHitResult& OutHit, FCombatForgeHitProcessResult& OutResult);

	UFUNCTION(BlueprintCallable, Category = "CombatForge|Summon")
	bool SphereTraceAndProcessHit(FVector Start, FVector End, float Radius,
		TEnumAsByte<ECollisionChannel> TraceChannel, const FCombatForgeHitSpec& HitSpec,
		FHitResult& OutHit, FCombatForgeHitProcessResult& OutResult);

	virtual void OnSummoned_Implementation(AActor* Summoner, AActor* Target, int32 SummonIndex) override;
	virtual void OnSummonEnded_Implementation() override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Summon")
	void OnMasterResolved(ACombatForgeCharacter* ResolvedMasterCharacter);
	virtual void OnMasterResolved_Implementation(ACombatForgeCharacter* ResolvedMasterCharacter);

	UFUNCTION(BlueprintNativeEvent, Category = "CombatForge|Summon")
	void OnMasterInvalid();
	virtual void OnMasterInvalid_Implementation();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon")
	bool bIgnoreSelfInTrace = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon")
	bool bIgnoreMasterInTrace = true;

	/** Draws traces made through this summoned actor's trace helper methods. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Debug")
	bool bDrawDebugTraces = false;

	/** Seconds debug traces remain visible when bDrawDebugTraces is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Debug", meta = (ClampMin = "0.0"))
	float DebugTraceDuration = 1.0f;

	/** Color used for the trace path before a blocking hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Debug")
	FColor DebugTraceColor = FColor::Green;

	/** Color used for the trace segment after a blocking hit and the hit marker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Debug")
	FColor DebugTraceHitColor = FColor::Red;

	/** Line thickness for debug trace rendering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Summon Debug", meta = (ClampMin = "0.0"))
	float DebugTraceThickness = 2.0f;

	/**
	 * Shakes and freeze added to every hit this actor processes.
	 * The owner is the hit source actor; the target is the struck actor.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Reaction")
	FCombatForgeImpactVisuals ImpactVisuals;

private:
	FCombatForgeHitSpec BuildHitSpec(const FCombatForgeHitSpec& HitSpec) const;
	void ResolveMaster(AActor* ExplicitSummoner = nullptr);
	AActor* GetHitSourceActor() const;
	void DrawLineTraceDebug(const FVector& Start, const FVector& End, const FHitResult& HitResult, bool bHit) const;
	void DrawSphereTraceDebug(const FVector& Start, const FVector& End, float Radius,
		const FHitResult& HitResult, bool bHit) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<ACombatForgeCharacter> MasterCharacter;
};
