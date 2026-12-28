// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskMaintainTargetRange.h"

#include "AIController.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeEnemyState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskMaintainTargetRange)

FCombatForgeTaskMaintainTargetRange::FCombatForgeTaskMaintainTargetRange()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = true;
#endif
}

EStateTreeRunStatus FCombatForgeTaskMaintainTargetRange::EnterState(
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
	InstanceData.bHasMovementGoalLocation = false;

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskMaintainTargetRange::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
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
		InstanceData.AIController->StopMovement();
		return EStateTreeRunStatus::Failed;
	}

	return UpdateMove(Context, *Character, *Target, DeltaTime);
}

void FCombatForgeTaskMaintainTargetRange::ExitState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement();
	MovementComponent->bRequestedMoveUseAcceleration = InstanceData.bPreviousRequestedMoveUseAcceleration;
	InstanceData.EnemyState->MoveInputScale = 1.0f;

	if (InstanceData.bStopOnExit)
	{
		InstanceData.AIController->StopMovement();
	}

	FCombatForgeTaskStrafe::ExitState(Context, Transition);
}

float FCombatForgeTaskMaintainTargetRangeInstanceData::CalculateMoveInputScale(float Distance, float& OutGoalDistance) const
{
	OutGoalDistance = FMath::Clamp(Distance, FMath::Min(MinDistance, MaxDistance), FMath::Max(MinDistance, MaxDistance));
	if (Distance == OutGoalDistance)
	{
		return 0.0f;
	}

	const bool bApproach = Distance > OutGoalDistance;
	float Scale = bApproach ? ForwardInputSpeed : BackwardInputSpeed;
	if (bApproach ? bScaleForwardSpeedByDistance : bScaleBackwardSpeedByDistance)
	{
		const float RampDistance = OutGoalDistance * (bApproach ? ForwardAcceleration : BackwardAcceleration);
		if (RampDistance > UE_KINDA_SMALL_NUMBER)
		{
			Scale *= FMath::Min(FMath::Abs(Distance - OutGoalDistance) / RampDistance, 1.0f);
		}
	}
	return FMath::Clamp(Scale, 0.0f, FMath::Max(MaxInputSpeed, 0.0f));
}

EStateTreeRunStatus FCombatForgeTaskMaintainTargetRange::UpdateMove(
	FStateTreeExecutionContext& Context,
	ACombatForgeCharacter& Character,
	AActor& Target,
	float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.NavigationSystem == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UPathFollowingComponent* PathFollowingComponent = InstanceData.AIController->GetPathFollowingComponent();
	if (PathFollowingComponent == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	AActor* MovementGoalActor = InstanceData.AIController->GetMovementGoalActor();
	if (MovementGoalActor == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	const FVector CharacterLocation = Character.GetActorLocation();
	const FVector ToTarget = Target.GetActorLocation() - CharacterLocation;
	const float Distance = ToTarget.Size2D();
	float GoalDistance;
	InstanceData.EnemyState->MoveInputScale = InstanceData.CalculateMoveInputScale(Distance, GoalDistance);
	if (Distance == GoalDistance)
	{
		InstanceData.AIController->StopMovement();
		return InstanceData.bKeepRunning ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
	}

	FVector DirectionToTarget = ToTarget.GetSafeNormal2D();
	if (DirectionToTarget.IsNearlyZero())
	{
		DirectionToTarget = Character.GetActorForwardVector().GetSafeNormal2D();
	}

	const FVector DesiredGoalLocation = CharacterLocation + DirectionToTarget * (Distance - GoalDistance);
	FNavLocation ProjectedGoalLocation;
	if (!InstanceData.NavigationSystem->ProjectPointToNavigation(
			DesiredGoalLocation, ProjectedGoalLocation, InstanceData.NavProjectionExtent, nullptr, nullptr)
		|| !SetMovementGoalLocation(Context, *MovementGoalActor, ProjectedGoalLocation.Location, DeltaTime))
	{
		InstanceData.EnemyState->MoveInputScale = 0.0f;
		InstanceData.AIController->StopMovement();
		return EStateTreeRunStatus::Running;
	}

	if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Idle
		|| PathFollowingComponent->GetMoveGoal() != MovementGoalActor)
	{
		return StartRangeMove(Context, *MovementGoalActor) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
	}

	return EStateTreeRunStatus::Running;
}

bool FCombatForgeTaskMaintainTargetRange::StartRangeMove(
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

	return Result == EPathFollowingRequestResult::AlreadyAtGoal
		|| Result == EPathFollowingRequestResult::RequestSuccessful;
}

bool FCombatForgeTaskMaintainTargetRange::SetMovementGoalLocation(
	FStateTreeExecutionContext& Context,
	AActor& MovementGoalActor,
	const FVector& DesiredLocation,
	float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	FVector NewLocation = DesiredLocation;
	if (InstanceData.bHasMovementGoalLocation && DeltaTime > 0.0f && InstanceData.MovementGoalInterpSpeed > 0.0f)
	{
		NewLocation = FMath::VInterpTo(
			MovementGoalActor.GetActorLocation(),
			DesiredLocation,
			DeltaTime,
			InstanceData.MovementGoalInterpSpeed);
	}

	InstanceData.bHasMovementGoalLocation = true;
	return MovementGoalActor.SetActorLocation(NewLocation);
}
