#include "RobotPlayerTask.h"
#include "RobotPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Common/CombatForgeGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/CombatForgeActionInput.h"
#include "StateTreeExecutionContext.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(RobotDodge, "CombatSystem.Event.Dodge");

EStateTreeRunStatus FRobotPlayerTask::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	using namespace CombatForgeTags;
	ARobotPlayerCharacter& Player = *CastChecked<ARobotPlayerCharacter>(&*Context.GetOwner());
	if (Player.GetAbilitySystemComponent()->FindAbilitySpecFromHandle(Player.ActionHandle)->IsActive())
	{
		return EStateTreeRunStatus::Running;
	}

	FInstanceDataType& Data = Context.GetInstanceData(*this);
	const bool bGrounded = Player.GetCharacterMovement()->IsMovingOnGround();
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
			else if (Player.Actions.Contains(Event))
			{
				Player.SetCurrentStateTag(Event);
				Player.GetAbilitySystemComponent()->TryActivateAbility(Player.ActionHandle);
			}
		}
	}
	return EStateTreeRunStatus::Running;
}
