// Copyright Epic Games, Inc. All Rights Reserved.

#include "TimeDilation/CombatForgeTimeDilationComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTimeDilationComponent)

UCombatForgeTimeDilationComponent::UCombatForgeTimeDilationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCombatForgeTimeDilationComponent::BeginPlay()
{
	Super::BeginPlay();

	SetComponentTickEnabled(false);
}

void UCombatForgeTimeDilationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearActorTimeDilation();
	ClearVisualHitStopFreeze();
	ClearVisualHitStopShake();

	Super::EndPlay(EndPlayReason);
}

void UCombatForgeTimeDilationComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const double CurrentRealTimeSeconds = World->GetRealTimeSeconds();
	if (bActorTimeDilationActive && CurrentRealTimeSeconds >= EndRealTimeSeconds)
	{
		ClearActorTimeDilation();
	}
	if (bVisualHitStopFreezeActive && CurrentRealTimeSeconds >= VisualFreezeEndRealTimeSeconds)
	{
		ClearVisualHitStopFreeze();
	}

	if (!bVisualHitStopShakeActive)
	{
		return;
	}

	RemoveAppliedVisualShakeOffset();
	if (CurrentRealTimeSeconds >= VisualShakeEndRealTimeSeconds || VisualShakeMesh == nullptr)
	{
		ClearVisualHitStopShake();
		return;
	}

	const double ShakeDuration = VisualShakeEndRealTimeSeconds - VisualShakeStartRealTimeSeconds;
	const float NormalizedTime = ShakeDuration > UE_DOUBLE_SMALL_NUMBER
		? static_cast<float>((CurrentRealTimeSeconds - VisualShakeStartRealTimeSeconds) / ShakeDuration)
		: 1.0f;
	const float DecayedAmplitude = VisualShakeAmplitude
		* (1.0f - FMath::Clamp(NormalizedTime, 0.0f, 1.0f));
	const float ElapsedTime = static_cast<float>(
		CurrentRealTimeSeconds - VisualShakeStartRealTimeSeconds);
	const float Phase = ElapsedTime * VisualShakeFrequency * UE_TWO_PI + 0.5f;

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const bool bIsGrounded = Character != nullptr
		&& Character->GetCharacterMovement() != nullptr
		&& Character->GetCharacterMovement()->IsMovingOnGround();
	if (bIsGrounded)
	{
		AppliedVisualShakeOffset.Y = FMath::Sin(Phase) * DecayedAmplitude;
	}
	else
	{
		AppliedVisualShakeOffset.X = FMath::Sin(Phase * 1.17f) * DecayedAmplitude;
		AppliedVisualShakeOffset.Y = FMath::Sin(Phase * 1.43f + 1.1f) * DecayedAmplitude;
		AppliedVisualShakeOffset.Z = FMath::Sin(Phase * 1.71f + 2.2f) * DecayedAmplitude;
	}

	VisualShakeMesh->SetRelativeLocation(
		VisualShakeMesh->GetRelativeLocation() + AppliedVisualShakeOffset);
}

void UCombatForgeTimeDilationComponent::RequestActorTimeDilation(const FCombatForgeTimeDilationRequest& Request)
{
	AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (Owner == nullptr || World == nullptr || Request.Duration <= 0.0f)
	{
		return;
	}

	const float RequestedTimeScale = FMath::Clamp(Request.TimeScale, 0.001f, 1.0f);
	bool bReplaceEndTime = false;
	if (!bActorTimeDilationActive)
	{
		OriginalCustomTimeDilation = bVisualHitStopFreezeActive
			? VisualFreezeRestoreTimeDilation
			: Owner->CustomTimeDilation;
		ActivePriority = Request.Priority;
		ActiveTimeScale = RequestedTimeScale;
		if (!bVisualHitStopFreezeActive)
		{
			Owner->CustomTimeDilation = RequestedTimeScale;
		}
		bActorTimeDilationActive = true;
		SetComponentTickEnabled(true);
		bReplaceEndTime = true;
	}
	else if (Request.Priority > ActivePriority)
	{
		ActivePriority = Request.Priority;
		ActiveTimeScale = RequestedTimeScale;
		if (!bVisualHitStopFreezeActive)
		{
			Owner->CustomTimeDilation = RequestedTimeScale;
		}
		bReplaceEndTime = true;
	}
	else if (Request.Priority == ActivePriority && RequestedTimeScale < ActiveTimeScale)
	{
		ActiveTimeScale = RequestedTimeScale;
		if (!bVisualHitStopFreezeActive)
		{
			Owner->CustomTimeDilation = RequestedTimeScale;
		}
	}

	if (Request.Priority >= ActivePriority)
	{
		const double RequestedEndTime = World->GetRealTimeSeconds() + Request.Duration;
		EndRealTimeSeconds = bReplaceEndTime
			? RequestedEndTime
			: FMath::Max(EndRealTimeSeconds, RequestedEndTime);
	}
}

