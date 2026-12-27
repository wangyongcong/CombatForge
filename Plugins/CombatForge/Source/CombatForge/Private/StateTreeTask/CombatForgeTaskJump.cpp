// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskJump.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"
#include "GameFramework/CharacterMovementComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskJump)

FCombatForgeTaskJump::FCombatForgeTaskJump()
{
	bShouldCallTickOnlyOnEvents = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskJump::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->bIsJumping = true;

	if (bIsRootMotion)
	{
		Character->GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Flying);
	}
	else
	{
		Character->Jump();
	}

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskJump::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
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
		Character->AddMovementInput(MovementInput, 1.0f);
	}

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskJump::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		CharacterState->bIsJumping = false;
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}
