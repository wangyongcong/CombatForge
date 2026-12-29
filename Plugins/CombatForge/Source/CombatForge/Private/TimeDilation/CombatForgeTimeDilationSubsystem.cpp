// Copyright Epic Games, Inc. All Rights Reserved.

#include "TimeDilation/CombatForgeTimeDilationSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTimeDilationSubsystem)

void UCombatForgeTimeDilationSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bGlobalTimeDilationActive)
	{
		RefreshTimeDilation();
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

int64 UCombatForgeTimeDilationSubsystem::RequestGlobalTimeDilation(const FCombatForgeTimeDilationRequest& Request)
{
	if (Request.Duration <= 0.f)
	{
		return 0;
	}

	const int64 Handle = Requests.Add(Request, GetWorld()->GetAudioTimeSeconds());
	RefreshTimeDilation();
	return Handle;
}

void UCombatForgeTimeDilationSubsystem::CancelGlobalTimeDilation(int64 Handle)
{
	Requests.Remove(Handle);
	RefreshTimeDilation();
}

void UCombatForgeTimeDilationSubsystem::ClearGlobalTimeDilation()
{
	Requests.Reset();
	if (bGlobalTimeDilationActive)
	{
		RefreshTimeDilation();
	}
}

void UCombatForgeTimeDilationSubsystem::RefreshTimeDilation()
{
	UWorld* World = GetWorld();
	const bool bWasActive = bGlobalTimeDilationActive;
	const float PreviousScale = ActiveTimeScale;
	// World audio time advances by the undilated simulation delta only while unpaused.
	bGlobalTimeDilationActive = Requests.Resolve(World->GetAudioTimeSeconds(), ActiveTimeScale, ActivePriority);
	if (!bWasActive && bGlobalTimeDilationActive)
	{
		OriginalGlobalTimeDilation = World->GetWorldSettings()->TimeDilation;
	}
	if (bWasActive != bGlobalTimeDilationActive || PreviousScale != ActiveTimeScale)
	{
		UGameplayStatics::SetGlobalTimeDilation(World, bGlobalTimeDilationActive ? ActiveTimeScale : OriginalGlobalTimeDilation);
		OnGlobalScaleChanged.Broadcast();
	}
}
