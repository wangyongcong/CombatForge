// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ability/CombatForgeGrabAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeTargetSensorComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeGrabAbility)

UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_GrabAbility, "CombatForge.Source.GrabAbility");

bool UCombatForgeGrabAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& SelectGrabTarget(ActorInfo) != nullptr;
}

void UCombatForgeGrabAbility::OnAbilityStarted(ACombatForgeCharacter* Character,
	const FGameplayEventData* TriggerEventData)
{
	Super::OnAbilityStarted(Character, TriggerEventData);
	GrabTarget = SelectGrabTarget(GetCurrentActorInfo());
	if (GrabTarget != nullptr)
	{
		RequestFacingCharacters(*Character, *GrabTarget);
	}

	if (ImpactVisuals.IsEnabled())
	{
		UAbilityTask_WaitGameplayEvent* ImpactVisualsEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this, CombatForgeTags::CombatForge_Event_ImpactVisuals);
		ImpactVisualsEventTask->EventReceived.AddDynamic(this, &ThisClass::HandleImpactVisualsEvent);
		ImpactVisualsEventTask->ReadyForActivation();
	}
}

void UCombatForgeGrabAbility::OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled)
{
	Character->ClearFacingRequest(CombatForge_Source_GrabAbility);
	if (GrabTarget != nullptr)
	{
		GrabTarget->ClearFacingRequest(CombatForge_Source_GrabAbility);
	}
	GrabTarget = nullptr;
	Super::OnAbilityEnding(Character, bWasCancelled);
}

FCombatForgeHitProcessResult UCombatForgeGrabAbility::ProcessGrabHit(AActor* HitActor,
	const FHitResult& HitResult, FCombatForgeHitSpec HitSpec)
{
	UCombatForgeLibrary::AddImpactVisuals(HitSpec, ImpactVisuals);
	return UCombatForgeLibrary::ProcessHit(GetCharacter(), HitActor, HitResult, HitSpec);
}

void UCombatForgeGrabAbility::HandleImpactVisualsEvent(FGameplayEventData Payload)
{
	FCombatForgeHitSpec VisualsOnlySpec;
	UCombatForgeLibrary::AddImpactVisuals(VisualsOnlySpec, ImpactVisuals);
	UCombatForgeLibrary::ApplyImpactVisuals(GetCharacter(), GrabTarget, VisualsOnlySpec);
}

ACombatForgeCharacter* UCombatForgeGrabAbility::SelectGrabTarget(const FGameplayAbilityActorInfo* ActorInfo) const
{
	ACombatForgeCharacter* Character = ActorInfo != nullptr
		? Cast<ACombatForgeCharacter>(ActorInfo->AvatarActor.Get())
		: nullptr;
	if (Character == nullptr || MaximumGrabDistance <= 0.0f)
	{
		return nullptr;
	}

	const UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	UCombatForgeTargetSensorComponent* TargetSensor =
		Character->FindComponentByClass<UCombatForgeTargetSensorComponent>();
	if (TargetSensor == nullptr)
	{
		// AI characters have no sensor and grab the target their own evaluation tracks.
		ACombatForgeCharacter* Target = CharacterState != nullptr
			? Cast<ACombatForgeCharacter>(CharacterState->LockedOnTarget)
			: nullptr;
		return Target != nullptr
			&& ICombatForgeTargetableInterface::Execute_CanBeTargetedBy(Target, Character)
			&& IsValidGrabTarget(*Character, *Target)
			? Target
			: nullptr;
	}

	if (!TargetSensor->IsSensorEnabled())
	{
		return nullptr;
	}

	if (CharacterState != nullptr && CharacterState->bIsLockedOn)
	{
		ACombatForgeCharacter* LockedTarget = Cast<ACombatForgeCharacter>(CharacterState->LockedOnTarget);
		return LockedTarget != nullptr
			&& TargetSensor->IsValidCandidate(LockedTarget)
			&& IsValidGrabTarget(*Character, *LockedTarget)
			? LockedTarget
			: nullptr;
	}

	ACombatForgeCharacter* BestTarget = nullptr;
	float BestDistanceSquared = FMath::Square(MaximumGrabDistance);
	TargetSensor->ForEachValidCandidate(
		[this, Character, &BestTarget, &BestDistanceSquared](AActor& CandidateActor)
		{
			ACombatForgeCharacter* Candidate = Cast<ACombatForgeCharacter>(&CandidateActor);
			if (Candidate == nullptr || !IsValidGrabTarget(*Character, *Candidate))
			{
				return;
			}

			const float DistanceSquared = FVector::DistSquared2D(
				Character->GetActorLocation(), Candidate->GetActorLocation());
			if (DistanceSquared <= BestDistanceSquared)
			{
				BestDistanceSquared = DistanceSquared;
				BestTarget = Candidate;
			}
		});

	return BestTarget;
}

bool UCombatForgeGrabAbility::IsValidGrabTarget(const ACombatForgeCharacter& Character,
	ACombatForgeCharacter& Candidate) const
{
	const FVector ToCandidate = Candidate.GetActorLocation() - Character.GetActorLocation();
	if (ToCandidate.SizeSquared2D() > FMath::Square(MaximumGrabDistance))
	{
		return false;
	}

	const FVector DirectionToCandidate = ToCandidate.GetSafeNormal2D();
	const FVector CharacterForward = Character.GetActorForwardVector().GetSafeNormal2D();
	const float MinimumForwardDot = FMath::Cos(FMath::DegreesToRadians(GrabConeAngleDegrees * 0.5f));
	if (DirectionToCandidate.IsNearlyZero()
		|| FVector::DotProduct(CharacterForward, DirectionToCandidate) < MinimumForwardDot)
	{
		return false;
	}

	return !RequiredTargetTag.IsValid()
		|| Candidate.GetSharedCharacterState()->StateTags.HasTagExact(RequiredTargetTag);
}

void UCombatForgeGrabAbility::RequestFacingCharacters(ACombatForgeCharacter& Character,
	ACombatForgeCharacter& Target)
{
	FVector DirectionToTarget = Target.GetActorLocation() - Character.GetActorLocation();
	DirectionToTarget.Z = 0.0f;
	if (DirectionToTarget.IsNearlyZero())
	{
		return;
	}

	FCombatForgeFacingRequest AttackerRequest;
	AttackerRequest.SourceTag = CombatForge_Source_GrabAbility;
	AttackerRequest.TargetType = EFacingTargetType::ExplicitYaw;
	AttackerRequest.TargetYaw = DirectionToTarget.ToOrientationRotator().Yaw;
	AttackerRequest.TurnMode = ECombatForgeTurnMode::TurnSpeed;
	AttackerRequest.TurnSpeed = 360.0f;
	AttackerRequest.Priority = TNumericLimits<int32>::Max();
	Character.RequestFacing(AttackerRequest);
}
