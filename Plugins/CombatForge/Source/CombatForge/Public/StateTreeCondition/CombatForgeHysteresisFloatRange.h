// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeConditionBase.h"
#include "CombatForgeHysteresisFloatRange.generated.h"

USTRUCT()
struct FCombatForgeHysteresisFloatRangeInstanceData
{
	GENERATED_BODY()

	/** Runtime value tested by this condition. Bind this to distance, stamina, health ratio, or another float fact. */
	UPROPERTY(EditAnywhere, Category = "Input")
	float Value = 0.0f;

	/** Lower bound of the base range before hysteresis expansion. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float EnterMin = 350.0f;

	/** Upper bound of the base range before hysteresis expansion. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float EnterMax = 700.0f;

	/** Extra tolerance on both sides after the value enters the range. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float HysteresisWidth = 100.0f;

	/** Invert the result. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bNotInRange = false;
};

USTRUCT()
struct FCombatForgeHysteresisFloatRangeRuntimeData
{
	GENERATED_BODY()

	bool bWasInRange = false;
};

USTRUCT(meta = (DisplayName = "Hysteresis Float Range", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeHysteresisFloatRange : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeHysteresisFloatRangeInstanceData;
	using FExecutionRuntimeDataType = FCombatForgeHysteresisFloatRangeRuntimeData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual const UStruct* GetExecutionRuntimeDataType() const override { return FExecutionRuntimeDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
