// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/StateTreeComponent.h"
#include "CombatForgeCharacterStateTree.generated.h"

/**
 * StateTree component that filters asset picker and schema context to CombatForge schema.
 */
UCLASS(Blueprintable, ClassGroup = AI, meta = (BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeCharacterStateTree : public UStateTreeComponent
{
	GENERATED_BODY()

public:
	virtual TSubclassOf<UStateTreeSchema> GetSchema() const override;

	/** Removes queued events matching Tag and returns how many were removed. */
	int32 ConsumeQueuedEventsByTag(FGameplayTag Tag);
};
