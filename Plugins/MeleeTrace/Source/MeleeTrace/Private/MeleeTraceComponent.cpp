// Copyright 2023, Robert Lewicki, All rights reserved.

#include "MeleeTraceComponent.h"

#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

#include "MeleeTraceCommon.h"
#include "MeleeTraceSettings.h"
#include "MeleeTraceShape.h"

#ifdef ENABLE_DRAW_DEBUG
#include "DrawDebugHelpers.h"
#include "MeleeTraceDebug.h"

static TAutoConsoleVariable<bool> CVarMeleeTraceShouldDrawDebug(TEXT("MeleeTrace.ShouldDrawDebug"),
	false,
	TEXT("When set to true or 1 will draw debug drawings of melee traces. Set to false or 0 to disable."));
static TAutoConsoleVariable<float> CVarMeleeTraceDrawDebugDuration(TEXT("MeleeTrace.DrawDebugDuration"),
	1.0f,
	TEXT("Defines how long debug drawings will be visible in the viewport."));

static void DrawDebugOverlapTrace(const UWorld* World,
	const FCollisionShape& CollisionShape,
	const FTransform& Transform,
	const TArray<FOverlapResult>& OverlapResults,
	float DrawTime)
{
	if (World == nullptr)
	{
		return;
	}

	const UMeleeTraceSettings* Settings = GetDefault<UMeleeTraceSettings>();
	check(Settings);
	const bool bPersistent = false;
	const FColor ShapeColor = OverlapResults.IsEmpty()
		? Settings->TraceColor.ToFColor(true)
		: Settings->TraceHitColor.ToFColor(true);

	if (CollisionShape.IsSphere())
	{
		DrawDebugSphere(World,
			Transform.GetLocation(),
			CollisionShape.GetSphereRadius(),
			16,
			ShapeColor,
			bPersistent,
			DrawTime);
	}
	else if (CollisionShape.IsCapsule())
	{
		DrawDebugCapsule(World,
			Transform.GetLocation(),
			CollisionShape.GetCapsuleHalfHeight(),
			CollisionShape.GetCapsuleRadius(),
			Transform.GetRotation(),
			ShapeColor,
			bPersistent,
			DrawTime);
	}
	else if (CollisionShape.IsBox())
	{
		DrawDebugBox(World,
			Transform.GetLocation(),
			CollisionShape.GetExtent(),
			Transform.GetRotation(),
			ShapeColor,
			bPersistent,
			DrawTime);
	}

	for (const FOverlapResult& OverlapResult : OverlapResults)
	{
		if (const UPrimitiveComponent* HitComponent = OverlapResult.GetComponent())
		{
			DrawDebugPoint(World,
				HitComponent->GetComponentLocation(),
				16.0f,
				Settings->TraceHitColor.ToFColor(true),
				bPersistent,
				DrawTime);
		}
	}
}
#endif

UMeleeTraceComponent::UMeleeTraceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	TraceChannel = GetDefault<UMeleeTraceSettings>()->MeleeTraceCollisionChannel;
}

void UMeleeTraceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Traces live at teardown would otherwise never broadcast OnTraceEnd.
	ForceEndAllTraces();

	Super::EndPlay(EndPlayReason);
}

void UMeleeTraceComponent::TickComponent(float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TRACE_CPUPROFILER_EVENT_SCOPE(UMeleeTraceComponent::TickComponent);

	FCollisionQueryParams CollisionQueryParams;
	CollisionQueryParams.AddIgnoredActor(GetOwner());
	const double CurrentTime = GetWorld() != nullptr ? GetWorld()->GetTimeSeconds() : 0.0;

	// Hits are broadcast from inside this loop, so listeners must not be able to add to or remove from
	// ActiveMeleeTraces while it runs. StartTrace is rejected and EndTrace is deferred for the duration.
	bIsTickingTraces = true;
	for (FActiveMeleeTraceInfo& ActiveMeleeTrace : ActiveMeleeTraces)
	{
		if (ActiveMeleeTrace.bPendingEnd)
		{
			continue;
		}

		if (HasReachedHitCap(ActiveMeleeTrace))
		{
			continue;
		}

		if (!ShouldTickTrace(ActiveMeleeTrace, CurrentTime))
		{
			continue;
		}

		ActiveMeleeTrace.LastTickTime = CurrentTime;
		switch (ActiveMeleeTrace.QueryType)
		{
		case EMeleeTraceQueryType::SocketMotionSweep:
			TickSweptTrace(ActiveMeleeTrace, CollisionQueryParams);
			break;

		case EMeleeTraceQueryType::DirectionalSweep:
			TickDirectionalTrace(ActiveMeleeTrace, CollisionQueryParams);
			break;

		case EMeleeTraceQueryType::StationaryOverlap:
			TickOverlapTrace(ActiveMeleeTrace, CollisionQueryParams);
			break;

		default:
			break;
		}
	}
	bIsTickingTraces = false;

	ProcessPendingEnds();
}

