// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeRootMotionSource.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

FRootMotionSource_MoveInterpolation::FRootMotionSource_MoveInterpolation()
{
	InstanceName = TEXT("CombatForgeMoveInterpolation");
	AccumulateMode = ERootMotionAccumulateMode::Override;
	Priority = 500;
	Duration = 0.25f;
}

FRootMotionSource* FRootMotionSource_MoveInterpolation::Clone() const
{
	return new FRootMotionSource_MoveInterpolation(*this);
}

bool FRootMotionSource_MoveInterpolation::Matches(const FRootMotionSource* Other) const
{
	if (!FRootMotionSource::Matches(Other))
	{
		return false;
	}

	const FRootMotionSource_MoveInterpolation* OtherCast =
		static_cast<const FRootMotionSource_MoveInterpolation*>(Other);
	return InterpolationParams == OtherCast->InterpolationParams
		&& FVector::PointsAreNear(TargetLocation, OtherCast->TargetLocation, 0.1f);
}

bool FRootMotionSource_MoveInterpolation::MatchesAndHasSameState(const FRootMotionSource* Other) const
{
	if (!FRootMotionSource::MatchesAndHasSameState(Other))
	{
		return false;
	}

	const FRootMotionSource_MoveInterpolation* OtherCast =
		static_cast<const FRootMotionSource_MoveInterpolation*>(Other);
	return StartLocation.Equals(OtherCast->StartLocation)
		&& TargetLocation.Equals(OtherCast->TargetLocation);
}

bool FRootMotionSource_MoveInterpolation::UpdateStateFrom(
	const FRootMotionSource* SourceToTakeStateFrom,
	const bool bMarkForSimulatedCatchup)
{
	if (!FRootMotionSource::UpdateStateFrom(SourceToTakeStateFrom, bMarkForSimulatedCatchup))
	{
		return false;
	}

	const FRootMotionSource_MoveInterpolation* OtherCast =
		static_cast<const FRootMotionSource_MoveInterpolation*>(SourceToTakeStateFrom);
	StartLocation = OtherCast->StartLocation;
	TargetLocation = OtherCast->TargetLocation;
	InterpolationParams = OtherCast->InterpolationParams;
	return true;
}

void FRootMotionSource_MoveInterpolation::PrepareRootMotion(
	const float SimulationTime,
	const float MovementTickTime,
	const ACharacter& Character,
	const UCharacterMovementComponent& MoveComponent)
{
	RootMotionParams.Clear();

	if (MovementTickTime <= UE_SMALL_NUMBER || MoveComponent.UpdatedComponent == nullptr)
	{
		return;
	}

	FVector CurrentTargetLocation = CombatForgeUtility::EvaluateMoveInterpolationAtTime(
		InterpolationParams,
		StartLocation,
		TargetLocation,
		GetTime() + SimulationTime);
	const FVector CurrentLocation = Character.GetActorLocation();
	if (InterpolationParams.bPreserveCurrentZ)
	{
		CurrentTargetLocation.Z = CurrentLocation.Z;
	}

	FVector Velocity = (CurrentTargetLocation - CurrentLocation) / MovementTickTime;
	if (InterpolationParams.Mode != ECombatForgeMoveInterpolationMode::Teleport
		&& !Velocity.IsNearlyZero(UE_KINDA_SMALL_NUMBER))
	{
		FVector PreviousTargetLocation = CombatForgeUtility::EvaluateMoveInterpolationAtTime(
			InterpolationParams,
			StartLocation,
			TargetLocation,
			GetTime());
		if (InterpolationParams.bPreserveCurrentZ)
		{
			PreviousTargetLocation.Z = CurrentLocation.Z;
		}

		const FVector ExpectedVelocity = (CurrentTargetLocation - PreviousTargetLocation) / MovementTickTime;
		const float ExpectedSpeed = ExpectedVelocity.Size();
		const float ErrorAllowance = 0.5f;
		if (Velocity.SizeSquared() > FMath::Square(ExpectedSpeed + ErrorAllowance))
		{
			Velocity = Velocity.GetSafeNormal() * ExpectedSpeed;
		}
	}

	RootMotionParams.Set(FTransform(Velocity));
	SetTime(GetTime() + SimulationTime);
}

UScriptStruct* FRootMotionSource_MoveInterpolation::GetScriptStruct() const
{
	return FRootMotionSource_MoveInterpolation::StaticStruct();
}

FString FRootMotionSource_MoveInterpolation::ToSimpleString() const
{
	return FString::Printf(TEXT("[ID:%u]FRootMotionSource_MoveInterpolation %s"),
		LocalID,
		*InstanceName.GetPlainNameString());
}

void FRootMotionSource_MoveInterpolation::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObject(InterpolationParams.Curve);
	FRootMotionSource::AddReferencedObjects(Collector);
}
