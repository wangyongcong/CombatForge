// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "Framework/CombatForgeGuardReactionTypes.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "CombatForgeTaskGuardReaction.generated.h"

class AActor;
class UAnimInstance;
class UAnimMontage;
class UChooserTable;
struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

USTRUCT()
struct FCombatForgeTaskGuardReactionInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	/** Bound from the entering Guarded or GuardBreak event payload. */
	UPROPERTY(EditAnywhere, Category = "Guard Event")
	TObjectPtr<AActor> SourceActor = nullptr;

	/** Bound from the entering event payload. */
	UPROPERTY(EditAnywhere, Category = "Guard Event")
	FCombatForgeHitData HitData;

	UPROPERTY(Transient)
	TObjectPtr<UAnimInstance> AnimInstance = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage = nullptr;

	/** Montage that was active before the reaction replaced it, normally the held Guard montage. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PreviousMontage = nullptr;

	UPROPERTY(Transient)
	bool bReactionCompleted = false;
};

/** Selects and plays a weapon-, result-, and direction-specific guard reaction montage. */
USTRUCT(meta = (DisplayName = "Guard Reaction", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskGuardReaction : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskGuardReactionInstanceData;

	FCombatForgeTaskGuardReaction();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;

	/** Chooser whose context type is FCombatForgeGuardReactionQuery and whose output is an Anim Montage. */
	UPROPERTY(EditAnywhere, Category = "Guard Reaction")
	TObjectPtr<UChooserTable> ReactionChooser = nullptr;

	/** Outcome passed to the Chooser. Configure this per StateTree state. */
	UPROPERTY(EditAnywhere, Category = "Guard Reaction")
	ECombatForgeGuardResult GuardResult = ECombatForgeGuardResult::Normal;

	UPROPERTY(EditAnywhere, Category = "Montage", meta = (ClampMin = "0.01"))
	float PlayRate = 1.0f;

	/** Blend time used when another transition interrupts the reaction. */
	UPROPERTY(EditAnywhere, Category = "Montage", meta = (ClampMin = "0.0", Units = "s"))
	float InterruptedBlendOutTime = 0.1f;

	/** Restarts the montage that the reaction interrupted after the reaction finishes normally. */
	UPROPERTY(EditAnywhere, Category = "Montage")
	bool bResumePreviousMontage = true;

	/** Section used when resuming the previous Guard montage. Falls back to its beginning if absent. */
	UPROPERTY(EditAnywhere, Category = "Montage", meta = (EditCondition = "bResumePreviousMontage"))
	FName ResumeSection = TEXT("Loop");

private:
	UAnimMontage* ResolveMontage(FCombatForgeGuardReactionQuery& Query) const;
};
