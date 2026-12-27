// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeAICharacter.h"

#include "Components/StateTreeAIComponent.h"
#include "Framework/CombatForgeAIController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeAICharacter)

ACombatForgeAICharacter::ACombatForgeAICharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ACombatForgeAICharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	const ACombatForgeAIController* AIController = Cast<ACombatForgeAIController>(Controller);
	if (AIController != nullptr)
	{
		StateTree = AIController->GetStateTreeComponent();
	}
	else
	{
		StateTree = nullptr;
	}
}

UStateTreeComponent* ACombatForgeAICharacter::GetStateTreeComponent() const
{
	return StateTree.Get();
}