void UMeleeTraceComponent::TickSweptTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const FCollisionQueryParams& CollisionQueryParams)
{
	if (!ActiveMeleeTrace.SourceMeshComponent.IsValid())
	{
		return;
	}

#ifdef ENABLE_DRAW_DEBUG
	const bool bShouldDrawDebug = CVarMeleeTraceShouldDrawDebug.GetValueOnGameThread();
	const float DrawDebugDuration = CVarMeleeTraceDrawDebugDuration.GetValueOnGameThread();
#endif
	TArray<FHitResult>& HitResults = ScratchHitResults;
	TArray<FVector>& NewSamples = ScratchSamples;
	// One resolve for the start socket: GetSocketRotation would re-resolve it and round-trip the
	// rotation through FRotator, which costs trig in both directions for no gain.
	const FTransform StartSocketTransform = ActiveMeleeTrace.SourceMeshComponent->GetSocketTransform(
		ActiveMeleeTrace.StartSocketName, RTS_World);
	const FVector EndSocketLocation = ActiveMeleeTrace.SourceMeshComponent->GetSocketLocation(
		ActiveMeleeTrace.EndSocketName);
	GetTraceSamples(StartSocketTransform.GetLocation(),
		EndSocketLocation,
		ActiveMeleeTrace.TraceDensity,
		NewSamples);
	const FQuat OffsetRotation = ActiveMeleeTrace.RotationOffset * StartSocketTransform.GetRotation();
	for (int32 Index = 0; Index < NewSamples.Num(); Index++)
	{
		HitResults.Reset();
		FVector PreviousSampleLocation = ActiveMeleeTrace.PreviousFrameSampleLocations[Index];
		if (PreviousSampleLocation.Equals(NewSamples[Index]))
		{
			PreviousSampleLocation += FVector::UpVector * UE_KINDA_SMALL_NUMBER;
		}
		const bool bBlockingHit = GetWorld()->SweepMultiByChannel(HitResults,
			PreviousSampleLocation,
			NewSamples[Index],
			OffsetRotation,
			TraceChannel,
			ActiveMeleeTrace.TraceCollisionShape,
			CollisionQueryParams);
#ifdef ENABLE_DRAW_DEBUG
		if (bShouldDrawDebug)
		{
			MeleeTrace::DrawDebugTrace(this,
				ActiveMeleeTrace.TraceCollisionShape,
				FTransform(OffsetRotation, ActiveMeleeTrace.PreviousFrameSampleLocations[Index]),
				FTransform(OffsetRotation, NewSamples[Index]),
				EDrawDebugTrace::Type::ForDuration,
				bBlockingHit,
				HitResults,
				DrawDebugDuration);
		}
#endif
		ProcessHitResults(ActiveMeleeTrace, HitResults);
		if (HasReachedHitCap(ActiveMeleeTrace))
		{
			break;
		}
	}

	// Swap rather than move-assign: both arrays keep their allocations, so the next frame reuses them.
	Swap(ActiveMeleeTrace.PreviousFrameSampleLocations, NewSamples);
}

void UMeleeTraceComponent::TickDirectionalTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const FCollisionQueryParams& CollisionQueryParams)
{
	if (!ActiveMeleeTrace.SourceMeshComponent.IsValid())
	{
		return;
	}

	const FVector StartLocation = ActiveMeleeTrace.SourceMeshComponent->GetSocketLocation(ActiveMeleeTrace.StartSocketName);
	const FVector EndSocketLocation = ActiveMeleeTrace.SourceMeshComponent->GetSocketLocation(ActiveMeleeTrace.EndSocketName);
	const FVector SocketDelta = EndSocketLocation - StartLocation;
	if (SocketDelta.IsNearlyZero())
	{
		return;
	}

	const float TraceLength = ActiveMeleeTrace.TraceRange > 0.0f ? ActiveMeleeTrace.TraceRange : SocketDelta.Size();
	const FVector Direction = SocketDelta.GetSafeNormal();
	const FQuat TraceRotation = GetDirectionalTraceRotation(ActiveMeleeTrace, Direction);
	const FVector ShapeStartLocation = GetShapeCenterLocation(ActiveMeleeTrace, StartLocation, TraceRotation, true);
	const FVector ShapeEndLocation = ShapeStartLocation + Direction * TraceLength;

#ifdef ENABLE_DRAW_DEBUG
	const bool bShouldDrawDebug = CVarMeleeTraceShouldDrawDebug.GetValueOnGameThread();
#endif
	TArray<FHitResult>& HitResults = ScratchHitResults;
	HitResults.Reset();
	const bool bBlockingHit = ActiveMeleeTrace.TraceCollisionShape.IsLine()
		? GetWorld()->LineTraceMultiByChannel(HitResults,
			StartLocation,
			ShapeEndLocation,
			TraceChannel,
			CollisionQueryParams)
		: GetWorld()->SweepMultiByChannel(HitResults,
			ShapeStartLocation,
			ShapeEndLocation,
			TraceRotation,
			TraceChannel,
			ActiveMeleeTrace.TraceCollisionShape,
			CollisionQueryParams);

#ifdef ENABLE_DRAW_DEBUG
	if (bShouldDrawDebug)
	{
		MeleeTrace::DrawDebugTrace(this,
			ActiveMeleeTrace.TraceCollisionShape,
			FTransform(TraceRotation, ActiveMeleeTrace.TraceCollisionShape.IsLine() ? StartLocation : ShapeStartLocation),
			FTransform(TraceRotation, ShapeEndLocation),
			EDrawDebugTrace::Type::ForDuration,
			bBlockingHit,
			HitResults,
			ActiveMeleeTrace.TickInterval);
	}
#endif

	ProcessHitResults(ActiveMeleeTrace, HitResults);
}

