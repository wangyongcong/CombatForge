// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeAIMover.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeAIMover)

bool UCombatForgeAIMover::Start(ACombatForgeAIController& InController)
{
	Controller = &InController;
	return true;
}

void UCombatForgeAIMover::Tick(float DeltaTime)
{
}

void UCombatForgeAIMover::Stop()
{
	Controller = nullptr;
}
