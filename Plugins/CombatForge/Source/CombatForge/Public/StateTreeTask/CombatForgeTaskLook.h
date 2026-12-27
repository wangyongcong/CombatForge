// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskLook.generated.h"

enum class EStateTreeRunStatus : uint8;

/**
 * Look task placeholder.
 * Uses shared CombatForge task common data and ticks every frame while active.
 */
USTRUCT(meta = (DisplayName = "Look", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskLook : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskLook();

	UPROPERTY(EditAnywhere, Category = "Lock On", meta = (ClampMin = "0.0"))
	float LockOnCameraTurnSpeed = 360.0f;

	UPROPERTY(EditAnywhere, Category = "Lock On", meta = (ClampMin = "0.0"))
	float LockOnCameraPitch = 45.0f;

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
