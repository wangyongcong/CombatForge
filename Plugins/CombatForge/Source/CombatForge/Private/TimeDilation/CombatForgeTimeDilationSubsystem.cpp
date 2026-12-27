// Copyright Epic Games, Inc. All Rights Reserved.

#include "TimeDilation/CombatForgeTimeDilationSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTimeDilationSubsystem)

void UCombatForgeTimeDilationSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* World = GetWorld();
	if (World != nullptr && bGlobalTimeDilationActive
		&& World->GetRealTimeSeconds() >= EndRealTimeSeconds)
	{
		ClearGlobalTimeDilation();
	}
}

TStatId UCombatForgeTimeDilationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCombatForgeTimeDilationSubsystem, STATGROUP_Tickables);
}

void UCombatForgeTimeDilationSubsystem::Deinitialize()
{
	ClearGlobalTimeDilation();

	Super::Deinitialize();
}

void UCombatForgeTimeDilationSubsystem::RequestGlobalTimeDilation(const FCombatForgeTimeDilationRequest& Request)
{
	UWorld* World = GetWorld();
	if (World == nullptr || Request.Duration <= 0.0f)
	{
		return;
	}

	const float RequestedTimeScale = FMath::Clamp(Request.TimeScale, 0.001f, 1.0f);
	bool bReplaceEndTime = false;
	if (!bGlobalTimeDilationActive)
	{
		const AWorldSettings* WorldSettings = World->GetWorldSettings();
		OriginalGlobalTimeDilation = WorldSettings != nullptr ? WorldSettings->TimeDilation : 1.0f;
		ActivePriority = Request.Priority;
		ActiveTimeScale = RequestedTimeScale;
		UGameplayStatics::SetGlobalTimeDilation(World, RequestedTimeScale);
		bGlobalTimeDilationActive = true;
		bReplaceEndTime = true;
	}
	else if (Request.Priority > ActivePriority)
	{
		ActivePriority = Request.Priority;
		ActiveTimeScale = RequestedTimeScale;
		UGameplayStatics::SetGlobalTimeDilation(World, RequestedTimeScale);
		bReplaceEndTime = true;
	}
	else if (Request.Priority == ActivePriority && RequestedTimeScale < ActiveTimeScale)
	{
		ActiveTimeScale = RequestedTimeScale;
		UGameplayStatics::SetGlobalTimeDilation(World, RequestedTimeScale);
	}

	if (Request.Priority >= ActivePriority)
	{
		const double RequestedEndTime = World->GetRealTimeSeconds() + Request.Duration;
		EndRealTimeSeconds = bReplaceEndTime
			? RequestedEndTime
			: FMath::Max(EndRealTimeSeconds, RequestedEndTime);
	}
}

void UCombatForgeTimeDilationSubsystem::ClearGlobalTimeDilation()
{
	UWorld* World = GetWorld();
	if (World != nullptr && bGlobalTimeDilationActive)
	{
		UGameplayStatics::SetGlobalTimeDilation(World, OriginalGlobalTimeDilation);
	}

	bGlobalTimeDilationActive = false;
	ActiveTimeScale = 1.0f;
	ActivePriority = 0;
	EndRealTimeSeconds = 0.0;
}
