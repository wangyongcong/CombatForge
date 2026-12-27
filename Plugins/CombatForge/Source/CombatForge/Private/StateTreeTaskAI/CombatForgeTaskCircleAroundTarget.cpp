// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskCircleAroundTarget.h"

#include "AIController.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeEnemyState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskCircleAroundTarget)

FCombatForgeTaskCircleAroundTarget::FCombatForgeTaskCircleAroundTarget()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskCircleAroundTarget::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	const EStateTreeRunStatus StrafeStatus = FCombatForgeTaskStrafe::EnterState(Context, Transition);
	if (StrafeStatus == EStateTreeRunStatus::Failed)
	{
		return StrafeStatus;
	}

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement();
	InstanceData.bPreviousRequestedMoveUseAcceleration = MovementComponent->bRequestedMoveUseAcceleration;
	MovementComponent->bRequestedMoveUseAcceleration = true;

	InstanceData.NavigationSystem = UNavigationSystemV1::GetCurrent(InstanceData.Character);
	InstanceData.bHasCircleDestination = false;
	InstanceData.bHasStartedCircleMove = false;
	InstanceData.bIsStaying = false;
	InstanceData.StayTimeRemaining = 0.0f;

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskCircleAroundTarget::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	const EStateTreeRunStatus StrafeStatus = FCombatForgeTaskStrafe::Tick(Context, DeltaTime);
	if (StrafeStatus == EStateTreeRunStatus::Failed)
	{
		return StrafeStatus;
	}

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	AActor* Target = CharacterState->LockedOnTarget.Get();
	if (Target == nullptr)
	{
		StopMove(Context);
		return EStateTreeRunStatus::Failed;
	}

	return UpdateMove(Context, *Character, *Target, DeltaTime);
}

void FCombatForgeTaskCircleAroundTarget::ExitState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement();
	MovementComponent->bRequestedMoveUseAcceleration = InstanceData.bPreviousRequestedMoveUseAcceleration;
	ResetMoveInputScale(Context);

	if (InstanceData.bStopOnExit)
	{
		StopMove(Context);
	}

	FCombatForgeTaskStrafe::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskCircleAroundTarget::UpdateMove(
	FStateTreeExecutionContext& Context,
	ACombatForgeCharacter& Character,
	AActor& Target,
	float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UPathFollowingComponent* PathFollowingComponent = InstanceData.AIController->GetPathFollowingComponent();
	AActor* MovementGoalActor = InstanceData.AIController->GetMovementGoalActor();

	FVector CurrentDirection = Character.GetActorLocation() - Target.GetActorLocation();
	CurrentDirection.Z = 0.0f;
	CurrentDirection = CurrentDirection.GetSafeNormal();
	if (CurrentDirection.IsNearlyZero())
	{
		CurrentDirection = -Target.GetActorForwardVector().GetSafeNormal2D();
	}
	if (CurrentDirection.IsNearlyZero())
	{
		CurrentDirection = -Character.GetActorForwardVector().GetSafeNormal2D();
	}
	if (CurrentDirection.IsNearlyZero())
	{
		SetMoveInputScale(Context, 0.0f);
		StopMove(Context);
		return EStateTreeRunStatus::Running;
	}

	if (InstanceData.bIsStaying)
	{
		InstanceData.StayTimeRemaining = FMath::Max(InstanceData.StayTimeRemaining - DeltaTime, 0.0f);
		SetMoveInputScale(Context, 0.0f);
		if (InstanceData.StayTimeRemaining > 0.0f)
		{
			return EStateTreeRunStatus::Running;
		}

		InstanceData.bIsStaying = false;
		InstanceData.bHasCircleDestination = false;
		InstanceData.bHasStartedCircleMove = false;
	}

	if (InstanceData.bHasCircleDestination
		&& InstanceData.bHasStartedCircleMove
		&& PathFollowingComponent->GetStatus() != EPathFollowingStatus::Moving)
	{
		InstanceData.bHasCircleDestination = false;
		InstanceData.bHasStartedCircleMove = false;
		InstanceData.bIsStaying = true;
		InstanceData.StayTimeRemaining = FMath::FRandRange(0.0f, FMath::Max(InstanceData.StaySeconds, 0.0f));
		SetMoveInputScale(Context, 0.0f);
		StopMove(Context);
		return EStateTreeRunStatus::Running;
	}

	if (!InstanceData.bHasCircleDestination
		&& !SetCircleDestination(Context, *MovementGoalActor, Target, CurrentDirection))
	{
		SetMoveInputScale(Context, 0.0f);
		StopMove(Context);
		return EStateTreeRunStatus::Running;
	}

	SetMoveInputScale(Context, InstanceData.CircleInputSpeed);
	if (!InstanceData.bHasStartedCircleMove
		|| PathFollowingComponent->GetStatus() != EPathFollowingStatus::Moving
		|| PathFollowingComponent->GetMoveGoal() != MovementGoalActor)
	{
		return StartCircle(Context, *MovementGoalActor) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
	}

	return EStateTreeRunStatus::Running;
}

