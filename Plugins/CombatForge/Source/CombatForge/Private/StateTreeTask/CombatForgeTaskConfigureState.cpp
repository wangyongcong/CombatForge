// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskConfigureState.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskConfigureState)

FCombatForgeTaskConfigureState::FCombatForgeTaskConfigureState() : Super()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskConfigureState::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	if (InstanceData.Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	FStateTreeStateHandle CurrentStateHandle = Transition.CurrentState;
	const FCompactStateTreeState* CurrentState = Context.GetStateFromHandle(CurrentStateHandle);
	if (CurrentState == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (CurrentState->Tag.IsValid())
	{
		UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
		CharacterState->AddStateTag(CurrentState->Tag);
		// CF_LOG(TEXT("Enter State %s"), *CurrentState->Tag.ToString());
	}

	return EStateTreeRunStatus::Succeeded;
}

void FCombatForgeTaskConfigureState::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character != nullptr)
	{
		FStateTreeStateHandle CurrentStateHandle = Transition.CurrentState;
		const FCompactStateTreeState* CurrentState = Context.GetStateFromHandle(CurrentStateHandle);
		if (CurrentState != nullptr && CurrentState->Tag.IsValid())
		{
			UCombatForgeCharacterState* CharacterState = InstanceData.Character->GetSharedCharacterState();
			CharacterState->RemoveStateTag(CurrentState->Tag);
			// CF_LOG(TEXT("Exit State %s"), *CurrentState->Tag.ToString());
		}
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}
