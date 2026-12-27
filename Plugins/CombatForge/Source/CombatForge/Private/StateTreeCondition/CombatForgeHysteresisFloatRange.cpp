// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeHysteresisFloatRange.h"

#include "Math/UnrealMathUtility.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeHysteresisFloatRange)

bool FCombatForgeHysteresisFloatRange::TestCondition(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	const float EnterMin = InstanceData.EnterMin;
	const float EnterMax = InstanceData.EnterMax;
	const float HysteresisWidth = FMath::Max(0.0f, InstanceData.HysteresisWidth);
	const float ExitMin = EnterMin - HysteresisWidth;
	const float ExitMax = EnterMax + HysteresisWidth;

	if (InstanceData.bNotInRange)
	{
		return InstanceData.Value < ExitMin || InstanceData.Value > ExitMax;
	}

	return InstanceData.Value >= ExitMin && InstanceData.Value <= ExitMax;
}
