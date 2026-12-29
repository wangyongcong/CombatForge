// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "GameplayTagContainer.h"
#include "IChooserParameterRandomize.h"
#include "CombatForgeEnemyState.generated.h"

UENUM(BlueprintType)
enum class EDistanceBand : uint8
{
	PointBlank,
	Close,
	Mid,
	Far,
	OutOfRange
};

UENUM(BlueprintType)
enum class EHeightBand : uint8
{
	Ground,
	MidAir,
	HighAir
};

UENUM(BlueprintType)
enum class ETargetMovementTrend : uint8
{
	Holding,
	Approaching,
	Retreating,
	Runaway
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeAbilitySelectionContext
{
	GENERATED_BODY()

	/** Number of successful ability uses retained for recent-use weighting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Ability Selection", meta = (ClampMin = "1"))
	int32 RecentUseWindowSize = 4;

	/** Multiplier applied once per matching entry in the recent-use window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Ability Selection", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float RecentUsePenaltyFactor = 0.65f;

	/** Ability asset tags recorded from this actor's most recent successful activations. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "AI Ability Selection")
	TArray<FGameplayTag> RecentAbilityTags;

	int32 GetRecentUseCount(FGameplayTag AbilityTag) const;
	float GetEffectiveWeight(float BaseWeight, FGameplayTag AbilityTag) const;
	void RecordAbilityUse(FGameplayTag AbilityTag);
};

UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class COMBATFORGE_API UCombatForgeEnemyState : public UCombatForgeCharacterState
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI", meta = (ClampMin = "0.0"))
	float MoveInputScale = 1.0f;

	/** Latest target distance copied from target evaluation for AI movement, ability selection, and debugging. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target", meta = (ClampMin = "0.0"))
	float TargetDistance = 0.0f;

	/** Latest target distance band copied from target evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	EDistanceBand TargetDistanceBand = EDistanceBand::OutOfRange;

	/** Latest non-negative vertical distance to the target copied from target evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target", meta = (ClampMin = "0.0"))
	float TargetVerticalDistance = 0.0f;

	/** Latest enemy-relative target height band copied from target evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	EHeightBand TargetHeightBand = EHeightBand::Ground;

	/** Latest normalized horizontal direction to target copied from target evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	FVector TargetDirection = FVector::ZeroVector;

	/** Latest target direction sector relative to the enemy. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	ECombatForgeDirection TargetRelativeDirection = ECombatForgeDirection::Front;

	/** Target line-of-sight fact for Chooser tables. This defaults true until trace-backed evaluation is added. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	uint8 bHasLineOfSightToTarget : 1 = true;

	/** Enemy-local observation of the target's recent movement trend for Chooser filtering. */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	ETargetMovementTrend TargetMovementTrend = ETargetMovementTrend::Holding;

	/** Per-actor ability selection settings and recent-use history shared by all ability selection tasks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Ability Selection")
	FCombatForgeAbilitySelectionContext AbilitySelectionContext;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Transient, Category = "AI Target")
	FChooserRandomizationContext AbilityRandomizationContext;

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	inline AActor* GetTarget() const
	{
		return LockedOnTarget;
	}

	UFUNCTION(BlueprintCallable, Category = "CombatForge|State")
	inline void SetTarget(AActor* InTarget)
	{
		LockedOnTarget = InTarget;
	}

#if WITH_EDITORONLY_DATA
	virtual void PushDebugString(const FString& DebugString) override
	{
		if (DebugStringFrame != GFrameCounter)
		{
			DebugStringFrame = GFrameCounter;
			DebugStrings.Reset();
		}
		DebugStrings.Add(DebugString);
	}

	void ConsumeDebugStrings(TArray<FString>& OutDebugStrings)
	{
		OutDebugStrings = MoveTemp(DebugStrings);
		DebugStrings.Reset();
	}

private:
	uint64 DebugStringFrame = 0;

	UPROPERTY(Transient)
	TArray<FString> DebugStrings;
#endif
};
