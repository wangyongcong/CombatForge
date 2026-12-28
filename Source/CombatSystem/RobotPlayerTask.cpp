#include "RobotPlayerTask.h"
#include "RobotPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Common/CombatForgeGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/CombatForgeActionInput.h"
#include "StateTreeTask/CombatForgeTaskGroundMove.h"
#include "StateTreeExecutionContext.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(RobotDodge, "CombatSystem.Event.Dodge");

static void StartRobotAction(ARobotPlayerCharacter& Player, FGameplayTag Action)
{
	const UCombatForgeCharacterState& State = Player.GetCharacterState();
	const bool bDirectedEvade = Action == RobotDodge && State.bHasMovementInput;
	FRotator Facing = Player.GetActorRotation();
	if (bDirectedEvade)
	{
		Facing = FVector(State.MovementInput, 0.0).ToOrientationRotator();
		const double Angle = FRotator::NormalizeAxis(Facing.Yaw - Player.GetControlRotation().Yaw);
		if (Player.ClassifyStrafeDirection(Angle) == EStrafeDirectionType::BACK)
		{
			// The backflip travels opposite the character's facing.
			Facing.Yaw = FRotator::NormalizeAxis(Facing.Yaw + 180.0);
		}
		else
		{
			Action = CombatForgeTags::CombatForge_Event_Roll;
		}
	}

	if (Player.Actions.Contains(Action))
	{
		Player.SetCurrentStateTag(Action);
		if (Player.GetAbilitySystemComponent()->TryActivateAbility(Player.ActionHandle) && bDirectedEvade)
		{
			Player.SetActorRotation(Facing);
		}
	}
}

static void ProcessRobotActions(ARobotPlayerCharacter& Player, FRobotPlayerTaskInstanceData& Data, bool bGrounded)
{
	using namespace CombatForgeTags;
	if (!Data.bGuardHeld)
	{
		Player.SetCurrentStateTag(bGrounded ? FGameplayTag() : CombatForge_State_Jump);
	}

	const auto Events = Player.ActionsInput->GetPendingEvents();
	if (!Events.IsEmpty())
	{
		const FGameplayTag Event = Events[0].EventTag;
		Player.ActionsInput->ConsumePendingEvent(0);
		if (Event == CombatForge_Event_GuardStopped)
		{
			Data.bGuardHeld = false;
			Player.SetCurrentStateTag(FGameplayTag());
		}
		else if (bGrounded && !Data.bGuardHeld)
		{
			if (Event == CombatForge_Event_Jump)
			{
				Player.Jump();
			}
			else if (Event == CombatForge_Event_GuardStarted)
			{
				Data.bGuardHeld = true;
				Player.SetCurrentStateTag(CombatForge_State_Guard);
			}
			else
			{
				StartRobotAction(Player, Event);
			}
		}
	}
}

EStateTreeRunStatus FRobotPlayerTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	ARobotPlayerCharacter& Player = *CastChecked<ARobotPlayerCharacter>(&*Context.GetOwner());
	UCombatForgeCharacterState& State = *Player.GetSharedCharacterState();
	const UCharacterMovementComponent* Movement = Player.GetCharacterMovement();
	const bool bGrounded = Movement->IsMovingOnGround();
	if (!Player.GetAbilitySystemComponent()->FindAbilitySpecFromHandle(Player.ActionHandle)->IsActive())
	{
		ProcessRobotActions(Player, Context.GetInstanceData(*this), bGrounded);
	}

	if (State.bHasLookInput)
	{
		Player.AddControllerYawInput(State.LookInput.X);
		Player.AddControllerPitchInput(State.LookInput.Y);
	}
	if (State.bWantsCrouch != Movement->bWantsToCrouch && (bGrounded || !State.bWantsCrouch))
	{
		Player.SetCharacterStateCrouching(State.bWantsCrouch);
	}
	State.bIsMoving = State.bHasMovementInput;
	FCombatForgeTaskGroundMove::ApplyMovement(Player, 1.0f, bGrounded && !State.CurrentStateTag.IsValid());
	return EStateTreeRunStatus::Running;
}
