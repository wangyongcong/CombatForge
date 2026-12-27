// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTree/CombatForgeCharacterAIStateTree.h"

#include "StateTree/CombatForgeCharacterAISchema.h"

TSubclassOf<UStateTreeSchema> UCombatForgeCharacterAIStateTree::GetSchema() const
{
	return UCombatForgeCharacterAISchema::StaticClass();
}
