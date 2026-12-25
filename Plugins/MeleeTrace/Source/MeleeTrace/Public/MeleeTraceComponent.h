// Copyright 2023, Robert Lewicki, All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"

#include "ActiveMeleeTraceInfo.h"
#include "MeleeTraceInfo.h"

#include "MeleeTraceComponent.generated.h"

struct FOverlapResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeleeTraceStart,
	UMeleeTraceComponent*,
	ThisComponent,
	FMeleeTraceInstanceHandle,
	TraceHandle);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMeleeTraceEnd,
	UMeleeTraceComponent*,
	ThisComponent,
	int32,
	HitCount,
	FMeleeTraceInstanceHandle,
	TraceHandle);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SevenParams(FMeleeTraceHit,
	UMeleeTraceComponent*,
	ThisComponent,
	AActor*,
	HitActor,
	const FVector&,
	HitLocation,
	const FVector&,
	HitNormal,
	FName,
	HitBoneName,
	FGameplayTag,
	HitTag,
	FMeleeTraceInstanceHandle,
	TraceHandle);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MELEETRACE_API UMeleeTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeleeTraceComponent();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	// Starts trace and uses Context object to generate and later retrieve unique handle for the trace that has been
	// started. Using this has a known limitation of only one trace being active per Context object. This is fine
	// in most cases as for example each anim notify state is a unique object and it can only control one trace.
	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void StartTraceWithContext(const FMeleeTraceInfo& MeleeTraceInfo, const UObject* Context);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void EndTraceWithContext(const UObject* Context);

	// Starts trace and returns a unique handle for this given trace. To stop it, EndTrace must be called with
	// the same handle structure. Owner is responsible for storing the handle.
	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	FMeleeTraceInstanceHandle StartTrace(const FMeleeTraceInfo& MeleeTraceInfo);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void EndTrace(FMeleeTraceInstanceHandle MeleeTraceInstanceHandle);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void ForceEndAllTraces();

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	bool IsAnyTraceActive() const;

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void SetTraceChannel(ECollisionChannel NewTraceChannel);

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	ECollisionChannel GetTraceChannel() const;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	TArray<AActor*> GetActorsHitByTraceWithContext(const UObject* Context) const;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	TArray<AActor*> GetActorsHitByTrace(const FMeleeTraceInstanceHandle& Handle) const;

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void ResetHitActorsForTrace(const FMeleeTraceInstanceHandle& TraceHandle);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	static void InvalidateMeleeTraceHandle(UPARAM(Ref) FMeleeTraceInstanceHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static bool IsMeleeTraceHandleValid(const FMeleeTraceInstanceHandle& Handle);

	static void GetTraceSamples(const UMeshComponent* MeshComponent,
		int32 TraceDensity,
		const FName& StartSocketName,
		const FName& EndSocketName,
		TArray<FVector>& OutSamples);

	/** Endpoint form, for callers that have already resolved the socket transforms. */
	static void GetTraceSamples(const FVector& StartLocation,
		const FVector& EndLocation,
		int32 TraceDensity,
		TArray<FVector>& OutSamples);

	/** Returns data for a currently active trace. The returned pointer must not be retained. */
	const FActiveMeleeTraceInfo* FindActiveMeleeTrace(const FMeleeTraceInstanceHandle& Handle) const;

	const TArray<FActiveMeleeTraceInfo>& GetActiveMeleeTraces() const { return ActiveMeleeTraces; }

	UPROPERTY(BlueprintAssignable)
	FMeleeTraceStart OnTraceStart;

	UPROPERTY(BlueprintAssignable)
	FMeleeTraceEnd OnTraceEnd;

	UPROPERTY(BlueprintAssignable)
	FMeleeTraceHit OnTraceHit;
protected:
	void InternalStartTrace(const FMeleeTraceInfo& MeleeTraceInfo, uint32 TraceHash, const UObject* Context);
	void InternalEndTrace(uint32 TraceHash);
	TArray<AActor*> InternalGetActorsHitByTrace(uint32 TraceHash) const;
	/**
	 * Returns the longest-running trace started by Context, skipping any already flagged for removal.
	 * One context can own several traces at once when a montage replays while the previous instance
	 * is still blending out, because the anim notify state object is shared between both.
	 */
	const FActiveMeleeTraceInfo* FindOldestTraceForContext(const UObject* Context) const;
	void TickSweptTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace, const FCollisionQueryParams& CollisionQueryParams);
	void TickDirectionalTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace, const FCollisionQueryParams& CollisionQueryParams);
	void TickOverlapTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace, const FCollisionQueryParams& CollisionQueryParams);
	void ProcessHitResults(FActiveMeleeTraceInfo& ActiveMeleeTrace, TArray<FHitResult>& HitResults);
	void ProcessOverlapResults(FActiveMeleeTraceInfo& ActiveMeleeTrace,
		const TArray<FOverlapResult>& OverlapResults,
		const FVector& QueryLocation);
	bool ShouldEmitHit(FActiveMeleeTraceInfo& ActiveMeleeTrace, AActor* HitActor) const;
	bool ShouldTickTrace(const FActiveMeleeTraceInfo& ActiveMeleeTrace, double CurrentTime) const;
	bool HasReachedHitCap(const FActiveMeleeTraceInfo& ActiveMeleeTrace) const;
	FQuat GetDirectionalTraceRotation(const FActiveMeleeTraceInfo& ActiveMeleeTrace, const FVector& Direction) const;
	FVector GetShapeCenterLocation(const FActiveMeleeTraceInfo& ActiveMeleeTrace,
		const FVector& StartSocketLocation,
		const FQuat& TraceRotation,
		bool bPlaceStartSocketOnShapeEdge) const;
	static bool RequiresEndSocket(const FMeleeTraceInfo& MeleeTraceInfo);

	/**
	 * Returns the first mesh on the owner or its attached actors carrying the required sockets.
	 * Socket names are expected to be unique across a character's traceable meshes, so search
	 * order is not significant.
	 */
	UMeshComponent* FindSourceMeshComponent(const FMeleeTraceInfo& MeleeTraceInfo, bool bRequiresEndSocket);

	/** Removes traces flagged with bPendingEnd and broadcasts OnTraceEnd for each. Only valid outside the trace loop. */
	void ProcessPendingEnds();
	/** Flags a trace to be removed once the trace loop finishes. Does nothing when no matching trace is active. */
	void MarkTraceForPendingEnd(uint32 TraceHash);
	void UpdateTickEnabled();

	TArray<FActiveMeleeTraceInfo> ActiveMeleeTraces;

	/**
	 * True while traces are being swept and hits broadcast. ActiveMeleeTraces must not be added to or removed from
	 * during this window: the loop holds a reference into it, and the scratch arrays below are in use.
	 */
	bool bIsTickingTraces = false;

	/** Source of FActiveMeleeTraceInfo::StartOrder. */
	uint32 NextStartOrder = 0;

	/**
	 * Reused query scratch, kept across frames so the steady state performs no heap allocation.
	 * Safe to share only because bIsTickingTraces prevents a re-entrant sweep on this component.
	 */
	TArray<FHitResult> ScratchHitResults;
	TArray<FOverlapResult> ScratchOverlapResults;
	TArray<FVector> ScratchSamples;
	/** Owner plus attached actors, rebuilt per trace start. GetAttachedActors requires a default allocator. */
	TArray<AActor*> ScratchActorsToCheck;
	/** Sort keys for overlap results, as (squared distance from query location, index into ScratchOverlapResults). */
	TArray<TPair<double, int32>> ScratchOverlapKeys;

	UPROPERTY(EditDefaultsOnly, Category = "Melee Trace")
	TEnumAsByte<ECollisionChannel> TraceChannel;
};