void UMeleeTraceComponent::TickOverlapTrace(FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const FCollisionQueryParams& CollisionQueryParams)
{
	if (!ActiveMeleeTrace.SourceMeshComponent.IsValid() || ActiveMeleeTrace.TraceCollisionShape.IsLine())
	{
		return;
	}

	const FTransform StartSocketTransform = ActiveMeleeTrace.SourceMeshComponent->GetSocketTransform(
		ActiveMeleeTrace.StartSocketName, RTS_World);
	const FVector StartLocation = StartSocketTransform.GetLocation();
	const FVector SocketDelta = ActiveMeleeTrace.bHasEndSocket
		? ActiveMeleeTrace.SourceMeshComponent->GetSocketLocation(ActiveMeleeTrace.EndSocketName) - StartLocation
		: FVector::ZeroVector;
	const bool bUseDirectionalPlacement = !SocketDelta.IsNearlyZero();
	const FQuat TraceRotation = !bUseDirectionalPlacement
		? StartSocketTransform.GetRotation() * ActiveMeleeTrace.RotationOffset
		: GetDirectionalTraceRotation(ActiveMeleeTrace, SocketDelta.GetSafeNormal());
	const FVector ShapeLocation = GetShapeCenterLocation(ActiveMeleeTrace, StartLocation, TraceRotation, bUseDirectionalPlacement)
		+ TraceRotation.RotateVector(ActiveMeleeTrace.LocationOffset);

	TArray<FOverlapResult>& OverlapResults = ScratchOverlapResults;
	OverlapResults.Reset();
	GetWorld()->OverlapMultiByChannel(OverlapResults,
		ShapeLocation,
		TraceRotation,
		TraceChannel,
		ActiveMeleeTrace.TraceCollisionShape,
		CollisionQueryParams);

#ifdef ENABLE_DRAW_DEBUG
	if (CVarMeleeTraceShouldDrawDebug.GetValueOnGameThread())
	{
		DrawDebugOverlapTrace(GetWorld(),
			ActiveMeleeTrace.TraceCollisionShape,
			FTransform(TraceRotation, ShapeLocation),
			OverlapResults,
			ActiveMeleeTrace.TickInterval);
	}
#endif

	ProcessOverlapResults(ActiveMeleeTrace, OverlapResults, ShapeLocation);
}

void UMeleeTraceComponent::ProcessHitResults(FActiveMeleeTraceInfo& ActiveMeleeTrace,
	TArray<FHitResult>& HitResults)
{
	// Sorted in place. Safe to hold references into HitResults across the broadcasts below because
	// bIsTickingTraces blocks any re-entrant sweep that would refill the shared scratch array.
	HitResults.Sort([](const FHitResult& Left, const FHitResult& Right)
	{
		return Left.Distance < Right.Distance;
	});

	int32 EmittedHitCountThisDetection = 0;
	for (int32 HitIndex = 0; HitIndex < HitResults.Num(); ++HitIndex)
	{
		if (ActiveMeleeTrace.MaxHitCountPerDetection > 0
			&& EmittedHitCountThisDetection >= ActiveMeleeTrace.MaxHitCountPerDetection)
		{
			return;
		}

		const FHitResult& HitResult = HitResults[HitIndex];
		AActor* HitActor = HitResult.GetActor();
		if (!ShouldEmitHit(ActiveMeleeTrace, HitActor))
		{
			continue;
		}

		const double CurrentTime = GetWorld() != nullptr ? GetWorld()->GetTimeSeconds() : 0.0;
		const TWeakObjectPtr<AActor> HitActorKey(HitActor);
		ActiveMeleeTrace.HitActorTimes.FindOrAdd(HitActorKey) = CurrentTime;
		ActiveMeleeTrace.EmittedHitCount++;
		EmittedHitCountThisDetection++;
		OnTraceHit.Broadcast(this,
			HitActor,
			HitResult.ImpactPoint,
			HitResult.ImpactNormal,
			HitResult.BoneName,
			ActiveMeleeTrace.HitTag,
			ActiveMeleeTrace.TraceHandle);

		if (HasReachedHitCap(ActiveMeleeTrace))
		{
			return;
		}
	}
}

