// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeSplineMover.h"

#include "Components/SplineComponent.h"
#include "Framework/CombatForgeAIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeSplineMover)

void UCombatForgeSplineMover::SetParams(const FCombatForgeSplineMoveParams& InParams)
{
	Params = InParams;
}

bool UCombatForgeSplineMover::Start(ACombatForgeAIController& InController)
{
	if (!Super::Start(InController) || Params.SplinePath == nullptr || Controller->GetPawn() == nullptr
		|| Controller->GetMovementGoalActor() == nullptr)
	{
		return false;
	}

	SplineLength = Params.SplinePath->GetSplineLength();
	NavigationSystem = UNavigationSystemV1::GetCurrent(Controller);
	if (SplineLength <= KINDA_SMALL_NUMBER || Params.SpringActivationDistance <= KINDA_SMALL_NUMBER
		|| NavigationSystem == nullptr)
	{
		return false;
	}

	const float ClosestDistance = Params.SplinePath->GetDistanceAlongSplineAtLocation(
		Controller->GetPawn()->GetActorLocation(), ESplineCoordinateSpace::World);
	const float SignedLookAheadDistance = Params.bReverseDirection
		? -Params.MinLookAheadDistance
		: Params.MinLookAheadDistance;
	GoalDistance = WrapGoalDistance(ClosestDistance + SignedLookAheadDistance);

	return UpdateGoal(0.0f) && RequestMoveToGoal();
}

void UCombatForgeSplineMover::Tick(float DeltaTime)
{
	if (UpdateGoal(DeltaTime) && Controller->GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		RequestMoveToGoal();
	}
}

bool UCombatForgeSplineMover::UpdateGoal(const float DeltaTime)
{
	const APawn* Pawn = Controller->GetPawn();
	AActor* MovementGoalActor = Controller->GetMovementGoalActor();
	const float DistanceToGoal = FVector::Dist(Pawn->GetActorLocation(), MovementGoalActor->GetActorLocation());
	const float Alpha = 1.0f - FMath::Clamp(DistanceToGoal / Params.SpringActivationDistance, 0.0f, 1.0f);
	const float LookAheadDistance = FMath::Lerp(Params.MinLookAheadDistance, Params.MaxLookAheadDistance, Alpha);
	const float SignedLookAheadDistance = Params.bReverseDirection ? -LookAheadDistance : LookAheadDistance;
	const float ClosestDistance = Params.SplinePath->GetDistanceAlongSplineAtLocation(
		Pawn->GetActorLocation(), ESplineCoordinateSpace::World);
	const float DesiredGoalDistance = WrapGoalDistance(ClosestDistance + SignedLookAheadDistance);

	GoalDistance = InterpGoalDistance(DesiredGoalDistance, DeltaTime);

	const FVector DesiredGoalLocation = Params.SplinePath->GetTransformAtDistanceAlongSpline(
		GoalDistance, ESplineCoordinateSpace::World, false).GetLocation();

	FNavLocation ProjectedGoalLocation;
	if (!NavigationSystem->ProjectPointToNavigation(
		DesiredGoalLocation, ProjectedGoalLocation, Params.NavProjectionExtent, nullptr, nullptr))
	{
		return false;
	}

	return MovementGoalActor->SetActorLocation(ProjectedGoalLocation.Location);
}

bool UCombatForgeSplineMover::RequestMoveToGoal() const
{
	const EPathFollowingRequestResult::Type RequestResult = Controller->MoveToActor(
		Controller->GetMovementGoalActor(), Params.AcceptanceRadius, true, true, true, nullptr, true);
	return RequestResult == EPathFollowingRequestResult::AlreadyAtGoal
		|| RequestResult == EPathFollowingRequestResult::RequestSuccessful;
}

float UCombatForgeSplineMover::InterpGoalDistance(const float DesiredGoalDistance, const float DeltaTime) const
{
	if (DeltaTime <= 0.0f)
	{
		return DesiredGoalDistance;
	}

	if (!Params.SplinePath->IsClosedLoop())
	{
		return FMath::FInterpTo(GoalDistance, DesiredGoalDistance, DeltaTime, Params.SmoothSpeed);
	}

	float WrappedDelta = DesiredGoalDistance - GoalDistance;
	const float HalfSplineLength = SplineLength * 0.5f;
	if (WrappedDelta > HalfSplineLength)
	{
		WrappedDelta -= SplineLength;
	}
	else if (WrappedDelta < -HalfSplineLength)
	{
		WrappedDelta += SplineLength;
	}

	return WrapGoalDistance(FMath::FInterpTo(
		GoalDistance,
		GoalDistance + WrappedDelta,
		DeltaTime,
		Params.SmoothSpeed));
}

float UCombatForgeSplineMover::WrapGoalDistance(const float Distance) const
{
	if (Params.SplinePath->IsClosedLoop())
	{
		float WrappedDistance = FMath::Fmod(Distance, SplineLength);
		if (WrappedDistance < 0.0f)
		{
			WrappedDistance += SplineLength;
		}
		return WrappedDistance;
	}

	return FMath::Clamp(Distance, 0.0f, SplineLength);
}
