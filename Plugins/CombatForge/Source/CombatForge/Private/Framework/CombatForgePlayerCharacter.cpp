// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgePlayerCharacter.h"

#include "Common/CombatForgeGameplayTags.h"
#include "Framework/CombatForgeCharacterState.h"
#include "Framework/CombatForgeTargetSensorComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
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

void ACombatForgePlayerCharacter::NotifyControllerChanged()
{
	if (CombatInput)
	{
		CombatInput->RemoveTickPrerequisiteActor(PreviousController);
		CombatInput->AddTickPrerequisiteActor(GetController());
	}
	Super::NotifyControllerChanged();
}

void ACombatForgePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	const UCombatForgeActionInput* Input = Cast<UCombatForgeActionInput>(CombatInput);
	bStateTreeDrivesMovementInput = Input && Input->HasMovementAxis();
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