void UMeleeTraceComponent::ProcessOverlapResults(FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const TArray<FOverlapResult>& OverlapResults,
	const FVector& QueryLocation)
{
	// Overlap results carry no distance, so build the sort keys once up front. The previous comparison
	// recomputed both operands' component locations on every compare.
	TArray<TPair<double, int32>>& SortKeys = ScratchOverlapKeys;
	SortKeys.Reset();
	SortKeys.Reserve(OverlapResults.Num());
	for (int32 OverlapIndex = 0; OverlapIndex < OverlapResults.Num(); ++OverlapIndex)
	{
		const FOverlapResult& OverlapResult = OverlapResults[OverlapIndex];
		const UPrimitiveComponent* OverlapComponent = OverlapResult.GetComponent();
		const AActor* OverlapActor = OverlapResult.GetActor();
		const FVector OverlapLocation = OverlapComponent != nullptr
			? OverlapComponent->GetComponentLocation()
			: OverlapActor != nullptr ? OverlapActor->GetActorLocation() : QueryLocation;
		SortKeys.Emplace(FVector::DistSquared(QueryLocation, OverlapLocation), OverlapIndex);
	}
	SortKeys.Sort([](const TPair<double, int32>& Left, const TPair<double, int32>& Right)
	{
		return Left.Key < Right.Key;
	});

	int32 EmittedHitCountThisDetection = 0;
	for (const TPair<double, int32>& SortKey : SortKeys)
	{
		if (ActiveMeleeTrace.MaxHitCountPerDetection > 0
			&& EmittedHitCountThisDetection >= ActiveMeleeTrace.MaxHitCountPerDetection)
		{
			return;
		}

		const FOverlapResult& OverlapResult = OverlapResults[SortKey.Value];
		AActor* HitActor = OverlapResult.GetActor();
		if (!ShouldEmitHit(ActiveMeleeTrace, HitActor))
		{
			continue;
		}

		const double CurrentTime = GetWorld() != nullptr ? GetWorld()->GetTimeSeconds() : 0.0;
		const TWeakObjectPtr<AActor> HitActorKey(HitActor);
		ActiveMeleeTrace.HitActorTimes.FindOrAdd(HitActorKey) = CurrentTime;
		ActiveMeleeTrace.EmittedHitCount++;
		EmittedHitCountThisDetection++;

		const UPrimitiveComponent* HitComponent = OverlapResult.GetComponent();
		FVector HitLocation = HitComponent != nullptr
			? HitComponent->GetComponentLocation()
			: HitActor->GetActorLocation();
		FVector HitNormal = (QueryLocation - HitLocation).GetSafeNormal();
		FName HitBoneName = NAME_None;

		if (const USkeletalMeshComponent* SkeletalMeshComponent = Cast<USkeletalMeshComponent>(HitComponent))
		{
			FClosestPointOnPhysicsAsset ClosestPoint;
			if (SkeletalMeshComponent->GetClosestPointOnPhysicsAsset(QueryLocation, ClosestPoint, false))
			{
				HitLocation = ClosestPoint.ClosestWorldPosition;
				HitNormal = ClosestPoint.Normal;
				HitBoneName = ClosestPoint.BoneName;
			}
		}
		else if (HitComponent != nullptr)
		{
			FVector ClosestPoint = FVector::ZeroVector;
			if (HitComponent->GetClosestPointOnCollision(QueryLocation, ClosestPoint, NAME_None) >= 0.0f)
			{
				HitLocation = ClosestPoint;
				HitNormal = (QueryLocation - HitLocation).GetSafeNormal();
			}
		}
		
		OnTraceHit.Broadcast(this,
			HitActor,
			HitLocation,
			HitNormal,
			HitBoneName,
			ActiveMeleeTrace.HitTag,
			ActiveMeleeTrace.TraceHandle);

		if (HasReachedHitCap(ActiveMeleeTrace))
		{
			return;
		}
	}
}

bool UMeleeTraceComponent::ShouldEmitHit(FActiveMeleeTraceInfo& ActiveMeleeTrace, AActor* HitActor) const
{
	if (HitActor == nullptr || ActiveMeleeTrace.bPendingEnd || HasReachedHitCap(ActiveMeleeTrace))
	{
		return false;
	}

	const TWeakObjectPtr<AActor> HitActorKey(HitActor);
	if (ActiveMeleeTrace.HitPolicy == EMeleeTraceHitPolicy::OncePerActivation)
	{
		return !ActiveMeleeTrace.HitActorTimes.Contains(HitActorKey);
	}

	const double CurrentTime = GetWorld() != nullptr ? GetWorld()->GetTimeSeconds() : 0.0;
	const double* LastHitTime = ActiveMeleeTrace.HitActorTimes.Find(HitActorKey);
	return LastHitTime == nullptr || CurrentTime - *LastHitTime >= ActiveMeleeTrace.HitInterval;
}

bool UMeleeTraceComponent::ShouldTickTrace(const FActiveMeleeTraceInfo& ActiveMeleeTrace, double CurrentTime) const
{
	if (ActiveMeleeTrace.Timing != EMeleeTraceTiming::WhileActive)
	{
		return false;
	}

	return ActiveMeleeTrace.TickInterval <= 0.0f
		|| ActiveMeleeTrace.LastTickTime < 0.0
		|| CurrentTime - ActiveMeleeTrace.LastTickTime >= ActiveMeleeTrace.TickInterval;
}

bool UMeleeTraceComponent::HasReachedHitCap(const FActiveMeleeTraceInfo& ActiveMeleeTrace) const
{
	return ActiveMeleeTrace.MaxHitCount > 0 && ActiveMeleeTrace.EmittedHitCount >= ActiveMeleeTrace.MaxHitCount;
}

FQuat UMeleeTraceComponent::GetDirectionalTraceRotation(const FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const FVector& Direction) const
{
	if (ActiveMeleeTrace.TraceCollisionShape.IsCapsule())
	{
		return FRotationMatrix::MakeFromZ(Direction).ToQuat() * ActiveMeleeTrace.RotationOffset;
	}

	if (ActiveMeleeTrace.TraceCollisionShape.IsBox())
	{
		return FRotationMatrix::MakeFromX(Direction).ToQuat() * ActiveMeleeTrace.RotationOffset;
	}

	return ActiveMeleeTrace.RotationOffset;
}

