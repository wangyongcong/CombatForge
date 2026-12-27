// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskProcessEvent.h"

#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskProcessEvent)

FCombatForgeTaskProcessEvent::FCombatForgeTaskProcessEvent()
{
	bShouldCallTickOnlyOnEvents = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskProcessEvent::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	ForEachCombatEvent(Context, Character, [Character, CharacterState](const FStateTreeSharedEvent& Event) -> EStateTreeLoopEvents
	{
		// ProcessEvent only writes bConsumedEvent when the tag has handlers registered.
		bool bConsumedEvent = false;
		if (CharacterState->EventHandlerQueue.ProcessEvent(Character, Event, bConsumedEvent) && bConsumedEvent)
		{
			return EStateTreeLoopEvents::Consume;
		}

		return EStateTreeLoopEvents::Next;
	});

	return EStateTreeRunStatus::Running;
}
