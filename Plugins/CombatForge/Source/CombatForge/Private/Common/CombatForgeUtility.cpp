// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeUtility.h"

#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "GameFramework/MovementComponent.h"

namespace
{
	float CalculateHitAngleDegrees(
		const AActor& Victim,
		const FVector& HitNormal,
		const AActor* SourceActor)
	{
		const FVector Forward = Victim.GetActorForwardVector().GetSafeNormal();
		const FVector Right = Victim.GetActorRightVector().GetSafeNormal();
		const FVector Up = Victim.GetActorUpVector().GetSafeNormal();

		// Both the hit normal and the attacker offset point from the victim back toward the attacker.
		FVector AttackerWard = HitNormal;
		if (SourceActor != nullptr)
		{
			const FVector SourceOffset = SourceActor->GetActorLocation() - Victim.GetActorLocation();
			if (!FVector::VectorPlaneProject(SourceOffset, Up).IsNearlyZero())
			{
				AttackerWard = SourceOffset;
			}
		}

		FVector HorizontalAttackerWard = FVector::VectorPlaneProject(AttackerWard, Up).GetSafeNormal();
		if (HorizontalAttackerWard.IsNearlyZero())
		{
			HorizontalAttackerWard = Forward;
		}

		const float ForwardDot = FVector::DotProduct(Forward, HorizontalAttackerWard);
		const float RightDot = FVector::DotProduct(Right, HorizontalAttackerWard);
		return FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));
	}
}

FVector CombatForgeUtility::EvaluateMoveInterpolationAtTime(
	const FMoveInterpolationParams& Params,
	const FVector& StartLocation,
	const FVector& TargetLocation,
	const float ElapsedTime)
{
	switch (Params.Mode)
	{
	case ECombatForgeMoveInterpolationMode::Teleport:
		return TargetLocation;

	case ECombatForgeMoveInterpolationMode::Decay:
	{
		const float Alpha = 1.0f - FMath::Pow(2.0f, -Params.DecayRate * ElapsedTime);
		return FMath::Lerp(StartLocation, TargetLocation, FMath::Clamp(Alpha, 0.0f, 1.0f));
	}

	case ECombatForgeMoveInterpolationMode::Curve:
	{
		const float NormalizedTime = Params.Duration > 0.0f
			? FMath::Clamp(ElapsedTime / Params.Duration, 0.0f, 1.0f)
			: 1.0f;
		const float Alpha = Params.Curve != nullptr
			? Params.Curve->GetFloatValue(NormalizedTime)
			: NormalizedTime;
		return FMath::Lerp(StartLocation, TargetLocation, FMath::Clamp(Alpha, 0.0f, 1.0f));
	}

	case ECombatForgeMoveInterpolationMode::Linear:
	default:
	{
		const float Alpha = Params.Duration > 0.0f
			? FMath::Clamp(ElapsedTime / Params.Duration, 0.0f, 1.0f)
			: 1.0f;
		return FMath::Lerp(StartLocation, TargetLocation, Alpha);
	}
	}
}

CombatForgeUtility::MoveInterpolationResult CombatForgeUtility::EvaluateMoveInterpolationAtTime(
	UMovementComponent& MovementComponent,
	const FMoveInterpolationParams& Params,
	const FVector& StartLocation,
	const FVector& TargetLocation,
	const float ElapsedTime,
	FHitResult& OutHit)
{
	if (MovementComponent.UpdatedComponent == nullptr)
	{
		return MoveInterpolationResult::Blocked;
	}

	const FVector CurrentLocation = MovementComponent.UpdatedComponent->GetComponentLocation();
	FVector DesiredLocation = EvaluateMoveInterpolationAtTime(Params, StartLocation, TargetLocation, ElapsedTime);
	if (Params.bPreserveCurrentZ)
	{
		DesiredLocation.Z = CurrentLocation.Z;
	}

	const FVector MoveDelta = DesiredLocation - CurrentLocation;
	MovementComponent.SafeMoveUpdatedComponent(
		MoveDelta,
		MovementComponent.UpdatedComponent->GetComponentQuat(),
		true,
		OutHit);

	if (OutHit.IsValidBlockingHit())
	{
		return MoveInterpolationResult::Blocked;
	}

	const FVector FinalLocation = MovementComponent.UpdatedComponent->GetComponentLocation();
	const double RemainingDistanceSquared = Params.bPreserveCurrentZ
		? FVector::DistSquared2D(FinalLocation, TargetLocation)
		: FVector::DistSquared(FinalLocation, TargetLocation);
	if (RemainingDistanceSquared <= FMath::Square(Params.AcceptanceDistance))
	{
		return MoveInterpolationResult::Succeeded;
	}

	if (Params.Mode == ECombatForgeMoveInterpolationMode::Linear
		|| Params.Mode == ECombatForgeMoveInterpolationMode::Curve)
	{
		return ElapsedTime >= Params.Duration
			? MoveInterpolationResult::Succeeded
			: MoveInterpolationResult::Running;
	}

	return Params.Mode == ECombatForgeMoveInterpolationMode::Teleport
		? MoveInterpolationResult::Succeeded
		: MoveInterpolationResult::Running;
}

ECombatForgeDirection CombatForgeUtility::CalculateHitDirection(
	const AActor& Victim,
	const FVector& HitNormal,
	const AActor* SourceActor)
{
	return ResolveSectorDirection(CalculateHitAngleDegrees(Victim, HitNormal, SourceActor));
}

ECombatForgeDirection CombatForgeUtility::CalculateCardinalHitDirection(
	const AActor& Victim,
	const FVector& HitNormal,
	const AActor* SourceActor)
{
	return ResolveCardinalDirection(CalculateHitAngleDegrees(Victim, HitNormal, SourceActor));
}

ECombatForgeDirection CombatForgeUtility::CalculateGuardHitDirection(
	const AActor& Victim,
	const FVector& HitLocation,
	const FVector& HitNormal,
	const AActor* SourceActor)
{
	const FVector ImpactOffset = HitLocation - Victim.GetActorLocation();
	const FVector Forward = Victim.GetActorForwardVector().GetSafeNormal();
	const FVector Right = Victim.GetActorRightVector().GetSafeNormal();
	const FVector Up = Victim.GetActorUpVector().GetSafeNormal();
	const FVector HorizontalImpactOffset = FVector::VectorPlaneProject(ImpactOffset, Up).GetSafeNormal();
	if (!HorizontalImpactOffset.IsNearlyZero())
	{
		const float ForwardDot = FVector::DotProduct(Forward, HorizontalImpactOffset);
		const float RightDot = FVector::DotProduct(Right, HorizontalImpactOffset);
		const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));
		return ResolveSectorDirection(AngleDegrees);
	}

	return CalculateHitDirection(Victim, HitNormal, SourceActor);
}
