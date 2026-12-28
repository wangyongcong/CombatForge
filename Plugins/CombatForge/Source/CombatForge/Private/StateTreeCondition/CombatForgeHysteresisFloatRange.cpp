// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeHysteresisFloatRange.h"

#include "Math/UnrealMathUtility.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeHysteresisFloatRange)

bool FCombatForgeHysteresisFloatRange::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	FExecutionRuntimeDataType& Runtime = Context.GetExecutionRuntimeData(*this);
	const float Margin = Runtime.bWasInRange ? FMath::Max(0.0f, Data.HysteresisWidth) : 0.0f;
	Runtime.bWasInRange = Data.Value >= Data.EnterMin - Margin && Data.Value <= Data.EnterMax + Margin;
	return Runtime.bWasInRange != Data.bNotInRange;
}
