// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTaskBase.h"
#include "StateTreeEvents.h"
#include "StructUtils/InstancedStruct.h"
#include "CombatForgeTaskCommon.h"
#include "CombatForgeTaskBase.generated.h"

class ACombatForgeCharacter;
struct FCombatForgeEventHandler;
struct FStateTreeSharedEvent;

/**
 * Shared CombatForge StateTree task base that owns per-task event handlers.
 * Derived tasks can register/unregister them against the character's runtime event state.
 */
USTRUCT()
struct COMBATFORGE_API FCombatForgeTaskBase : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskDataCommon;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:
	/** Ignore expired or already claimed input while retaining ordinary gameplay events. */
	static void ForEachCombatEvent(FStateTreeExecutionContext& Context, ACombatForgeCharacter* Character,
		TFunctionRef<EStateTreeLoopEvents(const FStateTreeSharedEvent&)> Process);

	/** Unresolved entries are skipped; a missing character skips them all. Neither fails the state. */
	void RegisterEventHandlers(ACombatForgeCharacter* Character) const;
	void UnregisterEventHandlers(ACombatForgeCharacter* Character) const;

	UPROPERTY(EditAnywhere, Category = "Event",
		meta = (BaseStruct = "/Script/CombatForge.CombatForgeEventHandler"))
	TArray<FInstancedStruct> EventHandlers;
};
