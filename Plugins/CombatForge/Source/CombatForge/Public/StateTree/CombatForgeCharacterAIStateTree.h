// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/StateTreeAIComponent.h"
#include "CombatForgeCharacterAIStateTree.generated.h"

/**
 * StateTree AI component that filters asset picker and schema context to CombatForge AI schema.
 */
UCLASS(Blueprintable, ClassGroup = AI, meta = (BlueprintSpawnableComponent))
class COMBATFORGE_API UCombatForgeCharacterAIStateTree : public UStateTreeAIComponent
{
	GENERATED_BODY()

public:
	virtual TSubclassOf<UStateTreeSchema> GetSchema() const override;
};
