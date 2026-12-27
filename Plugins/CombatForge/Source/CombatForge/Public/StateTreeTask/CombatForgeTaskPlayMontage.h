// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "GameplayTagContainer.h"
#include "StateTreeTaskBase.h"
#include "StateTreeTask/CombatForgeTaskCommon.h"
#include "CombatForgeTaskPlayMontage.generated.h"

class UAnimInstance;
class UAnimMontage;
struct FStateTreeTransitionResult;
enum class EStateTreeRunStatus : uint8;

UENUM(BlueprintType)
enum class ECombatForgeMontageEndReason : uint8
{
	Ended UMETA(DisplayName = "Ended"),
	Interrupted UMETA(DisplayName = "Interrupted"),
	BlendOut UMETA(DisplayName = "Blend Out")
};

USTRUCT(BlueprintType)
struct FCombatForgeMontageEndPayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Montage")
	ECombatForgeMontageEndReason Reason = ECombatForgeMontageEndReason::Ended;
};

USTRUCT()
struct FCombatForgeTaskPlayMontageInstanceData : public FCombatForgeTaskDataCommon
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UAnimInstance> AnimInstance = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	TObjectPtr<UAnimMontage> Montage = nullptr;
};

/**
 * Plays a montage and forwards montage lifecycle callbacks to StateTree events.
 * Can optionally end the task when montage playback ends.
 */
USTRUCT(meta = (DisplayName = "Play Montage", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskPlayMontage : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeTaskPlayMontageInstanceData;

	FCombatForgeTaskPlayMontage();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category = "Montage")
	FName StartSection = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Montage", meta = (ClampMin = "0.01"))
	float PlayRate = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Montage", meta = (ClampMin = "0.0", EditCondition = "bStopMontageOnExit"))
	float ExitBlendOutTime = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Montage")
	bool bStopMontageOnExit = false;

	UPROPERTY(EditAnywhere, Category = "Montage")
	bool bEndTaskOnMontageEnded = false;

	UPROPERTY(EditAnywhere, Category = "Event")
	FGameplayTag OnMontageEndedEvent;
};
