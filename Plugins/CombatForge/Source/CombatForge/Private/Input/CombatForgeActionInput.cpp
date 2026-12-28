// Fill out your copyright notice in the Description page of Project Settings.


#include "Input/CombatForgeActionInput.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Common/CombatForgeGameplayTags.h"

static bool IsLocomotionButton(FGameplayTag Tag)
{
	using namespace CombatForgeTags;
	return Tag == CombatForge_Input_Walk || Tag == CombatForge_Input_Sprint || Tag == CombatForge_Input_Crouch;
}

UCombatForgeActionInput::UCombatForgeActionInput()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatForgeActionInput::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ACombatForgeCharacter>(GetOwner());
}

void UCombatForgeActionInput::BindEnhancedInput(UEnhancedInputComponent* EnhancedInputComponent)
{
	if (EnhancedInputComponent == nullptr)
	{
		return;
	}

	MovementAxis.Reset();
	LookAxis.Reset();

	// Direction inputs
	for (const FCombatForgeInputTagBinding& Binding : InputDirectionBindings)
	{
		if (Binding.InputAction != nullptr && Binding.EventTag.IsValid())
		{
			const bool bMove = Binding.EventTag == CombatForgeTags::CombatForge_Event_Move;
			if (bMove || Binding.EventTag == CombatForgeTags::CombatForge_Event_Look)
			{
				if (!ensureMsgf(Cast<ACombatForgeCharacter>(GetOwner()), TEXT("StateTree axes require a CombatForge character.")))
				{
					continue;
				}
				(bMove ? MovementAxis : LookAxis) = FVector2D::ZeroVector;
				for (ETriggerEvent Trigger : { ETriggerEvent::Triggered, ETriggerEvent::Completed, ETriggerEvent::Canceled })
				{
					EnhancedInputComponent->BindAction(Binding.InputAction.Get(), Trigger, this, &UCombatForgeActionInput::HandleAxis, bMove);
				}
			}
			else if (Binding.EventTag == CombatForgeTags::CombatForge_Input_Move)
			{
				EnhancedInputComponent->BindAction(Binding.InputAction, ETriggerEvent::Triggered, this, &UCombatForgeActionInput::HandleInputMove);
			}
			else if (Binding.EventTag == CombatForgeTags::CombatForge_Input_Look)
			{
				EnhancedInputComponent->BindAction(Binding.InputAction, ETriggerEvent::Triggered, this, &UCombatForgeActionInput::HandleInputLook);
			}
		}
	}
	
	// Action inputs
	for (const FCombatForgeInputTagBinding& Binding : InputActionBindings)
	{
		if (Binding.InputAction != nullptr && Binding.EventTag.IsValid())
		{
			EnhancedInputComponent->BindAction(Binding.InputAction.Get(), ETriggerEvent::Started, this, &UCombatForgeActionInput::HandleInputAction);
			EnhancedInputComponent->BindAction(Binding.InputAction.Get(), ETriggerEvent::Completed, this, &UCombatForgeActionInput::HandleInputCompleted);
			EnhancedInputComponent->BindAction(Binding.InputAction.Get(), ETriggerEvent::Canceled, this, &UCombatForgeActionInput::HandleInputCanceled);
		}
	}
}

void UCombatForgeActionInput::SetInputActionBinding(const UInputAction* InputAction, const FGameplayTag& EventTag)
{
	if (InputAction == nullptr || !EventTag.IsValid())
	{
		return;
	}

	for (FCombatForgeInputTagBinding& Binding : InputActionBindings)
	{
		if (Binding.InputAction == InputAction)
		{
			Binding.EventTag = EventTag;
			Binding.bHeld = false;
			Binding.ReleaseFrame = INDEX_NONE;
			return;
		}
	}

	FCombatForgeInputTagBinding& NewBinding = InputActionBindings.AddDefaulted_GetRef();
	NewBinding.InputAction = const_cast<UInputAction*>(InputAction);
	NewBinding.EventTag = EventTag;
}

void UCombatForgeActionInput::ClearInputActionBindings()
{
	InputActionBindings.Reset();
}

bool UCombatForgeActionInput::EmitBoundInputEvent(const UInputAction* InputAction, ETriggerEvent TriggerEvent)
{
	for (FCombatForgeInputTagBinding& Binding : InputActionBindings)
	{
		if (Binding.InputAction != InputAction || !Binding.EventTag.IsValid())
		{
			continue;
		}

		FGameplayTag EventTag = Binding.EventTag;
		if (TriggerEvent == ETriggerEvent::Started)
		{
			Binding.bHeld = true;
		}
		else if (TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled)
		{
			if (Binding.bHeld)
			{
				Binding.bHeld = false;
				Binding.ReleaseFrame = GetInputFrame();
			}
			EventTag = TriggerEvent == ETriggerEvent::Completed ? Binding.CompletedTag : Binding.CanceledTag;
		}

		if (IsLocomotionButton(Binding.EventTag))
		{
			return true;
		}
		if (!EventTag.IsValid())
		{
			return false;
		}
		EmitInputEvent(EventTag, Binding.BufferFrames, AllocateInputId());
		return true;
	}
	return false;
}

