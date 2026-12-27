// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgePlayerCharacter.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeTargetSensorComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "Input/CombatForgeActionInput.h"
#include "StateTree/CombatForgeCharacterStateTree.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgePlayerCharacter)

ACombatForgePlayerCharacter::ACombatForgePlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	TeamId = ECombatForgeTeamId::Player;
	StateTree = CreateDefaultSubobject<UCombatForgeCharacterStateTree>(TEXT("StateTree"));
	TargetSensor = CreateDefaultSubobject<UCombatForgeTargetSensorComponent>(TEXT("TargetSensor"));
	TargetSensor->SetupAttachment(GetRootComponent());
}

void ACombatForgePlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	CombatInput = GetComponentByClass<UCombatForgeInputComponent>();
	if (CombatInput != nullptr)
	{
		StateTree->AddTickPrerequisiteComponent(CombatInput);
		CombatInput->OnInputEvent.AddWeakLambda(this, [this](FGameplayTag Tag)
		{
			const TConstArrayView<FCombatForgeInputEvent> Pending = CombatInput->GetPendingEvents();
			if (StateTree->IsRunning() && !Pending.IsEmpty() && Pending.Last().EventTag == Tag)
			{
				StateTree->SendStateTreeEvent(Tag, FConstStructView::Make(Pending.Last()));
			}
		});
	}

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->AddTickPrerequisiteComponent(StateTree);
	}
}

void ACombatForgePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	bStateTreeDrivesMovementInput = false;

	const UCombatForgeActionInput* Input = Cast<UCombatForgeActionInput>(CombatInput);
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input || !Enhanced)
	{
		return;
	}

	using namespace CombatForgeTags;
	for (const FCombatForgeInputTagBinding& Binding : Input->InputDirectionBindings)
	{
		const bool bMove = Binding.EventTag == CombatForge_Event_Move;
		if (!Binding.InputAction || (!bMove && Binding.EventTag != CombatForge_Event_Look))
		{
			continue;
		}

		bStateTreeDrivesMovementInput |= bMove;
		const FGameplayTag StopTag = bMove ? CombatForge_Event_MoveStopped : CombatForge_Event_LookStopped;
		Enhanced->BindAction(Binding.InputAction.Get(), ETriggerEvent::Triggered, this,
			&ACombatForgePlayerCharacter::SendAxisEvent, Binding.EventTag);
		Enhanced->BindAction(Binding.InputAction.Get(), ETriggerEvent::Completed, this,
			&ACombatForgePlayerCharacter::SendAxisEvent, StopTag);
		Enhanced->BindAction(Binding.InputAction.Get(), ETriggerEvent::Canceled, this,
			&ACombatForgePlayerCharacter::SendAxisEvent, StopTag);
	}
}

void ACombatForgePlayerCharacter::SendAxisEvent(const FInputActionValue& Value, FGameplayTag Tag)
{
	if (StateTree->IsRunning())
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		StateTree->SendStateTreeEvent(Tag, FConstStructView::Make(Axis));
	}
}

UStateTreeComponent* ACombatForgePlayerCharacter::GetStateTreeComponent() const
{
	return StateTree;
}

void ACombatForgePlayerCharacter::SetParryWindowActive(bool bActive)
{
	UCombatForgeCharacterState* SharedState = GetSharedCharacterState();
	// Only drive the volume on the edge, so an overlapping montage cannot close a window that
	// another montage still has open.
	const bool bWindowChanged = bActive
		? SharedState->AddStateTag(CombatForgeTags::CombatForge_State_ParryWindow)
		: SharedState->RemoveStateTag(CombatForgeTags::CombatForge_State_ParryWindow);
	if (bWindowChanged)
	{
		SetParryVolumeEnabled(bActive);
	}
}