FVector UMeleeTraceComponent::GetShapeCenterLocation(const FActiveMeleeTraceInfo& ActiveMeleeTrace,
	const FVector& StartSocketLocation,
	const FQuat& TraceRotation,
	bool bPlaceStartSocketOnShapeEdge) const
{
	if (!bPlaceStartSocketOnShapeEdge)
	{
		return StartSocketLocation;
	}

	if (ActiveMeleeTrace.TraceCollisionShape.IsCapsule())
	{
		return StartSocketLocation + TraceRotation.GetAxisZ() * ActiveMeleeTrace.TraceCollisionShape.GetCapsuleHalfHeight();
	}

	if (ActiveMeleeTrace.TraceCollisionShape.IsBox())
	{
		return StartSocketLocation + TraceRotation.GetAxisX() * ActiveMeleeTrace.TraceCollisionShape.GetExtent().X;
	}

	return StartSocketLocation;
}

bool UMeleeTraceComponent::RequiresEndSocket(const FMeleeTraceInfo& MeleeTraceInfo)
{
	return MeleeTraceInfo.QueryType != EMeleeTraceQueryType::StationaryOverlap
		|| !MeleeTraceInfo.EndSocketName.IsNone();
}

void UMeleeTraceComponent::StartTraceWithContext(const FMeleeTraceInfo& MeleeTraceInfo, const UObject* Context)
{
	if (!ensureMsgf(Context, TEXT("Invalid Context object passed to %s"), StringCast<TCHAR>(__FUNCTION__).Get()))
	{
		return;
	}

	if (!ensureMsgf(!bIsTickingTraces,
		TEXT("%s: cannot start a trace while traces are ticking. Start it outside the OnTraceHit/"
			"OnTraceStart/OnTraceEnd callbacks."), StringCast<TCHAR>(__FUNCTION__).Get()))
	{
		return;
	}

	InternalStartTrace(MeleeTraceInfo, MeleeTrace::CalculateNewTraceHash(), Context);
}

void UMeleeTraceComponent::EndTraceWithContext(const UObject* Context)
{
	if (!ensureMsgf(Context, TEXT("Invalid Context object passed to %s"), StringCast<TCHAR>(__FUNCTION__).Get()))
	{
		return;
	}

	const FActiveMeleeTraceInfo* ActiveTrace = FindOldestTraceForContext(Context);
	if (ActiveTrace == nullptr)
	{
		return;
	}

	// Read the handle out first: InternalEndTrace may remove the entry and invalidate ActiveTrace.
	const uint32 TraceHash = ActiveTrace->TraceHandle.TraceHash;
	InternalEndTrace(TraceHash);
}

FMeleeTraceInstanceHandle UMeleeTraceComponent::StartTrace(const FMeleeTraceInfo& MeleeTraceInfo)
{
	FMeleeTraceInstanceHandle InstanceHandle;
	if (!ensureMsgf(!bIsTickingTraces,
		TEXT("%s: cannot start a trace while traces are ticking. Start it outside the OnTraceHit/"
			"OnTraceStart/OnTraceEnd callbacks."), StringCast<TCHAR>(__FUNCTION__).Get()))
	{
		InstanceHandle.TraceHash = MeleeTrace::INVALID_HASH;
		return InstanceHandle;
	}

	InstanceHandle.TraceHash = MeleeTrace::CalculateNewTraceHash();
	InternalStartTrace(MeleeTraceInfo, InstanceHandle.TraceHash, nullptr);
	return InstanceHandle;
}

void UMeleeTraceComponent::EndTrace(FMeleeTraceInstanceHandle MeleeTraceInstanceHandle)
{
	InternalEndTrace(MeleeTraceInstanceHandle.TraceHash);
}

void UMeleeTraceComponent::ForceEndAllTraces()
{
	if (bIsTickingTraces)
	{
		for (FActiveMeleeTraceInfo& ActiveMeleeTrace : ActiveMeleeTraces)
		{
			ActiveMeleeTrace.bPendingEnd = true;
		}
		return;
	}

	// Detach first: a listener that starts a new trace during the end broadcasts below would otherwise
	// be discarded by the clear.
	TArray<FActiveMeleeTraceInfo> EndedTraces = MoveTemp(ActiveMeleeTraces);
	UpdateTickEnabled();

	for (const FActiveMeleeTraceInfo& EndedTrace : EndedTraces)
	{
		OnTraceEnd.Broadcast(this, EndedTrace.EmittedHitCount, EndedTrace.TraceHandle);
	}
}

bool UMeleeTraceComponent::IsAnyTraceActive() const
{
	return ActiveMeleeTraces.Num() > 0;
}

void UMeleeTraceComponent::SetTraceChannel(ECollisionChannel NewTraceChannel)
{
	TraceChannel = NewTraceChannel;
}

ECollisionChannel UMeleeTraceComponent::GetTraceChannel() const
{
	return TraceChannel;
}

TArray<AActor*> UMeleeTraceComponent::GetActorsHitByTraceWithContext(const UObject* Context) const
{
	// Reports the oldest live trace for the context, matching what EndTraceWithContext acts on.
	const FActiveMeleeTraceInfo* ActiveTrace = FindOldestTraceForContext(Context);
	if (ActiveTrace == nullptr)
	{
		return {};
	}

	TArray<AActor*> HitActors = InternalGetActorsHitByTrace(ActiveTrace->TraceHandle.TraceHash);
	return MoveTemp(HitActors);
}

