// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "CombatForgeTaskGuardBreakStagger.generated.h"

class UAnimInstance;
class UAnimMontage;
class UChooserTable;
class ACombatForgeCharacter;
struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

USTRUCT()
struct FCombatForgeTaskGuardBreakStaggerInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UAnimInstance> AnimInstance = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage = nullptr;

	UPROPERTY(Transient)
	float ElapsedTime = 0.0f;

	UPROPERTY(Transient)
	float ExitRequestTime = 0.0f;

	UPROPERTY(Transient)
	bool bExitRequested = false;
};

/**
 * Plays a weapon-dependent guard-break stagger montage with Start, Loop and Exit sections.
 * The configured duration starts when the montage reaches Loop. When it expires,
 * playback jumps to Exit and the task succeeds after the montage has finished.
 */
USTRUCT(meta = (DisplayName = "Guard Break Stagger", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskGuardBreakStagger : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskGuardBreakStaggerInstanceData;

	FCombatForgeTaskGuardBreakStagger();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Chooses the guard-break stagger montage from the weapon currently held by the character. */
	UPROPERTY(EditAnywhere, Category = "Guard Break Stagger")
	TObjectPtr<UChooserTable> GuardBreakMontageChooser = nullptr;

	/** Time spent in the Loop section. Timing begins only after Loop is reached. */
	UPROPERTY(EditAnywhere, Category = "Guard Break Stagger", meta = (ClampMin = "0.0", Units = "s"))
	float StaggerDuration = 3.0f;

	/** Leaves the loop through Exit when an unblocked hit with damage is received. */
	UPROPERTY(EditAnywhere, Category = "Guard Break Stagger")
	bool bExitOnDamage = true;

	UPROPERTY(EditAnywhere, Category = "Montage")
	FName StartSection = TEXT("Default");

	UPROPERTY(EditAnywhere, Category = "Montage")
	FName LoopSection = TEXT("Loop");

	UPROPERTY(EditAnywhere, Category = "Montage")
	FName ExitSection = TEXT("Exit");

	/** Blend time used only when the state is interrupted before the montage finishes normally. */
	UPROPERTY(EditAnywhere, Category = "Montage", meta = (ClampMin = "0.0"))
	float InterruptedBlendOutTime = 0.1f;

private:
	static bool HasDamageHit(FStateTreeExecutionContext& Context);
};
