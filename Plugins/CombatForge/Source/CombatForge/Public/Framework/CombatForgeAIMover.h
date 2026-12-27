// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CombatForgeAIMover.generated.h"

class ACombatForgeAIController;

UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeAIMover : public UObject
{
	GENERATED_BODY()

public:
	virtual bool Start(ACombatForgeAIController& InController);
	virtual void Tick(float DeltaTime);
	virtual void Stop();

protected:
	UPROPERTY(Transient)
	TObjectPtr<ACombatForgeAIController> Controller;
};
