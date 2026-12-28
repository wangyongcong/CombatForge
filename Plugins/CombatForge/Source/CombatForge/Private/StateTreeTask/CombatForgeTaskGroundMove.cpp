// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskGroundMove.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskGroundMove)

FCombatForgeTaskGroundMove::FCombatForgeTaskGroundMove()
{
	bShouldCallTick = true;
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

	ApplyMovement(*InstanceData.Character, SpeedScaled, true);
	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskGroundMove::ApplyMovement(ACombatForgeCharacter& Character, float InputScale, bool bAllowSprint)
{
	const UCombatForgeCharacterState& State = Character.GetCharacterState();
	Character.ApplyGaitRequest(State.RequestedGait, bAllowSprint);
	if (State.bHasMovementInput)
	{
		const FVector2D Input = State.bIsSprinting ? State.MovementInput.GetSafeNormal() : State.MovementInput;
		Character.AddMovementInput(FVector(Input, 0.0), InputScale);
	}
}

void FCombatForgeTaskGroundMove::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
		InstanceData.Character->ApplyGaitRequest(ECombatForgeGait::Run, false);
		CharacterState->bIsMoving = false;
	}
	FCombatForgeTaskBase::ExitState(Context, Transition);
}
