// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatForgeTargetableInterface.generated.h"

UINTERFACE(BlueprintType)
class COMBATFORGE_API UCombatForgeTargetableInterface : public UInterface
{
	GENERATED_BODY()
};

class COMBATFORGE_API ICombatForgeTargetableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "CombatForge|Targeting")
	bool CanBeTargetedBy(const AActor* SourceActor) const;
};
