// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskMoveTowardTarget.h"

#include "AIController.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeEnemyState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskMoveTowardTarget)

FCombatForgeTaskMoveTowardTarget::FCombatForgeTaskMoveTowardTarget()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnExitState = false;
	bShouldAffectTransitions = false;

#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = true;
#endif
}

EStateTreeRunStatus FCombatForgeTaskMoveTowardTarget::EnterState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		if (UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement())
		{
			InstanceData.bPreviousRequestedMoveUseAcceleration = MovementComponent->bRequestedMoveUseAcceleration;
			MovementComponent->bRequestedMoveUseAcceleration = true;
		}
	}
	InstanceData.bSlowDown = false;
	InstanceData.bStopped = false;

	return UpdateMove(Context, 0.0f);
}

EStateTreeRunStatus FCombatForgeTaskMoveTowardTarget::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return UpdateMove(Context, DeltaTime);
}

void FCombatForgeTaskMoveTowardTarget::ExitState(
	FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		if (UCharacterMovementComponent* MovementComponent = InstanceData.Character->GetCharacterMovement())
		{
			MovementComponent->bRequestedMoveUseAcceleration = InstanceData.bPreviousRequestedMoveUseAcceleration;
		}
		InstanceData.EnemyState->MoveInputScale = 1.0f;
	}

	if (InstanceData.bStopOnExit)
	{
		StopMove(Context);
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskMoveTowardTarget::UpdateMove(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	AActor* Target = CharacterState->LockedOnTarget.Get();
	if (Target == nullptr || InstanceData.AIController == nullptr)
	{
		StopMove(Context);
		return EStateTreeRunStatus::Failed;
	}

	const float Distance = FVector::Dist2D(Character->GetActorLocation(), Target->GetActorLocation());
	if (InstanceData.bStopped)
	{
		if (!InstanceData.bKeepRunning)
		{
			return EStateTreeRunStatus::Succeeded;
		}

		const float StopResumeDistance = InstanceData.StopDistance + InstanceData.StopResumeHysteresis;
		if (Distance < StopResumeDistance)
		{
			return EStateTreeRunStatus::Running;
		}
		InstanceData.bStopped = false;
	}
	else if (Distance <= InstanceData.StopDistance)
	{
		StopMove(Context);
		return InstanceData.bKeepRunning ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
	}

	if (InstanceData.bSlowDown)
	{
		const float ResumeMoveDistance = InstanceData.SlowDownDistance + InstanceData.SlowDownResumeHysteresis;
		if (Distance > ResumeMoveDistance)
		{
			InstanceData.bSlowDown = false;
			InstanceData.EnemyState->MoveInputScale = 1;
		}
	}
	else if (Distance <= InstanceData.SlowDownDistance)
	{
		InstanceData.bSlowDown = true;
		InstanceData.EnemyState->MoveInputScale = InstanceData.SlowSpeedScale;
	}

	const UPathFollowingComponent* PathFollowingComponent = InstanceData.AIController->GetPathFollowingComponent();
	if (PathFollowingComponent == nullptr || PathFollowingComponent->GetStatus() == EPathFollowingStatus::Idle)
	{
		StartMove(Context);
	}

	return EStateTreeRunStatus::Running;
}

bool FCombatForgeTaskMoveTowardTarget::StartMove(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	AActor* Target = InstanceData.EnemyState->LockedOnTarget.Get();

	InstanceData.AIController->StopActiveMover(false);

	const EPathFollowingRequestResult::Type Result = InstanceData.AIController->MoveToActor(
		Target,
		InstanceData.AcceptanceRadius,
		true,
		true,
		true,
		nullptr,
		true);

	return Result == EPathFollowingRequestResult::AlreadyAtGoal
		|| Result == EPathFollowingRequestResult::RequestSuccessful;
}

void FCombatForgeTaskMoveTowardTarget::StopMove(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AIController != nullptr)
	{
		InstanceData.AIController->StopMovement();
	}
	InstanceData.bStopped = true;
}
