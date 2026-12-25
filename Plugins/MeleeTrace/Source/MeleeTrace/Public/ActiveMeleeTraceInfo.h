// Copyright 2023, Robert Lewicki, All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionShape.h"
#include "GameplayTagContainer.h"
#include "MeleeTraceCommon.h"
#include "MeleeTraceInfo.h"

#include "ActiveMeleeTraceInfo.generated.h"

class AActor;
class UMeshComponent;

USTRUCT(BlueprintType)
struct MELEETRACE_API FMeleeTraceInstanceHandle
{
	GENERATED_BODY()

	FMeleeTraceInstanceHandle() = default;
	FMeleeTraceInstanceHandle(uint32 InTraceHash) : TraceHash(InTraceHash) {};
	
	UPROPERTY()
	uint32 TraceHash = MeleeTrace::INVALID_HASH;

	bool operator==(const FMeleeTraceInstanceHandle& Other) const { return TraceHash == Other.TraceHash; }
};

USTRUCT()
struct MELEETRACE_API FActiveMeleeTraceInfo
{
	GENERATED_BODY()

	FMeleeTraceInstanceHandle TraceHandle;
	int32 TraceDensity = 1;
	float TraceRange = 0.0f;
	float HitInterval = 0.25f;
	int32 MaxHitCount = 0;
	int32 MaxHitCountPerDetection = 0;
	float DamageMultiplier = 1.0f;
	float PostureDamageMultiplier = 1.0f;
	// Temporarily disabled until per-trace knockback scaling is needed.
	// float KnockbackMultiplier = 1.0f;
	int32 EmittedHitCount = 0;
	/** Set when the trace is ended while the component is mid-tick. Removal happens once ticking finishes. */
	bool bPendingEnd = false;
	/** Resolved once at trace start; socket existence cannot change while the trace is live. */
	bool bHasEndSocket = false;
	float TickInterval = 0.0f;
	double LastTickTime = -1.0;
	EMeleeTraceQueryType QueryType = EMeleeTraceQueryType::SocketMotionSweep;
	EMeleeTraceTiming Timing = EMeleeTraceTiming::WhileActive;
	EMeleeTraceHitPolicy HitPolicy = EMeleeTraceHitPolicy::OncePerActivation;
	FQuat RotationOffset;
	/** StationaryOverlap only; applied in the shape's final local space. */
	FVector LocationOffset = FVector::ZeroVector;
	FCollisionShape TraceCollisionShape;
	TWeakObjectPtr<UMeshComponent> SourceMeshComponent;
	/** Object that started this trace through the context API. Null for handle-based traces. */
	TWeakObjectPtr<const UObject> Context;
	/** Monotonic start order, used to pair starts and ends FIFO when one context has several traces. */
	uint32 StartOrder = 0;
	/**
	 * Actors already hit by this trace, with the time of their most recent hit.
	 * Membership serves OncePerActivation; the value serves FixedInterval.
	 */
	TMap<TWeakObjectPtr<AActor>, double> HitActorTimes;
	/** Populated only for SocketMotionSweep; no other query type reads it. */
	TArray<FVector> PreviousFrameSampleLocations;
	FName StartSocketName;
	FName EndSocketName;
	FGameplayTag HitTag;
};
