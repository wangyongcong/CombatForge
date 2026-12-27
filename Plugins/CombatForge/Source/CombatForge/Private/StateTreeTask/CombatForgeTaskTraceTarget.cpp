// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskTraceTarget.h"

#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeTargetSensorComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "StateTreeExecutionContext.h"

#if WITH_EDITOR
#include "Common/CombatForgeDebugUtility.h"
#include "Common/CombatForgeDeveloperSettings.h"
#include "Components/CapsuleComponent.h"
#endif

#include "CombatForge.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskTraceTarget)

#if WITH_EDITOR
namespace
{
bool GetCapsuleDebugPyramidLocation(const AActor& Actor, const float TopOffset, FVector& OutLocation)
{
	const UPrimitiveComponent* Primitive = Actor.FindComponentByClass<UPrimitiveComponent>();
	if (Primitive == nullptr)
	{
		return false;
	}

	const FBoxSphereBounds Bounds = Primitive->Bounds;
	OutLocation = Bounds.Origin + FVector(0, 0, Bounds.BoxExtent.Z + TopOffset);
	return true;
}
}
#endif

FCombatForgeTaskTraceTarget::FCombatForgeTaskTraceTarget()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = false;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskTraceTarget::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.TargetSensor = Character->FindComponentByClass<UCombatForgeTargetSensorComponent>();
	if (InstanceData.TargetSensor == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.TargetSensor->EnableSensor();

	const EStateTreeRunStatus UpdateStatus = UpdateTarget(Context);
	return UpdateStatus == EStateTreeRunStatus::Failed ? UpdateStatus : EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskTraceTarget::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return UpdateTarget(Context);
}

void FCombatForgeTaskTraceTarget::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (IsValid(InstanceData.TargetSensor))
	{
		InstanceData.TargetSensor->DisableSensor();
		InstanceData.TargetSensor = nullptr;
	}
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		if (CharacterState != nullptr && !CharacterState->bIsLockedOn)
		{
			CharacterState->LockedOnTarget = nullptr;
		}
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}

EStateTreeRunStatus FCombatForgeTaskTraceTarget::UpdateTarget(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.MaxDistance <= 0.0f)
	{
		return EStateTreeRunStatus::Running;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	FVector CharacterLocation = Character->GetActorLocation();
	FRotator ViewRotation = Character->GetActorRotation();
	if (AController* Controller = Character->GetController())
	{
		Controller->GetPlayerViewPoint(CharacterLocation, ViewRotation);
	}
	const FVector CharacterForward = ViewRotation.Vector();
	const float MaxDistanceSquared = FMath::Square(InstanceData.MaxDistance);
	const float MinForwardDot = FMath::Cos(FMath::DegreesToRadians(InstanceData.ConeAngleDegrees * 0.5f));

#if WITH_EDITOR
	const UCombatForgeDeveloperSettings* DeveloperSettings = GetDefault<UCombatForgeDeveloperSettings>();
#endif

	if (CharacterState != nullptr && CharacterState->bIsLockedOn)
	{
		AActor* LockedTarget = CharacterState->LockedOnTarget;
		bool bLockedTargetAvailable = InstanceData.TargetSensor->IsValidCandidate(LockedTarget);
		if (bLockedTargetAvailable)
		{
			const FVector ToCandidate = LockedTarget->GetActorLocation() - CharacterLocation;
			if (ToCandidate.SizeSquared2D() > MaxDistanceSquared)
			{
				bLockedTargetAvailable = false;
			}
			else
			{
				const FVector DirectionToCandidate = ToCandidate.GetSafeNormal2D();
				bLockedTargetAvailable = FVector::DotProduct(CharacterForward, DirectionToCandidate) >= MinForwardDot;
			}
		}

		if (!bLockedTargetAvailable)
		{
			Character->SetLockOnMovementMode(false);
			InstanceData.Target = nullptr;
		}
		else
		{
			InstanceData.Target = Cast<ACombatForgeCharacter>(LockedTarget);
		}
	}
	else
	{
		InstanceData.Target = nullptr;

		float BestDistanceSquared = MaxDistanceSquared;
		InstanceData.TargetSensor->ForEachValidCandidate(
			[&InstanceData, Character, CharacterLocation, CharacterForward, MaxDistanceSquared, MinForwardDot, &BestDistanceSquared
	#if WITH_EDITOR
				,DeveloperSettings
	#endif
				](AActor& CandidateActor)
		{
	#if WITH_EDITOR
			if (DeveloperSettings->bShowTraceTarget)
			{
				FVector PyramidLocation;
				if (GetCapsuleDebugPyramidLocation(CandidateActor, DeveloperSettings->TraceTargetDebugPyramidTopOffset, PyramidLocation))
				{
					CombatForgeDebugUtility::DrawDebugPyramid(Character, PyramidLocation, FLinearColor::Green,
						DeveloperSettings->TraceTargetDebugPyramidSize,
						DeveloperSettings->TraceTargetDebugDuration);
				}
			}
	#endif

			const FVector ToCandidate = CandidateActor.GetActorLocation() - CharacterLocation;
			const float DistanceSquared = ToCandidate.SizeSquared2D();
			if (DistanceSquared > MaxDistanceSquared)
			{
				return;
			}

			const FVector DirectionToCandidate = ToCandidate.GetSafeNormal2D();
			if (FVector::DotProduct(CharacterForward, DirectionToCandidate) < MinForwardDot)
			{
				return;
			}

			if (DistanceSquared <= BestDistanceSquared)
			{
				BestDistanceSquared = DistanceSquared;
				InstanceData.Target = &CandidateActor;
			}
		});

		CharacterState->LockedOnTarget = InstanceData.Target;
	}

#if WITH_EDITOR
	if (DeveloperSettings->bShowTraceTarget && CharacterState->LockedOnTarget != nullptr)
	{
		FVector PyramidLocation;
		if (GetCapsuleDebugPyramidLocation(*CharacterState->LockedOnTarget, DeveloperSettings->TraceTargetDebugPyramidTopOffset, PyramidLocation))
		{
			CombatForgeDebugUtility::DrawDebugPyramid(Character, PyramidLocation, FLinearColor::Red,
				DeveloperSettings->TraceTargetDebugPyramidSize,
				DeveloperSettings->TraceTargetDebugDuration);
		}
	}
#endif

	return EStateTreeRunStatus::Running;
}
