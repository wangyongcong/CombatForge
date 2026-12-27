// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTree/CombatForgeEventHandler.h"

#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeHitReactionTypes.h"
#include "Framework/CombatForgeTargetSensorComponent.h"
#include "GameFramework/Controller.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeEventHandler)

bool FCombatForgeEventHandler::OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const
{
	(void)Character;
	(void)Event;
	return false;
}

bool FCombatForgeLookEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	const FVector2D* LookInput = Event->Payload.GetPtr<FVector2D>();
	if (LookInput == nullptr)
	{
		return true;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->LookInput = *LookInput;
	CharacterState->bHasLookInput = !LookInput->IsNearlyZero();
	return true;
}

bool FCombatForgeLookStopEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	(void)Event;
	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->LookInput = FVector2D::ZeroVector;
	CharacterState->bHasLookInput = false;
	return true;
}

bool FCombatForgeMoveEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	const FVector2D* InputValue = Event->Payload.GetPtr<FVector2D>();
	if (InputValue == nullptr)
	{
		return true;
	}

	AController* Controller = Character->Controller;
	if (Controller == nullptr)
	{
		return true;
	}

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation(0, Rotation.Yaw, 0);
	const FRotationMatrix YawRotationMatrix = FRotationMatrix(YawRotation);

	const FVector2D ForwardDirection = FVector2D(YawRotationMatrix.GetUnitAxis(EAxis::X));
	const FVector2D RightDirection = FVector2D(YawRotationMatrix.GetUnitAxis(EAxis::Y));
	FVector2D MoveInput = ForwardDirection * InputValue->Y + RightDirection * InputValue->X;

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->bHasMovementInput = !MoveInput.IsNearlyZero();
	if (CharacterState->bHasMovementInput && CharacterState->bIsSprinting)
	{
		// Move input is always 1 when sprinting
		MoveInput.Normalize();
	}
	CharacterState->MovementInput = MoveInput;
	return true;
}

bool FCombatForgeMoveStopEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	(void)Event;
	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	CharacterState->MovementInput = FVector2D::ZeroVector;
	CharacterState->bHasMovementInput = false;
	return true;
}

bool FCombatForgeAbilityEventHandler::OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const
{
	(void)Event;

	if (!AbilityTag.IsValid())
	{
		return false;
	}

	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return false;
	}

	FGameplayTagContainer AbilityTags;
	AbilityTags.AddTag(AbilityTag);

	if (Behavior == ECombatForgeAbilityEventBehavior::Deactivate)
	{
		AbilitySystemComponent->CancelAbilities(&AbilityTags, nullptr, nullptr);
		return true;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (bDeferUntilFall)
	{
		CharacterState->DeferredFallAbilityTag = AbilityTag;
		return true;
	}

	if (!AbilitySystemComponent->TryActivateAbilitiesByTag(AbilityTags))
	{
		return false;
	}

	// Input recorded during the previous combo must not chain into a newly started one.
	CharacterState->InputBuffer.Empty();
	CharacterState->DeferredFallAbilityTag = FGameplayTag();
	return true;
}

bool FCombatForgeGameplayEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	(void)Event;

	if (!GameplayEventTag.IsValid())
	{
		return false;
	}

	FGameplayEventData Payload;
	Payload.EventTag = GameplayEventTag;
	Payload.Instigator = Character;
	Payload.Target = Character;
	Payload.OptionalObject = nullptr;
	Character->GetAbilitySystemComponent()->HandleGameplayEvent(GameplayEventTag, &Payload);
	return true;
}

bool FCombatForgeBufferedInputEventHandler::OnProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event) const
{
	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (!CharacterState->HasStateTag(CombatForgeTags::CombatForge_State_InputWindow))
	{
		return false;
	}

	CharacterState->InputBuffer.Enqueue(Event->Tag);
	return true;
}

bool FCombatForgeHitLockEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	(void)Character;

	const FCombatForgeHitEventPayload* HitPayload = Event->Payload.GetPtr<FCombatForgeHitEventPayload>();
	if (HitPayload == nullptr)
	{
		return false;
	}

	// Returning true reports the event as handled, which consumes it while bConsumeEvent is set.
	// Pass-through hits report false so they continue on to transitions and the owning task.
	return !PassThroughTags.HasTag(HitPayload->HitData.HitTag);
}

bool FCombatForgeLockOnEventHandler::OnProcessEvent(ACombatForgeCharacter* Character,
	const FStateTreeSharedEvent& Event) const
{
	(void)Event;

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	if (CharacterState->bIsLockedOn)
	{
		Character->SetLockOnMovementMode(false);
		return true;
	}

	UCombatForgeTargetSensorComponent* TargetSensor = Character->FindComponentByClass<UCombatForgeTargetSensorComponent>();
	if (TargetSensor == nullptr)
	{
		return false;
	}

	AActor* Target = nullptr;
	if (MaxLockOnDistance <= 0.0f || !TargetSensor->IsSensorEnabled())
	{
		return true;
	}

	const FVector CharacterLocation = Character->GetActorLocation();
	FVector ViewLocation = CharacterLocation;
	FRotator ViewRotation = Character->GetActorRotation();
	if (Character->Controller != nullptr)
	{
		Character->Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewForward = ViewRotation.Vector();
	const float MaxDistanceSquared = FMath::Square(MaxLockOnDistance);
	const float MinForwardDot = FMath::Cos(FMath::DegreesToRadians(LockOnConeAngleDegrees * 0.5f));
	float BestScore = TNumericLimits<float>::Max();

	TargetSensor->ForEachValidCandidate(
		[&Target, &BestScore, CharacterLocation, ViewLocation, ViewForward, MaxDistanceSquared, MinForwardDot](AActor& CandidateActor)
	{
		const FVector ToCandidate = CandidateActor.GetActorLocation() - CharacterLocation;
		const float DistanceSquared = ToCandidate.SizeSquared2D();
		if (DistanceSquared > MaxDistanceSquared)
		{
			return;
		}

		const FVector ViewToCandidate = CandidateActor.GetActorLocation() - ViewLocation;
		const FVector DirectionToCandidate = ViewToCandidate.GetSafeNormal();
		const float ForwardDot = FVector::DotProduct(ViewForward, DirectionToCandidate);
		if (ForwardDot < MinForwardDot)
		{
			return;
		}

		const float DistanceRatio = MaxDistanceSquared > 0.0f ? DistanceSquared / MaxDistanceSquared : 0.0f;
		const float Score = (1.0f - ForwardDot) + DistanceRatio * 0.1f;
		if (Score < BestScore)
		{
			BestScore = Score;
			Target = &CandidateActor;
		}
	});

	if (Target == nullptr)
	{
		return true;
	}

	Character->SetLockOnMovementMode(true, Target);
	return true;
}
