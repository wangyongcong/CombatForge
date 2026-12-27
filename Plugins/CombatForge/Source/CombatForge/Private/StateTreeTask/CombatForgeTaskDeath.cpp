// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskDeath.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskDeath)

FCombatForgeTaskDeath::FCombatForgeTaskDeath()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskDeath::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState())
	{
		if (!CharacterState->bIsDeath)
		{
			CharacterState->bIsDeath = true;
			Character->NotifyDeath();
		}
	}

	if (bCancelActiveAbilities)
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
		{
			AbilitySystemComponent->CancelAllAbilities();
		}
	}

	if (bStopMovement)
	{
		if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
		{
			MovementComponent->StopMovementImmediately();
			if (bDisableMovement)
			{
				MovementComponent->DisableMovement();
			}
		}
	}

	if (bClearLockOn)
	{
		Character->SetLockOnMovementMode(false);
	}

	if (bDisableActorCollision)
	{
		Character->SetActorEnableCollision(false);
	}

	return EStateTreeRunStatus::Running;
}