bool UCombatForgeActionInput::IsStartedTagActive(FGameplayTag Tag) const
{
	return IsStartedTagActiveOrRecentlyReleased(Tag, 0.0f);
}

bool UCombatForgeActionInput::IsStartedTagActiveOrRecentlyReleased(FGameplayTag Tag, float GraceSeconds) const
{
	for (const FCombatForgeInputTagBinding& Binding : InputActionBindings)
	{
		if (Binding.EventTag != Tag)
		{
			continue;
		}
		if (Binding.bHeld || (GraceSeconds > 0.0f && Binding.ReleaseFrame != INDEX_NONE
			&& static_cast<float>((GetInputFrame() - Binding.ReleaseFrame) * StepSeconds) <= GraceSeconds))
		{
			return true;
		}
	}
	return false;
}

bool UCombatForgeActionInput::TriggerInputAction(const UInputAction* InputAction)
{
	return EmitBoundInputEvent(InputAction, ETriggerEvent::None);
}

void UCombatForgeActionInput::HandleAxis(const FInputActionInstance& Action, bool bMove)
{
	(bMove ? MovementAxis : LookAxis) = Action.GetTriggerEvent() == ETriggerEvent::Triggered
		? Action.GetValue().Get<FVector2D>() : FVector2D::ZeroVector;
}

void UCombatForgeActionInput::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!MovementAxis && !LookAxis)
	{
		return;
	}

	UCombatForgeCharacterState* State = OwnerCharacter->GetSharedCharacterState();
	const AController* Controller = OwnerCharacter->GetController();
	if (MovementAxis)
	{
		if (!Controller)
		{
			MovementAxis = FVector2D::ZeroVector;
			for (FCombatForgeInputTagBinding& Binding : InputActionBindings)
			{
				if (IsLocomotionButton(Binding.EventTag))
				{
					Binding.bHeld = false;
				}
			}
		}
		using namespace CombatForgeTags;
		State->RequestedGait = IsStartedTagActive(CombatForge_Input_Walk) ? ECombatForgeGait::Walk
			: IsStartedTagActive(CombatForge_Input_Sprint) ? ECombatForgeGait::Sprint : ECombatForgeGait::Run;
		State->bWantsCrouch = IsStartedTagActive(CombatForge_Input_Crouch);
		State->UpdateMovementInput(MovementAxis.GetValue(), Controller ? Controller->GetControlRotation().Yaw : 0.0);
	}
	if (LookAxis)
	{
		if (!Controller)
		{
			LookAxis = FVector2D::ZeroVector;
		}
		State->LookInput = LookAxis.GetValue();
		State->bHasLookInput = !State->LookInput.IsNearlyZero();
	}
}

void UCombatForgeActionInput::HandleInputMove(const FInputActionValue& Value)
{
	AController* Controller = OwnerCharacter->GetController();
	if (Controller != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		FVector2D MovementVector = Value.Get<FVector2D>();
		OwnerCharacter->AddMovementInput(ForwardDirection, MovementVector.Y);
		OwnerCharacter->AddMovementInput(RightDirection, MovementVector.X);
	}
}

void UCombatForgeActionInput::HandleInputLook(const FInputActionValue& Value)
{
	AController* Controller = OwnerCharacter->GetController();
	if (Controller != nullptr)
	{
		// input is a Vector2D
		FVector2D LookAxisVector = Value.Get<FVector2D>();

		// add yaw and pitch input to controller
		OwnerCharacter->AddControllerYawInput(LookAxisVector.X);
		OwnerCharacter->AddControllerPitchInput(LookAxisVector.Y);
	}
}

void UCombatForgeActionInput::HandleInputAction(const FInputActionInstance& ActionInstance)
{
	EmitBoundInputEvent(ActionInstance.GetSourceAction(), ETriggerEvent::Started);
}

void UCombatForgeActionInput::HandleInputCompleted(const FInputActionInstance& ActionInstance)
{
	EmitBoundInputEvent(ActionInstance.GetSourceAction(), ETriggerEvent::Completed);
}

void UCombatForgeActionInput::HandleInputCanceled(const FInputActionInstance& ActionInstance)
{
	EmitBoundInputEvent(ActionInstance.GetSourceAction(), ETriggerEvent::Canceled);
}

