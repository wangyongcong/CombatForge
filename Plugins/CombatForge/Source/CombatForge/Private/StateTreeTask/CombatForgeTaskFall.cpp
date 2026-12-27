// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskFall.h"

#include "AbilitySystemComponent.h"
#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskFall)

FCombatForgeTaskFall::FCombatForgeTaskFall()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

EStateTreeRunStatus FCombatForgeTaskFall::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FCombatForgeTaskBase::EnterState(Context, Transition);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement();
	MovementComponent->SetMovementMode(EMovementMode::MOVE_Falling);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FCombatForgeTaskFall::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
	UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement();
	UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent();
	if (MovementComponent && CapsuleComponent)
	{
		FFindFloorResult FloorResult;
		MovementComponent->ComputeFloorDist(
			Character->GetActorLocation(),
			FloorLineDistance,
			FloorSweepDistance,
			FloorResult,
			CapsuleComponent->GetScaledCapsuleRadius(),
			nullptr);

		CharacterState->FloorDistance = FloorResult.GetDistanceToFloor();
		CharacterState->bIsCloseToFloor = FloorResult.IsWalkableFloor();
	}
	else
	{
		CharacterState->FloorDistance = 0.0f;
		CharacterState->bIsCloseToFloor = false;
	}

	if (CharacterState->bHasMovementInput)
	{
		const FVector MovementInput(CharacterState->MovementInput.X, CharacterState->MovementInput.Y, 0.0f);
		Character->AddMovementInput(MovementInput, 1.0f);
	}

	if (CharacterState->DeferredFallAbilityTag.IsValid() && CharacterState->bIsInAir)
	{
		FGameplayTagContainer AbilityTags;
		AbilityTags.AddTag(CharacterState->DeferredFallAbilityTag);
		CharacterState->DeferredFallAbilityTag = FGameplayTag();

		UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
		if (AbilitySystemComponent != nullptr && AbilitySystemComponent->TryActivateAbilitiesByTag(AbilityTags))
		{
			CharacterState->InputBuffer.Empty();
		}
	}

	return EStateTreeRunStatus::Running;
}

void FCombatForgeTaskFall::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		UCombatForgeCharacterState* CharacterState = Character->GetSharedCharacterState();
		CharacterState->FloorDistance = 0.0f;
		CharacterState->bIsCloseToFloor = false;
	}

	FCombatForgeTaskBase::ExitState(Context, Transition);
}
