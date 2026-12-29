// Copyright Epic Games, Inc. All Rights Reserved.

#include "TimeDilation/CombatForgeTimeDilationComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/WorldSettings.h"
#include "TimeDilation/CombatForgeTimeDilationSubsystem.h"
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

	UpdateTickEnabled();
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

	const double Now = World->GetAudioTimeSeconds();
	if (bActorTimeDilationActive || bVisualHitStopFreezeActive)
	{
		RefreshTimeDilation();
	}

	if (!bVisualHitStopShakeActive)
	{
		return;
	}

	RemoveAppliedVisualShakeOffset();
	if (Now >= VisualShakeEndTime || VisualShakeMesh == nullptr)
	{
		ClearVisualHitStopShake();
		return;
	}

	const double ShakeDuration = VisualShakeEndTime - VisualShakeStartTime;
	const float NormalizedTime = ShakeDuration > UE_DOUBLE_SMALL_NUMBER
		? static_cast<float>((Now - VisualShakeStartTime) / ShakeDuration)
		: 1.0f;
	const float DecayedAmplitude = VisualShakeAmplitude
		* (1.0f - FMath::Clamp(NormalizedTime, 0.0f, 1.0f));
	const float ElapsedTime = static_cast<float>(Now - VisualShakeStartTime);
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

int64 UCombatForgeTimeDilationComponent::RequestActorTimeDilation(const FCombatForgeTimeDilationRequest& Request)
{
	if (Request.Duration <= 0.f)
	{
		return 0;
	}

	const int64 Handle = Requests.Add(Request, GetWorld()->GetAudioTimeSeconds());
	RefreshTimeDilation();
	return Handle;
}

void UCombatForgeTimeDilationComponent::CancelActorTimeDilation(int64 Handle)
{
	Requests.Remove(Handle);
	RefreshTimeDilation();
}

void UCombatForgeTimeDilationComponent::ClearActorTimeDilation()
{
	Requests.Reset();
	if (bActorTimeDilationActive)
	{
		RefreshTimeDilation();
	}
}

void UCombatForgeTimeDilationComponent::RefreshTimeDilation()
{
	UWorld* World = GetWorld();
	const double Now = World->GetAudioTimeSeconds();
	const bool bWasActive = bActorTimeDilationActive || bVisualHitStopFreezeActive;
	bActorTimeDilationActive = Requests.Resolve(Now, ActiveTimeScale, ActivePriority);
	bVisualHitStopFreezeActive = VisualFreezeEndTime > Now;
	const bool bActive = bActorTimeDilationActive || bVisualHitStopFreezeActive;
	if (bActive != bWasActive)
	{
		auto* Subsystem = World->GetSubsystem<UCombatForgeTimeDilationSubsystem>();
		if (bActive)
		{
			OriginalCustomTimeDilation = GetOwner()->CustomTimeDilation;
			if (Subsystem)
			{
				Subsystem->OnGlobalScaleChanged.AddUObject(this, &ThisClass::RefreshTimeDilation);
			}
		}
		else
		{
			if (Subsystem)
			{
				Subsystem->OnGlobalScaleChanged.RemoveAll(this);
			}
			GetOwner()->CustomTimeDilation = OriginalCustomTimeDilation;
		}
		UpdateTickEnabled();
	}

	if (bActive)
	{
		constexpr float Floor = FCombatForgeTimeDilationStack::MinScale;
		const float Global = World->GetWorldSettings()->GetEffectiveTimeDilation();
		const float Desired = bVisualHitStopFreezeActive ? Floor : ActiveTimeScale;
		GetOwner()->CustomTimeDilation = FMath::Max(Desired, Floor / FMath::Max(Global, Floor));
	}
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
	VisualShakeStartTime = World->GetAudioTimeSeconds();
	VisualShakeEndTime = VisualShakeStartTime + Duration;
	bVisualHitStopShakeActive = true;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::ClearVisualHitStopShake()
{
	RemoveAppliedVisualShakeOffset();
	bVisualHitStopShakeActive = false;
	VisualShakeStartTime = 0.0;
	VisualShakeEndTime = 0.0;
	VisualShakeAmplitude = 0.0f;
	VisualShakeFrequency = 0.0f;
	VisualShakePriority = 0;
	VisualShakeMesh = nullptr;
	UpdateTickEnabled();
}

void UCombatForgeTimeDilationComponent::RequestVisualHitStopFreeze(const float Duration,
	const int32 Priority)
{
	if (Duration <= 0.f || (bVisualHitStopFreezeActive && Priority < VisualFreezePriority))
	{
		return;
	}

	VisualFreezePriority = Priority;
	VisualFreezeEndTime = FMath::Max(VisualFreezeEndTime, GetWorld()->GetAudioTimeSeconds() + Duration);
	RefreshTimeDilation();
}

void UCombatForgeTimeDilationComponent::ClearVisualHitStopFreeze()
{
	VisualFreezeEndTime = 0.0;
	if (bVisualHitStopFreezeActive)
	{
		RefreshTimeDilation();
	}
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