TArray<AActor*> UMeleeTraceComponent::GetActorsHitByTrace(const FMeleeTraceInstanceHandle& Handle) const
{
	TArray<AActor*> HitActors = InternalGetActorsHitByTrace(Handle.TraceHash); 
	return MoveTemp(HitActors);
}

void UMeleeTraceComponent::ResetHitActorsForTrace(const FMeleeTraceInstanceHandle& TraceHandle)
{
	if (!IsMeleeTraceHandleValid(TraceHandle))
	{
		UE_LOG(LogMeleeTrace, Error, TEXT("%hs: invalid handle used"), __FUNCTION__);
		return;
	}

	FActiveMeleeTraceInfo* ActiveTrace = ActiveMeleeTraces.FindByPredicate([TraceHandle](const FActiveMeleeTraceInfo& TraceInfo)
	{
		return TraceInfo.TraceHandle == TraceHandle;
	});

	if (!ActiveTrace)
	{
		UE_LOG(LogMeleeTrace, Error, TEXT("%hs: no active trace found for TraceHandle=%u"), __FUNCTION__, TraceHandle.TraceHash);
		return;
	}

	ActiveTrace->HitActorTimes.Reset();
	ActiveTrace->EmittedHitCount = 0;
}

void UMeleeTraceComponent::InvalidateMeleeTraceHandle(FMeleeTraceInstanceHandle& Handle)
{
	Handle.TraceHash = MeleeTrace::INVALID_HASH;
}

bool UMeleeTraceComponent::IsMeleeTraceHandleValid(const FMeleeTraceInstanceHandle& Handle)
{
	return Handle.TraceHash != MeleeTrace::INVALID_HASH;
}

void UMeleeTraceComponent::GetTraceSamples(const UMeshComponent* MeshComponent,
	int32 TraceDensity,
	const FName& StartSocketName,
	const FName& EndSocketName,
	TArray<FVector>& OutSamples)
{
	GetTraceSamples(MeshComponent->GetSocketLocation(StartSocketName),
		MeshComponent->GetSocketLocation(EndSocketName),
		TraceDensity,
		OutSamples);
}

void UMeleeTraceComponent::GetTraceSamples(const FVector& StartLocation,
	const FVector& EndLocation,
	int32 TraceDensity,
	TArray<FVector>& OutSamples)
{
	const int32 SampleCount = FMath::Max(1, TraceDensity);
	OutSamples.Reset(SampleCount + 1);
	for (int32 Index = 0; Index <= SampleCount; Index++)
	{
		const float Alpha = static_cast<float>(Index) / static_cast<float>(SampleCount);
		OutSamples.Add(FMath::Lerp(StartLocation, EndLocation, Alpha));
	}
}

const FActiveMeleeTraceInfo* UMeleeTraceComponent::FindActiveMeleeTrace(
	const FMeleeTraceInstanceHandle& Handle) const
{
	return ActiveMeleeTraces.FindByPredicate([Handle](const FActiveMeleeTraceInfo& TraceInfo)
	{
		return TraceInfo.TraceHandle == Handle;
	});
}

