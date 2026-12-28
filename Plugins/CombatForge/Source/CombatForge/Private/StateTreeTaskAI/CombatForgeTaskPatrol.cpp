// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTaskAI/CombatForgeTaskPatrol.h"

#include "Components/SplineComponent.h"
#include "Framework/CombatForgeAIController.h"
#include "Framework/CombatForgeEnemyCharacter.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskPatrol)

FCombatForgeTaskPatrol::FCombatForgeTaskPatrol()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskPatrol::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);
	return StartPatrol(Context);
}

void FCombatForgeTaskPatrol::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (IsValid(InstanceData.AIController))
	{
		InstanceData.AIController->StopActiveMover(InstanceData.bStopOnExit);
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskPatrol::StartPatrol(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeEnemyCharacter* EnemyCharacter = Cast<ACombatForgeEnemyCharacter>(InstanceData.Character);
	if (EnemyCharacter == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	USplineComponent* PatrolSpline = EnemyCharacter->GetPatrolSplineComponent();
	InstanceData.AIController = Cast<ACombatForgeAIController>(EnemyCharacter->GetController());
	if (PatrolSpline == nullptr || InstanceData.AIController == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.MoveParams.SplinePath = PatrolSpline;
	return InstanceData.AIController->StartSplineMove(InstanceData.MoveParams)
		? EStateTreeRunStatus::Running
		: EStateTreeRunStatus::Failed;
}
