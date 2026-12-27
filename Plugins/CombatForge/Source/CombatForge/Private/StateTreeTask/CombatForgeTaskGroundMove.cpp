// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskGroundMove.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskGroundMove)

FCombatForgeTaskGroundMove::FCombatForgeTaskGroundMove()
{
	bShouldCallTickOnlyOnEvents = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskGroundMove::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}
	UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
	CharacterState->bIsMoving = true;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskGroundMove::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	auto CharacterState = InstanceData.Character->GetSharedCharacterState();
	if (CharacterState->bHasMovementInput)
	{
		FVector MovementInput(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f);
		InstanceData.Character->AddMovementInput(MovementInput, SpeedScaled);
	}

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskGroundMove::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
		CharacterState->bIsMoving = false;
	}
	FCombatForgeTaskBase::ExitState(Context, Transition);
}
