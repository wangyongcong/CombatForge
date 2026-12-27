// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgePlayerController.h"

#include "EnhancedInputSubsystems.h"
#include "Framework/CombatForgeCharacter.h"

class UEnhancedInputLocalPlayerSubsystem;

void ACombatForgePlayerController::BeginPlay()
{
	Super::BeginPlay();
}

void ACombatForgePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}

void ACombatForgePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}
		}
	}
}