void UCombatForgeTimeDilationComponent::ClearActorTimeDilation()
{
	AActor* Owner = GetOwner();
	if (Owner != nullptr && bActorTimeDilationActive && !bVisualHitStopFreezeActive)
	{
		Owner->CustomTimeDilation = OriginalCustomTimeDilation;
	}
	else if (bActorTimeDilationActive && bVisualHitStopFreezeActive)
	{
		// The underlying slowdown ended while the visual freeze still owns the
		// actor. Once the freeze ends it must restore the pre-slowdown value.
		VisualFreezeRestoreTimeDilation = OriginalCustomTimeDilation;
	}

	bActorTimeDilationActive = false;
	ActiveTimeScale = 1.0f;
	ActivePriority = 0;
	EndRealTimeSeconds = 0.0;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::RequestVisualHitStopShake(const float Amplitude,
	const float Frequency, const float Duration, const int32 Priority)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	USkeletalMeshComponent* Mesh = Character != nullptr ? Character->GetMesh() : nullptr;
	if (World == nullptr || Mesh == nullptr || Amplitude <= 0.0f || Frequency <= 0.0f
		|| Duration <= 0.0f || (bVisualHitStopShakeActive && Priority < VisualShakePriority))
	{
		return;
	}

	RemoveAppliedVisualShakeOffset();
	VisualShakeMesh = Mesh;
	VisualShakeAmplitude = Amplitude;
	VisualShakeFrequency = Frequency;
	VisualShakePriority = Priority;
	VisualShakeStartRealTimeSeconds = World->GetRealTimeSeconds();
	VisualShakeEndRealTimeSeconds = VisualShakeStartRealTimeSeconds + Duration;
	bVisualHitStopShakeActive = true;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::ClearVisualHitStopShake()
{
	RemoveAppliedVisualShakeOffset();
	bVisualHitStopShakeActive = false;
	VisualShakeStartRealTimeSeconds = 0.0;
	VisualShakeEndRealTimeSeconds = 0.0;
	VisualShakeAmplitude = 0.0f;
	VisualShakeFrequency = 0.0f;
	VisualShakePriority = 0;
	VisualShakeMesh = nullptr;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::RequestVisualHitStopFreeze(const float Duration,
	const int32 Priority)
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (Owner == nullptr || World == nullptr || Duration <= 0.0f
		|| (bVisualHitStopFreezeActive && Priority < VisualFreezePriority))
	{
		return;
	}

	if (!bVisualHitStopFreezeActive)
	{
		VisualFreezeRestoreTimeDilation = bActorTimeDilationActive
			? ActiveTimeScale
			: Owner->CustomTimeDilation;
	}

	VisualFreezePriority = Priority;
	VisualFreezeEndRealTimeSeconds = World->GetRealTimeSeconds() + Duration;
	bVisualHitStopFreezeActive = true;
	Owner->CustomTimeDilation = 0.001f;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::ClearVisualHitStopFreeze()
{
	AActor* Owner = GetOwner();
	if (Owner != nullptr && bVisualHitStopFreezeActive)
	{
		Owner->CustomTimeDilation = bActorTimeDilationActive
			? ActiveTimeScale
			: VisualFreezeRestoreTimeDilation;
	}

	bVisualHitStopFreezeActive = false;
	VisualFreezeEndRealTimeSeconds = 0.0;
	VisualFreezeRestoreTimeDilation = 1.0f;
	VisualFreezePriority = 0;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::RemoveAppliedVisualShakeOffset()
{
	if (VisualShakeMesh != nullptr && !AppliedVisualShakeOffset.IsNearlyZero())
	{
		VisualShakeMesh->SetRelativeLocation(
			VisualShakeMesh->GetRelativeLocation() - AppliedVisualShakeOffset);
	}
	AppliedVisualShakeOffset = FVector::ZeroVector;
}

void UCombatForgeTimeDilationComponent::UpdateTickEnabled()
{
	SetComponentTickEnabled(bActorTimeDilationActive || bVisualHitStopShakeActive
		|| bVisualHitStopFreezeActive);
}
