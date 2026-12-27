// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTask/CombatForgeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "CombatForgeTaskTryUseAbility.generated.h"

class UChooserTable;
class UActorComponent;
struct FStateTreeTransitionResult;

USTRUCT()
struct FCombatForgeTaskTryUseAbilityInstanceData : public FCombatForgeTaskDataAI
{
	GENERATED_BODY()

	/** Scoped Chooser table evaluated against EnemyState when the enemy is ready to commit. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	TObjectPtr<UChooserTable> AbilityChooser = nullptr;

	/** Keep evaluating until the state exits. When false, make one activation attempt on enter and complete. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bKeepRunning = true;

	UPROPERTY(Transient)
	TObjectPtr<UActorComponent> PendingActivationGate = nullptr;

	FGameplayAbilitySpecHandle PendingAbilityHandle;
	FGameplayTag PendingAbilityTag;
};

USTRUCT(meta = (DisplayName = "Try Use Ability", Category = "CombatForge|AI"))
struct COMBATFORGE_API FCombatForgeTaskTryUseAbility : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskTryUseAbility();

	using FInstanceDataType = FCombatForgeTaskTryUseAbilityInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Event sent after GAS accepts the selected ability activation attempt. Use this for StateTree transitions. */
	UPROPERTY(EditAnywhere, Category = "AI Ability")
	FGameplayTag AbilityCommittedEvent;

private:
	EStateTreeRunStatus TryUseAbility(FStateTreeExecutionContext& Context) const;
	/** Returns an invalid handle when no candidate can activate. Handles rather than FGameplayAbilitySpec
	 *  pointers, because granting or clearing an ability reallocates the spec array. */
	FGameplayAbilitySpecHandle SelectAbility(FInstanceDataType& InstanceData, FGameplayTag& OutAbilityTag) const;
	void RecordCommittedAbility(FInstanceDataType& InstanceData, FGameplayTag AbilityTag) const;
};
