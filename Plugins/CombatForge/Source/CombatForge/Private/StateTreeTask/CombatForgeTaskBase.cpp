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
		FInstanceDataType& Data = Context.GetInstanceData(*this);
		if (ensureMsgf(Data.Character, TEXT("CombatForge task declares event handlers but has no Character. Check the StateTree context binding.")))
		{
			UCombatForgeCharacterState* State = Data.Character->GetSharedCharacterState();
			Data.HandlerOwner = State;
			Data.HandlerHandles.Reserve(EventHandlers.Num());
			for (const FInstancedStruct& Handler : EventHandlers)
			{
				const FDelegateHandle Handle = State->EventHandlerQueue.RegisterEventHandler(Handler);
				if (Handle.IsValid())
				{
					Data.HandlerHandles.Add(Handle);
				}
			}
		}
	}

	return FStateTreeTaskCommonBase::EnterState(Context, Transition);
}

void FCombatForgeTaskBase::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (!EventHandlers.IsEmpty())
	{
		FInstanceDataType& Data = Context.GetInstanceData(*this);
		if (UCombatForgeCharacterState* State = Data.HandlerOwner.Get())
		{
			for (FDelegateHandle Handle : Data.HandlerHandles)
			{
				State->EventHandlerQueue.UnregisterEventHandler(Handle);
			}
		}
		Data.HandlerHandles.Reset();
		Data.HandlerOwner.Reset();
	}

	FStateTreeTaskCommonBase::ExitState(Context, Transition);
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