void UMeleeTraceComponent::InternalStartTrace(const FMeleeTraceInfo& MeleeTraceInfo,
	uint32 TraceHash,
	const UObject* Context)
{
	const bool bRequiresEndSocket = RequiresEndSocket(MeleeTraceInfo);
	UMeshComponent* TypedMeshComponent = FindSourceMeshComponent(MeleeTraceInfo, bRequiresEndSocket);
	if (TypedMeshComponent == nullptr)
	{
		if (bRequiresEndSocket)
		{
			ensureAlwaysMsgf(false,
				TEXT("None of the USkeletalMeshComponents contain sockets with names: %s and %s"),
				*MeleeTraceInfo.StartSocketName.ToString(),
				*MeleeTraceInfo.EndSocketName.ToString());
		}
		else if (MeleeTraceInfo.StartSocketName.IsNone())
		{
			ensureAlwaysMsgf(false, TEXT("%s: No mesh component found to anchor the socketless overlap"),
				*GetNameSafe(GetOwner()));
		}
		else
		{
			ensureAlwaysMsgf(false,
				TEXT("None of the USkeletalMeshComponents contain socket with name: %s"),
				*MeleeTraceInfo.StartSocketName.ToString());
		}
		return;
	}

	FActiveMeleeTraceInfo& NewMeleeTraceInfo = ActiveMeleeTraces.AddDefaulted_GetRef();
	NewMeleeTraceInfo.TraceHandle = FMeleeTraceInstanceHandle(TraceHash);
	NewMeleeTraceInfo.TraceDensity = FMath::Max(1, MeleeTraceInfo.TraceDensity);
	NewMeleeTraceInfo.TraceRange = MeleeTraceInfo.TraceRange;
	NewMeleeTraceInfo.TickInterval = MeleeTraceInfo.TickInterval;
	NewMeleeTraceInfo.HitInterval = MeleeTraceInfo.HitInterval;
	NewMeleeTraceInfo.MaxHitCount = MeleeTraceInfo.MaxHitCount;
	NewMeleeTraceInfo.MaxHitCountPerDetection = MeleeTraceInfo.MaxHitCountPerDetection;
	NewMeleeTraceInfo.DamageMultiplier = MeleeTraceInfo.DamageMultiplier;
	NewMeleeTraceInfo.PostureDamageMultiplier = MeleeTraceInfo.PostureDamageMultiplier;
	// Temporarily disabled until per-trace knockback scaling is needed.
	// NewMeleeTraceInfo.KnockbackMultiplier = MeleeTraceInfo.KnockbackMultiplier;
	NewMeleeTraceInfo.QueryType = MeleeTraceInfo.QueryType;
	NewMeleeTraceInfo.Timing = MeleeTraceInfo.Timing;
	NewMeleeTraceInfo.HitPolicy = MeleeTraceInfo.HitPolicy;
	NewMeleeTraceInfo.StartSocketName = MeleeTraceInfo.StartSocketName;
	NewMeleeTraceInfo.EndSocketName = MeleeTraceInfo.EndSocketName;
	NewMeleeTraceInfo.HitTag = MeleeTraceInfo.HitTag;
	if (ensureMsgf(MeleeTraceInfo.TraceShape != nullptr && MeleeTraceInfo.TraceShape->IsValidLowLevelFast(),
		TEXT("%s: Invalid trace shape definition"),
		*GetNameSafe(GetOwner())))
	{
		NewMeleeTraceInfo.RotationOffset = MeleeTraceInfo.TraceShape->GetRotationOffset();
		NewMeleeTraceInfo.LocationOffset = MeleeTraceInfo.TraceShape->GetLocationOffset();
		NewMeleeTraceInfo.TraceCollisionShape = MeleeTraceInfo.TraceShape->CreateCollisionShape();
	}
	else
	{
		// This is a fallback in case of incorrect user settings
		NewMeleeTraceInfo.RotationOffset = FQuat::Identity;
		NewMeleeTraceInfo.TraceCollisionShape = FCollisionShape();
	}
	NewMeleeTraceInfo.SourceMeshComponent = TypedMeshComponent;
	NewMeleeTraceInfo.bHasEndSocket = !MeleeTraceInfo.EndSocketName.IsNone()
		&& TypedMeshComponent->DoesSocketExist(MeleeTraceInfo.EndSocketName);
	NewMeleeTraceInfo.Context = Context;
	NewMeleeTraceInfo.StartOrder = NextStartOrder++;
	// Only the swept path reads these; a directional sweep needs the end socket but not the samples.
	if (NewMeleeTraceInfo.QueryType == EMeleeTraceQueryType::SocketMotionSweep)
	{
		GetTraceSamples(TypedMeshComponent,
			NewMeleeTraceInfo.TraceDensity,
			MeleeTraceInfo.StartSocketName,
			MeleeTraceInfo.EndSocketName,
			NewMeleeTraceInfo.PreviousFrameSampleLocations);
	}
	const FMeleeTraceInstanceHandle StartedHandle = NewMeleeTraceInfo.TraceHandle;
	const bool bIsInstantTrace = NewMeleeTraceInfo.Timing == EMeleeTraceTiming::Once;
	UpdateTickEnabled();

	// NewMeleeTraceInfo is a live reference into ActiveMeleeTraces, and everything below can reach
	// listener code. Hold the guard so no listener can add or remove entries and invalidate it.
	bIsTickingTraces = true;
	OnTraceStart.Broadcast(this, StartedHandle);
	if (bIsInstantTrace)
	{
		FCollisionQueryParams CollisionQueryParams;
		CollisionQueryParams.AddIgnoredActor(GetOwner());
		switch (NewMeleeTraceInfo.QueryType)
		{
		case EMeleeTraceQueryType::SocketMotionSweep:
			TickSweptTrace(NewMeleeTraceInfo, CollisionQueryParams);
			break;

		case EMeleeTraceQueryType::DirectionalSweep:
			TickDirectionalTrace(NewMeleeTraceInfo, CollisionQueryParams);
			break;

		case EMeleeTraceQueryType::StationaryOverlap:
			TickOverlapTrace(NewMeleeTraceInfo, CollisionQueryParams);
			break;

		default:
			break;
		}
	}
	bIsTickingTraces = false;

	if (bIsInstantTrace)
	{
		InternalEndTrace(StartedHandle.TraceHash);
	}
	ProcessPendingEnds();
}

UMeshComponent* UMeleeTraceComponent::FindSourceMeshComponent(const FMeleeTraceInfo& MeleeTraceInfo,
	bool bRequiresEndSocket)
{
	AActor* Owner = GetOwner();
	check(Owner);

	TArray<AActor*>& ActorsToCheck = ScratchActorsToCheck;
	ActorsToCheck.Reset();
	ActorsToCheck.Add(Owner);
	constexpr bool bResetArray = false;
	Owner->GetAttachedActors(ActorsToCheck, bResetArray);

	// A socketless overlap is anchored to the mesh component's own transform
	// (GetSocketTransform(NAME_None) returns it). Prefer the owner's skeletal mesh.
	if (MeleeTraceInfo.StartSocketName.IsNone() && !bRequiresEndSocket)
	{
		if (USkeletalMeshComponent* SkeletalMeshComponent = Owner->FindComponentByClass<USkeletalMeshComponent>())
		{
			return SkeletalMeshComponent;
		}
		return Owner->FindComponentByClass<UMeshComponent>();
	}

	for (const AActor* Actor : ActorsToCheck)
	{
		TInlineComponentArray<UMeshComponent*> MeshComponents(Actor);
		for (UMeshComponent* MeshComponent : MeshComponents)
		{
			if (MeshComponent->DoesSocketExist(MeleeTraceInfo.StartSocketName)
				&& (!bRequiresEndSocket || MeshComponent->DoesSocketExist(MeleeTraceInfo.EndSocketName)))
			{
				return MeshComponent;
			}
		}
	}

	return nullptr;
}

