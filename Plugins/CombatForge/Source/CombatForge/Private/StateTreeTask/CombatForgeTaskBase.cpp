// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskBase.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTree/CombatForgeEventHandler.h"
#include "StateTreeExecutionContext.h"
#include "Input/CombatForgeInputComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskBase)

EStateTreeRunStatus FCombatForgeTaskBase::EnterState(FStateTreeExecutionContext& Context,
                                                     const FStateTreeTransitionResult& Transition) const
{
	if (!EventHandlers.IsEmpty())
	{
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
		RegisterEventHandlers(InstanceData.Character);
	}

	return FStateTreeTaskCommonBase::EnterState(Context, Transition);
}

void FCombatForgeTaskBase::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (!EventHandlers.IsEmpty())
	{
		FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
		UnregisterEventHandlers(InstanceData.Character);
	}

	FStateTreeTaskCommonBase::ExitState(Context, Transition);
}

void FCombatForgeTaskBase::RegisterEventHandlers(ACombatForgeCharacter* Character) const
{
	if (!ensureMsgf(Character != nullptr,
		TEXT("CombatForge task declares event handlers but has no Character. Check the StateTree context binding.")))
	{
		return;
	}

	// An unresolved entry is skipped so the remaining handlers still register, and so that
	// Unregister skips the same entries and the two stay balanced over the array.
	FCombatForgeEventHandlerQueue& HandlerQueue = Character->GetSharedCharacterState()->EventHandlerQueue;
	for (const FInstancedStruct& HandlerData : EventHandlers)
	{
		const FCombatForgeEventHandler* Handler = HandlerData.GetPtr<FCombatForgeEventHandler>();
		if (!ensureMsgf(Handler != nullptr,
			TEXT("CombatForge task has an event handler entry with no type selected.")))
		{
			continue;
		}

		HandlerQueue.RegisterEventHandler(*Handler);
	}
}

void FCombatForgeTaskBase::UnregisterEventHandlers(ACombatForgeCharacter* Character) const
{
	if (Character == nullptr)
	{
		// Mirrors a registration that was already skipped; RegisterEventHandlers reported it.
		return;
	}

	FCombatForgeEventHandlerQueue& HandlerQueue = Character->GetSharedCharacterState()->EventHandlerQueue;
	for (const FInstancedStruct& HandlerData : EventHandlers)
	{
		if (const FCombatForgeEventHandler* Handler = HandlerData.GetPtr<FCombatForgeEventHandler>())
		{
			HandlerQueue.UnregisterEventHandler(*Handler);
		}
	}
}

void FCombatForgeTaskBase::ForEachCombatEvent(FStateTreeExecutionContext& Context, ACombatForgeCharacter* Character,
	TFunctionRef<EStateTreeLoopEvents(const FStateTreeSharedEvent&)> Process)
{
	Context.ForEachEvent([Character, Process](const FStateTreeSharedEvent& Event)
	{
		const FCombatForgeInputEvent* Command = Event->Payload.GetPtr<FCombatForgeInputEvent>();
		if (!Command)
		{
			return Process(Event);
		}

		UCombatForgeInputComponent* Input = Character->GetCombatInput();
		if (!Input || !Input->IsPending(*Command))
		{
			return EStateTreeLoopEvents::Consume;
		}

		const EStateTreeLoopEvents Result = Process(Event);
		if (Result == EStateTreeLoopEvents::Consume)
		{
			Input->ConsumePendingInput(Command->InputId);
		}
		return Result;
	});
}
