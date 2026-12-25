// Copyright Epic Games, Inc. All Rights Reserved.

#include "Common/CombatForgeDebugUtility.h"

#include "Kismet/KismetSystemLibrary.h"

void CombatForgeDebugUtility::DrawDebugPyramid(const UObject* WorldContextObject, const FVector& Location,
	const FLinearColor& Color, const float Size, const float Duration)
{
	const FVector Apex = Location - FVector(0.0f, 0.0f, Size);
	const FVector BaseA = Location + FVector(Size, Size, 0.0f);
	const FVector BaseB = Location + FVector(Size, -Size, 0.0f);
	const FVector BaseC = Location + FVector(-Size, -Size, 0.0f);
	const FVector BaseD = Location + FVector(-Size, Size, 0.0f);

	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseA, BaseB, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseB, BaseC, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseC, BaseD, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseD, BaseA, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseA, Apex, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseB, Apex, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseC, Apex, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
	UKismetSystemLibrary::DrawDebugLine(WorldContextObject, BaseD, Apex, Color, Duration, 2.0f, EDrawDebugSceneDepthPriorityGroup::Foreground);
}
