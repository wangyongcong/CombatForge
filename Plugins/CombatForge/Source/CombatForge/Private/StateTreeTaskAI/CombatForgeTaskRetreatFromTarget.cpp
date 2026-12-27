// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskRetreatFromTarget.h"

#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeEnemyState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskRetreatFromTarget)

FCombatForgeTaskRetreatFromTarget::FCombatForgeTaskRetreatFromTarget()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = true;
#endif
}

EStateTreeRunStatus FCombatForgeTaskRetreatFromTarget::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const EStateTreeRunStatus StrafeStatus = FCombatForgeTaskStrafe::EnterState(Context, Transition);
	if (StrafeStatus == EStateTreeRunStatus::Failed)
	{
		return StrafeStatus;
	}

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement();
	InstanceData.bPreviousRequestedMoveUseAcceleration = MovementComponent->bRequestedMoveUseAcceleration;
	MovementComponent->bRequestedMoveUseAcceleration = false;
	InstanceData.NavigationSystem = UNavigationSystemV1::GetCurrent(InstanceData.Character);

	return UpdateMove(Context);
}

EStateTreeRunStatus FCombatForgeTaskRetreatFromTarget::Tick(
	FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const EStateTreeRunStatus StrafeStatus = FCombatForgeTaskStrafe::Tick(Context, DeltaTime);
	if (StrafeStatus == EStateTreeRunStatus::Failed)
	{
		return StrafeStatus;
	}

	return UpdateMove(Context);
}

void FCombatForgeTaskRetreatFromTarget::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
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

EStateTreeRunStatus FCombatForgeTaskRetreatFromTarget::UpdateMove(
	FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.NavigationSystem == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	ACombatForgeCharacter* Character = InstanceData.Character;
	AActor* Target = Character->GetSharedCharacterState()->LockedOnTarget.Get();
	if (Target == nullptr)
	{
		InstanceData.AIController->StopMovement();
		return EStateTreeRunStatus::Failed;
	}

	const FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
	const float Distance = ToTarget.Size2D();
	if (Distance >= InstanceData.FarDistance)
	{
		InstanceData.EnemyState->MoveInputScale = 0.0f;
		InstanceData.AIController->StopMovement();
		return InstanceData.bKeepRunning ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
	}

	AActor* MovementGoalActor = InstanceData.AIController->GetMovementGoalActor();
	UPathFollowingComponent* PathFollowingComponent = InstanceData.AIController->GetPathFollowingComponent();
	if (MovementGoalActor == nullptr || PathFollowingComponent == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	FVector DirectionToTarget = ToTarget.GetSafeNormal2D();
	if (DirectionToTarget.IsNearlyZero())
	{
		DirectionToTarget = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	InstanceData.EnemyState->MoveInputScale = InstanceData.MoveInputSpeed;
	if (!UpdateRetreatGoal(Context, *MovementGoalActor, *Target, DirectionToTarget))
	{
		InstanceData.EnemyState->MoveInputScale = 0.0f;
		InstanceData.AIController->StopMovement();
		return EStateTreeRunStatus::Failed;
	}

	if (PathFollowingComponent->GetStatus() == EPathFollowingStatus::Idle
		|| PathFollowingComponent->GetMoveGoal() != MovementGoalActor)
	{
		return StartRetreat(Context, *MovementGoalActor);
	}

	return EStateTreeRunStatus::Running;
}

bool FCombatForgeTaskRetreatFromTarget::UpdateRetreatGoal(
	FStateTreeExecutionContext& Context, AActor& MovementGoalActor, AActor& Target,
	const FVector& DirectionToTarget) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const float GoalDistance = InstanceData.FarDistance + InstanceData.AcceptanceRadius;
	const FVector CharacterLocation = InstanceData.Character->GetActorLocation();
	const float Distance = FVector::Dist2D(CharacterLocation, Target.GetActorLocation());
	const FVector DesiredLocation = CharacterLocation + DirectionToTarget * (Distance - GoalDistance);

	FNavLocation ProjectedLocation;
	if (!InstanceData.NavigationSystem->ProjectPointToNavigation(
		DesiredLocation, ProjectedLocation, InstanceData.NavProjectionExtent, nullptr, nullptr))
	{
		return false;
	}

	return MovementGoalActor.SetActorLocation(ProjectedLocation.Location);
}

EStateTreeRunStatus FCombatForgeTaskRetreatFromTarget::StartRetreat(
	FStateTreeExecutionContext& Context, AActor& MovementGoalActor) const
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

	if (Result == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		return InstanceData.bKeepRunning ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
	}

	return Result == EPathFollowingRequestResult::RequestSuccessful
		? EStateTreeRunStatus::Running
		: EStateTreeRunStatus::Failed;
}
