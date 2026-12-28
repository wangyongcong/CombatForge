// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskCrouch.h"

#include "Framework/CombatForgeCharacter.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskCrouch)

FCombatForgeTaskCrouch::FCombatForgeTaskCrouch()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskCrouch::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	Character->SetCharacterStateCrouching(true);

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskCrouch::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::ExitState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return;
	}

	Character->SetCharacterStateCrouching(false);
}
