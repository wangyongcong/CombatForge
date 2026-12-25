// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UObject;

namespace CombatForgeDebugUtility
{
	COMBATFORGE_API void DrawDebugPyramid(const UObject* WorldContextObject, const FVector& Location,
		const FLinearColor& Color, float Size, float Duration);
}
