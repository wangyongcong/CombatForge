// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTree/CombatForgeCharacterStateTree.h"

#include "StateTree/CombatForgeCharacterSchema.h"
#include "StateTreeEvents.h"

TSubclassOf<UStateTreeSchema> UCombatForgeCharacterStateTree::GetSchema() const
{
	return UCombatForgeCharacterSchema::StaticClass();
}

int32 UCombatForgeCharacterStateTree::ConsumeQueuedEventsByTag(const FGameplayTag Tag)
{
	if (!Tag.IsValid())
	{
		return 0;
	}

	int32 ConsumedCount = 0;
	InstanceData.GetMutableEventQueue().ForEachEvent(
		[Tag, &ConsumedCount](const FStateTreeSharedEvent& Event)
		{
			if (Event.IsValid() && Event->Tag.MatchesTagExact(Tag))
			{
				++ConsumedCount;
				return EStateTreeLoopEvents::Consume;
			}

			return EStateTreeLoopEvents::Next;
		});

	return ConsumedCount;
}