void UMeleeTraceComponent::InternalEndTrace(uint32 TraceHash)
{
	if (!ensureMsgf(TraceHash != MeleeTrace::INVALID_HASH, TEXT("Invalid TraceHash used to end trace")))
	{
		return;
	}

	if (bIsTickingTraces)
	{
		// Removing now would invalidate the trace loop's iterator. Flag it and settle once ticking ends;
		// ShouldEmitHit stops the trace from producing further hits in the meantime.
		MarkTraceForPendingEnd(TraceHash);
		return;
	}

	const int32 FoundIndex = ActiveMeleeTraces.IndexOfByPredicate(
		[TraceHash](const FActiveMeleeTraceInfo& ActiveMeleeTraceInfo)
		{
			return TraceHash == ActiveMeleeTraceInfo.TraceHandle.TraceHash;
		});

	if (FoundIndex != INDEX_NONE)
	{
		// Remove before broadcasting: a listener may end another trace, which would swap elements
		// and leave FoundIndex pointing at the wrong entry.
		const FMeleeTraceInstanceHandle EndedHandle = ActiveMeleeTraces[FoundIndex].TraceHandle;
		const int32 EmittedHitCount = ActiveMeleeTraces[FoundIndex].EmittedHitCount;
		ActiveMeleeTraces.RemoveAtSwap(FoundIndex);
		UpdateTickEnabled();

		OnTraceEnd.Broadcast(this, EmittedHitCount, EndedHandle);
	}
}

void UMeleeTraceComponent::ProcessPendingEnds()
{
	// Backwards, because RemoveAtSwap moves the last element into the vacated slot.
	for (int32 TraceIndex = ActiveMeleeTraces.Num() - 1; TraceIndex >= 0; --TraceIndex)
	{
		if (!ActiveMeleeTraces[TraceIndex].bPendingEnd)
		{
			continue;
		}

		const FMeleeTraceInstanceHandle EndedHandle = ActiveMeleeTraces[TraceIndex].TraceHandle;
		const int32 EmittedHitCount = ActiveMeleeTraces[TraceIndex].EmittedHitCount;
		ActiveMeleeTraces.RemoveAtSwap(TraceIndex);

		OnTraceEnd.Broadcast(this, EmittedHitCount, EndedHandle);
	}

	UpdateTickEnabled();
}

void UMeleeTraceComponent::MarkTraceForPendingEnd(uint32 TraceHash)
{
	FActiveMeleeTraceInfo* ActiveTrace = ActiveMeleeTraces.FindByPredicate(
		[TraceHash](const FActiveMeleeTraceInfo& ActiveMeleeTraceInfo)
		{
			return TraceHash == ActiveMeleeTraceInfo.TraceHandle.TraceHash;
		});

	if (ActiveTrace != nullptr)
	{
		ActiveTrace->bPendingEnd = true;
	}
}

void UMeleeTraceComponent::UpdateTickEnabled()
{
	SetComponentTickEnabled(ActiveMeleeTraces.Num() > 0);
}

TArray<AActor*> UMeleeTraceComponent::InternalGetActorsHitByTrace(uint32 TraceHash) const
{
	const int32 TraceIndex = ActiveMeleeTraces.IndexOfByPredicate([TraceHash](const FActiveMeleeTraceInfo& TraceInfo)
	{
		return TraceInfo.TraceHandle.TraceHash == TraceHash;
	});

	if (TraceIndex == INDEX_NONE)
	{
		return {};
	}

	TArray<AActor*> OutHitActors;
	for (const TPair<TWeakObjectPtr<AActor>, double>& HitActorTime : ActiveMeleeTraces[TraceIndex].HitActorTimes)
	{
		if (AActor* HitActor = HitActorTime.Key.Get())
		{
			OutHitActors.Add(HitActor);
		}
	}

	return MoveTemp(OutHitActors);
}

const FActiveMeleeTraceInfo* UMeleeTraceComponent::FindOldestTraceForContext(const UObject* Context) const
{
	if (Context == nullptr)
	{
		return nullptr;
	}

	const FActiveMeleeTraceInfo* OldestTrace = nullptr;
	for (const FActiveMeleeTraceInfo& ActiveMeleeTrace : ActiveMeleeTraces)
	{
		// Traces already flagged for removal are skipped, otherwise a second EndTraceWithContext in
		// the same tick would match the same entry again and leave the newer trace running forever.
		if (ActiveMeleeTrace.bPendingEnd || ActiveMeleeTrace.Context.Get() != Context)
		{
			continue;
		}

		if (OldestTrace == nullptr || ActiveMeleeTrace.StartOrder < OldestTrace->StartOrder)
		{
			OldestTrace = &ActiveMeleeTrace;
		}
	}

	return OldestTrace;
}
