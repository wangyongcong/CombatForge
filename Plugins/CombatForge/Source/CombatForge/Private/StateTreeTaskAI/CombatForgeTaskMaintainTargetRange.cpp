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

	const float MinDistance = FMath::Min(InstanceData.MinDistance, InstanceData.MaxDistance);
	const float MaxDistance = FMath::Max(InstanceData.MinDistance, InstanceData.MaxDistance);
	const FVector ToTarget = Target.GetActorLocation() - Character.GetActorLocation();
	const float Distance = ToTarget.Size2D();

	FVector DirectionToTarget = ToTarget.GetSafeNormal2D();
	if (DirectionToTarget.IsNearlyZero())
	{
		DirectionToTarget = Character.GetActorForwardVector().GetSafeNormal2D();
	}

	if (Distance < MinDistance)
	{
		float MoveInputScale = FMath::Max(InstanceData.BackwardInputSpeed, 0.0f);
		if (InstanceData.bScaleBackwardSpeedByDistance)
		{
			float DistanceScale = MinDistance > UE_KINDA_SMALL_NUMBER
				? (MinDistance - Distance) / (MinDistance * InstanceData.BackwardAcceleration)
				: 0.0f;
			MoveInputScale *= FMath::Clamp(DistanceScale, 0.0f, 1.0f);
		}
		SetMoveInputScale(Context, MoveInputScale);
		if (!UpdateRangeGoal(Context, *MovementGoalActor, Target, DirectionToTarget, DeltaTime))
		{
			SetMoveInputScale(Context, 0.0f);
			InstanceData.AIController->StopMovement();
			return EStateTreeRunStatus::Running;
		}

		if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Idle
			|| PathFollowingComponent->GetMoveGoal() != MovementGoalActor)
		{
			return StartRetreat(Context, *MovementGoalActor) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
		}

		return EStateTreeRunStatus::Running;
	}

	if (Distance > MaxDistance)
	{
		float MoveInputScale = FMath::Max(InstanceData.ForwardInputSpeed, 0.0f);
		if (InstanceData.bScaleBackwardSpeedByDistance)
		{
			float DistanceScale = MaxDistance > UE_KINDA_SMALL_NUMBER
				? (Distance - MaxDistance) / (MaxDistance * InstanceData.BackwardAcceleration)
				: 1.0f;
			MoveInputScale *= FMath::Clamp(DistanceScale, 0.0f, 1.0f);
		}
		SetMoveInputScale(Context, MoveInputScale);
		if (!UpdateRangeGoal(Context, *MovementGoalActor, Target, DirectionToTarget, DeltaTime))
		{
			SetMoveInputScale(Context, 0.0f);
			InstanceData.AIController->StopMovement();
			return EStateTreeRunStatus::Running;
		}

		if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Idle
			|| PathFollowingComponent->GetMoveGoal() != MovementGoalActor)
		{
			return StartApproach(Context, *MovementGoalActor) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
		}

		return EStateTreeRunStatus::Running;
	}

	SetMoveInputScale(Context, 0.0f);
	InstanceData.AIController->StopMovement();
	return InstanceData.bKeepRunning ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

bool FCombatForgeTaskMaintainTargetRange::StartApproach(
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

bool FCombatForgeTaskMaintainTargetRange::StartRetreat(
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

bool FCombatForgeTaskMaintainTargetRange::UpdateRangeGoal(
	FStateTreeExecutionContext& Context,
	AActor& MovementGoalActor,
	AActor& Target,
	const FVector& DirectionToTarget,
	float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const float GoalDistance = FMath::Max(InstanceData.MinDistance, InstanceData.MaxDistance);
	const FVector CharacterLocation = InstanceData.Character->GetActorLocation();
	const float Distance = FVector::Dist2D(CharacterLocation, Target.GetActorLocation());
	const FVector DesiredGoalLocation = CharacterLocation + DirectionToTarget * (Distance - GoalDistance);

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

	return SetMovementGoalLocation(Context, MovementGoalActor, ProjectedGoalLocation.Location, DeltaTime);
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

void FCombatForgeTaskMaintainTargetRange::SetMoveInputScale(
	FStateTreeExecutionContext& Context,
	const float MoveInputScale) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.EnemyState->MoveInputScale = FMath::Clamp(
		MoveInputScale,
		0.0f,
		FMath::Max(InstanceData.MaxInputSpeed, 0.0f));
}