bool FCombatForgeTaskCircleAroundTarget::StartCircle(
	FStateTreeExecutionContext& Context,
	AActor& MovementGoalActor) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.AIController->StopActiveMover(false);

	const EPathFollowingRequestResult::Type Result = InstanceData.AIController->MoveToActor(
		&MovementGoalActor,
		InstanceData.AcceptanceRadius,
		true,
		true,
		true,
		nullptr,
		true);

	const bool bMoveStarted = Result == EPathFollowingRequestResult::AlreadyAtGoal
		|| Result == EPathFollowingRequestResult::RequestSuccessful;
	InstanceData.bHasStartedCircleMove = bMoveStarted;
	return bMoveStarted;
}

bool FCombatForgeTaskCircleAroundTarget::SetCircleDestination(
	FStateTreeExecutionContext& Context,
	AActor& MovementGoalActor,
	AActor& Target,
	const FVector& CurrentDirection) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	const FVector StartDirection = CurrentDirection.GetSafeNormal2D();
	if (StartDirection.IsNearlyZero())
	{
		return false;
	}

	const float DirectionSign = FMath::RandBool() ? 1.0f : -1.0f;
	const float MinAngle = FMath::Min(
		InstanceData.MinAngularDisplacementDegrees,
		InstanceData.MaxAngularDisplacementDegrees);
	const float MaxAngle = FMath::Max(
		InstanceData.MinAngularDisplacementDegrees,
		InstanceData.MaxAngularDisplacementDegrees);
	const float StepAngleDegrees = DirectionSign * FMath::FRandRange(MinAngle, MaxAngle);
	const float StepAngleRadians = FMath::DegreesToRadians(StepAngleDegrees);
	const FVector PositiveTangent = FVector::CrossProduct(FVector::UpVector, StartDirection).GetSafeNormal2D();
	const FVector GoalDirection = (StartDirection * FMath::Cos(StepAngleRadians)
		+ PositiveTangent * FMath::Sin(StepAngleRadians)).GetSafeNormal2D();
	if (GoalDirection.IsNearlyZero())
	{
		return false;
	}

	const FVector DesiredGoalLocation = Target.GetActorLocation()
		+ GoalDirection * FMath::Max(InstanceData.CirclingDistance, 0.0f);

	FNavLocation ProjectedGoalLocation;
	if (!InstanceData.NavigationSystem->ProjectPointToNavigation(
		DesiredGoalLocation,
		ProjectedGoalLocation,
		InstanceData.NavProjectionExtent,
		nullptr,
		nullptr))
	{
		return false;
	}

	InstanceData.bHasCircleDestination = SetMovementGoalLocation(MovementGoalActor, ProjectedGoalLocation.Location);
	InstanceData.bHasStartedCircleMove = false;
	return InstanceData.bHasCircleDestination;
}

bool FCombatForgeTaskCircleAroundTarget::SetMovementGoalLocation(
	AActor& MovementGoalActor,
	const FVector& DesiredLocation) const
{
	return MovementGoalActor.SetActorLocation(DesiredLocation);
}

void FCombatForgeTaskCircleAroundTarget::SetMoveInputScale(
	FStateTreeExecutionContext& Context,
	const float MoveInputScale) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.EnemyState->MoveInputScale = FMath::Max(MoveInputScale, 0.0f);
}

void FCombatForgeTaskCircleAroundTarget::ResetMoveInputScale(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.EnemyState->MoveInputScale = 1.0f;
}

void FCombatForgeTaskCircleAroundTarget::StopMove(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.AIController->StopMovement();
}
