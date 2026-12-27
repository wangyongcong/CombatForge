// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreePropertyFunctionBase.h"
#include "StateTreeClampPropertyFunction.generated.h"

USTRUCT()
struct FStateTreeClampPropertyFunctionInstanceData
{
	GENERATED_BODY()

	/** Float value to clamp. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float Input = 0.0f;

	/** Inclusive lower bound. Must be less than or equal to Max. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float Min = 0.0f;

	/** Inclusive upper bound. Must be greater than or equal to Min. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float Max = 1.0f;

	/** Input constrained to the inclusive Min-Max range. */
	UPROPERTY(EditAnywhere, Category = Output)
	float Result = 0.0f;
};

/**
 * Clamp a float to an inclusive range.
 */
USTRUCT(meta = (DisplayName = "Clamp", Category = "Math|Float"))
struct COMBATFORGE_API FStateTreeClampPropertyFunction : public FStateTreePropertyFunctionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FStateTreeClampPropertyFunctionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual void Execute(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting) const;
#endif
};
