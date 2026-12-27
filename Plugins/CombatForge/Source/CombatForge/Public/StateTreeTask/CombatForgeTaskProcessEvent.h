// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "GameplayTagContainer.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskProcessEvent.generated.h"

enum class EStateTreeRunStatus : uint8;
struct FStateTreeSharedEvent;
struct FStateTreeExecutionContext;

/** Dispatches discrete StateTree events to handlers registered by active tasks. */
USTRUCT(meta = (DisplayName = "Process Event", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskProcessEvent : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskProcessEvent();

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
