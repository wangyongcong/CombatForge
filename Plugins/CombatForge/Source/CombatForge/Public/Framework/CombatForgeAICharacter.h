// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/CombatForgeCharacter.h"
#include "CombatForgeAICharacter.generated.h"

UCLASS(BlueprintType, Blueprintable)
class COMBATFORGE_API ACombatForgeAICharacter : public ACombatForgeCharacter
{
	GENERATED_BODY()

public:
	ACombatForgeAICharacter(const FObjectInitializer& ObjectInitializer);
	virtual void NotifyControllerChanged() override;
	virtual UStateTreeComponent* GetStateTreeComponent() const override;

protected:
	TWeakObjectPtr<UStateTreeComponent> StateTree;
};
