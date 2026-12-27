// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskAirMove.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskAirMove)

FCombatForgeTaskAirMove::FCombatForgeTaskAirMove()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskAirMove::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
	CharacterState->bIsMoving = true;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskAirMove::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (CharacterState->bHasMovementInput)
	{
		const FVector MovementInput(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f);
		Character->AddMovementInput(MovementInput, SpeedScaled);
	}

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskAirMove::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		if (InstanceData.Character != nullptr)
		{
			UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
			CharacterState->bIsMoving = false;
		}
	}
	FCombatForgeTaskBase::ExitState(Context, Transition);
}
