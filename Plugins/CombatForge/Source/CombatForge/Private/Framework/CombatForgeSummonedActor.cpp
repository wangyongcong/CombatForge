// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeSummonedActor.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Framework/CombatForgeCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSummonedActor)

ACombatForgeSummonedActor::ACombatForgeSummonedActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACombatForgeSummonedActor::BeginPlay()
{
	Super::BeginPlay();
	ResolveMaster();
}

ACombatForgeCharacter* ACombatForgeSummonedActor::GetMasterCharacter() const
{
	return MasterCharacter.Get();
}

UAbilitySystemComponent* ACombatForgeSummonedActor::GetMasterAbilitySystemComponent() const
{
	if (ACombatForgeCharacter* Master = GetMasterCharacter())
	{
		return Master->GetAbilitySystemComponent();
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
}

bool ACombatForgeSummonedActor::IsMasterValid() const
{
	return GetMasterCharacter() != nullptr;
}

bool ACombatForgeSummonedActor::LineTraceAndProcessHit(FVector Start, FVector End,
	TEnumAsByte<ECollisionChannel> TraceChannel, const FCombatForgeHitSpec& HitSpec,
	FHitResult& OutHit, FCombatForgeHitProcessResult& OutResult)
{
	OutHit = FHitResult();
	OutResult = FCombatForgeHitProcessResult();

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatForgeSummonedActorLineTrace), false);
	if (bIgnoreSelfInTrace)
	{
		QueryParams.AddIgnoredActor(this);
	}
	if (bIgnoreMasterInTrace)
	{
		if (AActor* Master = GetMasterCharacter())
		{
			QueryParams.AddIgnoredActor(Master);
		}
	}

	const bool bHit = World->LineTraceSingleByChannel(OutHit, Start, End, TraceChannel, QueryParams);
	DrawLineTraceDebug(Start, End, OutHit, bHit);
	if (!bHit || OutHit.GetActor() == nullptr)
	{
		return false;
	}

	OutResult = UCombatForgeLibrary::ProcessHit(
		GetHitSourceActor(), OutHit.GetActor(), OutHit, BuildHitSpec(HitSpec));
	return OutResult.bProcessed;
}

bool ACombatForgeSummonedActor::SphereTraceAndProcessHit(FVector Start, FVector End, float Radius,
	TEnumAsByte<ECollisionChannel> TraceChannel, const FCombatForgeHitSpec& HitSpec,
	FHitResult& OutHit, FCombatForgeHitProcessResult& OutResult)
{
	OutHit = FHitResult();
	OutResult = FCombatForgeHitProcessResult();

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatForgeSummonedActorSphereTrace), false);
	if (bIgnoreSelfInTrace)
	{
		QueryParams.AddIgnoredActor(this);
	}
	if (bIgnoreMasterInTrace)
	{
		if (AActor* Master = GetMasterCharacter())
		{
			QueryParams.AddIgnoredActor(Master);
		}
	}

	const FCollisionShape CollisionShape = FCollisionShape::MakeSphere(FMath::Max(Radius, 0.0f));
	const bool bHit = World->SweepSingleByChannel(
		OutHit, Start, End, FQuat::Identity, TraceChannel, CollisionShape, QueryParams);
	DrawSphereTraceDebug(Start, End, Radius, OutHit, bHit);
	if (!bHit || OutHit.GetActor() == nullptr)
	{
		return false;
	}

	OutResult = UCombatForgeLibrary::ProcessHit(
		GetHitSourceActor(), OutHit.GetActor(), OutHit, BuildHitSpec(HitSpec));
	return OutResult.bProcessed;
}

void ACombatForgeSummonedActor::OnMasterResolved_Implementation(ACombatForgeCharacter* InMasterCharacter)
{
	(void)InMasterCharacter;
}

FCombatForgeHitSpec ACombatForgeSummonedActor::BuildHitSpec(const FCombatForgeHitSpec& HitSpec) const
{
	FCombatForgeHitSpec Result = HitSpec;
	UCombatForgeLibrary::AddImpactVisuals(Result, ImpactVisuals);
	return Result;
}

void ACombatForgeSummonedActor::OnMasterInvalid_Implementation()
{
}

void ACombatForgeSummonedActor::OnSummoned_Implementation(AActor* Summoner, AActor* Target, int32 SummonIndex)
{
	(void)Target;
	(void)SummonIndex;
	ResolveMaster(Summoner);
}

void ACombatForgeSummonedActor::OnSummonEnded_Implementation()
{
	Destroy();
}

void ACombatForgeSummonedActor::ResolveMaster(AActor* ExplicitSummoner)
{
	MasterCharacter = Cast<ACombatForgeCharacter>(ExplicitSummoner);
	if (!MasterCharacter.IsValid())
	{
		MasterCharacter = Cast<ACombatForgeCharacter>(GetOwner());
	}
	if (!MasterCharacter.IsValid())
	{
		MasterCharacter = Cast<ACombatForgeCharacter>(GetInstigator());
	}

	if (MasterCharacter.IsValid())
	{
		OnMasterResolved(MasterCharacter.Get());
	}
	else
	{
		OnMasterInvalid();
	}
}

AActor* ACombatForgeSummonedActor::GetHitSourceActor() const
{
	if (AActor* Master = GetMasterCharacter())
	{
		return Master;
	}

	if (AActor* OwnerActor = GetOwner())
	{
		return OwnerActor;
	}

	return const_cast<ACombatForgeSummonedActor*>(this);
}

void ACombatForgeSummonedActor::DrawLineTraceDebug(const FVector& Start, const FVector& End,
	const FHitResult& HitResult, bool bHit) const
{
	if (!bDrawDebugTraces)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const bool bPersistent = DebugTraceDuration <= 0.0f;
	const float LifeTime = bPersistent ? 0.0f : DebugTraceDuration;
	if (bHit)
	{
		DrawDebugLine(World, Start, HitResult.ImpactPoint, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugLine(World, HitResult.ImpactPoint, End, DebugTraceHitColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugSphere(World, HitResult.ImpactPoint, 12.0f, 12, DebugTraceHitColor, bPersistent, LifeTime, 0, DebugTraceThickness);
	}
	else
	{
		DrawDebugLine(World, Start, End, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
	}
}

void ACombatForgeSummonedActor::DrawSphereTraceDebug(const FVector& Start, const FVector& End, float Radius,
	const FHitResult& HitResult, bool bHit) const
{
	if (!bDrawDebugTraces)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const bool bPersistent = DebugTraceDuration <= 0.0f;
	const float LifeTime = bPersistent ? 0.0f : DebugTraceDuration;
	const float ClampedRadius = FMath::Max(Radius, 0.0f);
	if (bHit)
	{
		DrawDebugLine(World, Start, HitResult.ImpactPoint, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugLine(World, HitResult.ImpactPoint, End, DebugTraceHitColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugSphere(World, Start, ClampedRadius, 16, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugSphere(World, HitResult.ImpactPoint, ClampedRadius, 16, DebugTraceHitColor, bPersistent, LifeTime, 0, DebugTraceThickness);
	}
	else
	{
		DrawDebugLine(World, Start, End, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugSphere(World, Start, ClampedRadius, 16, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
		DrawDebugSphere(World, End, ClampedRadius, 16, DebugTraceColor, bPersistent, LifeTime, 0, DebugTraceThickness);
	}
}
