// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskAttack.h"

#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskAttack)

FCombatForgeTaskAttack::FCombatForgeTaskAttack()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskAttack::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	// The input and transition windows are owned by their anim notifies and reference counted, so
	// clearing them here would close a window an overlapping montage still holds open.
	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->bInputAccepted = false;

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskAttack::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)Context;

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	auto& AttackInputQueue = CharacterState->InputBuffer;
	if (CharacterState->HasStateTag(CombatForgeTags::CombatForge_State_TransitionWindow))
	{
		FGameplayTag PendingInput;
		while (AttackInputQueue.Dequeue(PendingInput))
		{
			if (TryActivateChainAttack(Character, PendingInput))
			{
				CharacterState->bInputAccepted = true;
				break;
			}
		}
	}
	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskAttack::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::ExitState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		if (!CharacterState->bInputAccepted)
		{
			CharacterState->InputBuffer.Empty();
		}
		else
		{
			CharacterState->bInputAccepted = false;
		}
	}
}

bool FCombatForgeTaskAttack::TryActivateChainAttack(ACombatForgeCharacter* Character, FGameplayTag Event) const
{
	for (int i = 0; i < NextChainedAttack.Num(); i++)
	{
		if (NextChainedAttack[i].EventTag == Event)
		{
			if (!NextChainedAttack[i].AbilityTag.IsValid()) continue;
			UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
			if (AbilitySystemComponent != nullptr)
			{
				FGameplayTagContainer AbilityTags;
				AbilityTags.AddTag(NextChainedAttack[i].AbilityTag);
				return AbilitySystemComponent->TryActivateAbilitiesByTag(AbilityTags);
			}
		}
	}
	return false;
}
