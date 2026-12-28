// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "Engine/EngineTypes.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskJump.generated.h"

struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

USTRUCT()
struct FCombatForgeTaskJumpInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	EMovementMode PreviousMode = MOVE_None;
	uint8 PreviousCustomMode = 0;
};

/**
 * Handles common jump start and ascent-time in-air steering.
 * Excludes multi-air behaviors such as double-jump and jetpack.
 */
USTRUCT(meta = (DisplayName = "Jump", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskJump : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskJump();

	using FInstanceDataType = FCombatForgeTaskJumpInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Temporarily use Flying so root motion can drive vertical displacement. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	uint8 bIsRootMotion : 1 = false;

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
