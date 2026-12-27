// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CombatForgePlayerController.generated.h"

class ACombatForgeCharacter;
class UCombatForgeInputLoggerWidget;
class UCombatForgeInputTextLogger;
class UInputMappingContext;

UCLASS(BlueprintType, Blueprintable, Config="Game")
class COMBATFORGE_API ACombatForgePlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere, Category = "Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
};
