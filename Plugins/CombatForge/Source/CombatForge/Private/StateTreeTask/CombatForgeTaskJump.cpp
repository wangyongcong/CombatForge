// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskJump.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"
#include "GameFramework/CharacterMovementComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskJump)

FCombatForgeTaskJump::FCombatForgeTaskJump()
{
	bShouldCallTick = true;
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
		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		InstanceData.PreviousMode = Movement->MovementMode;
		InstanceData.PreviousCustomMode = Movement->CustomMovementMode;
		Movement->SetMovementMode(MOVE_Flying);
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

		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		if (bIsRootMotion && Movement->MovementMode == MOVE_Flying)
		{
			if (InstanceData.PreviousMode == MOVE_Walking && Movement->DefaultLandMovementMode == MOVE_Walking)
			{
				// Let Character Movement fall without losing vertical speed if the jump ended above ground.
				Movement->SetDefaultMovementMode();
			}
			else
			{
				Movement->SetMovementMode(InstanceData.PreviousMode, InstanceData.PreviousCustomMode);
			}
		}
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}
