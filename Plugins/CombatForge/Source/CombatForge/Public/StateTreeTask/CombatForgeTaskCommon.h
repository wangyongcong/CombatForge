// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskCommon.generated.h"

class ACombatForgeCharacter;
class ACombatForgeAIController;
class UCombatForgeCharacterState;
class UCombatForgeEnemyState;

USTRUCT()
struct FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<ACombatForgeCharacter> Character = nullptr;

	TWeakObjectPtr<UCombatForgeCharacterState> HandlerOwner;
	TArray<FDelegateHandle> HandlerHandles;
};

USTRUCT()
struct FCombatForgeTaskDataAI : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<ACombatForgeAIController> AIController = nullptr;

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<UCombatForgeEnemyState> EnemyState = nullptr;
};
