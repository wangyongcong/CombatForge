// Copyright 2023, Robert Lewicki, All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MeleeTraceInfo.generated.h"

class UMeleeTraceShape;

UENUM(BlueprintType)
enum class EMeleeTraceQueryType : uint8
{
	SocketMotionSweep,
	DirectionalSweep,
	StationaryOverlap
};

UENUM(BlueprintType)
enum class EMeleeTraceTiming : uint8
{
	WhileActive,
	Once
};

UENUM(BlueprintType)
enum class EMeleeTraceHitPolicy : uint8
{
	OncePerActivation,
	FixedInterval
};

USTRUCT(BlueprintType)
struct MELEETRACE_API FMeleeTraceInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	EMeleeTraceQueryType QueryType = EMeleeTraceQueryType::SocketMotionSweep;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	EMeleeTraceTiming Timing = EMeleeTraceTiming::WhileActive;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	FName StartSocketName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	FName EndSocketName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Instanced, Category = "General")
	TObjectPtr<UMeleeTraceShape> TraceShape;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	int32 TraceDensity = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.0"))
	float TraceRange = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.0", EditCondition = "Timing == EMeleeTraceTiming::WhileActive"))
	float TickInterval = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Emission")
	EMeleeTraceHitPolicy HitPolicy = EMeleeTraceHitPolicy::OncePerActivation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Emission", meta = (ClampMin = "0.0", EditCondition = "HitPolicy == EMeleeTraceHitPolicy::FixedInterval"))
	float HitInterval = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Emission", meta = (ClampMin = "0"))
	int32 MaxHitCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Emission", meta = (ClampMin = "0"))
	int32 MaxHitCountPerDetection = 0;

	/** Scales the health damage associated with this trace. Consumers opt in to applying this value. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Modifiers", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	/** Scales the posture damage associated with this trace. Consumers opt in to applying this value. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Modifiers", meta = (ClampMin = "0.0"))
	float PostureDamageMultiplier = 1.0f;

	// Temporarily disabled until per-trace knockback scaling is needed.
	// UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Hit Modifiers", meta = (ClampMin = "0.0"))
	// float KnockbackMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "General")
	FGameplayTag HitTag; 
};
