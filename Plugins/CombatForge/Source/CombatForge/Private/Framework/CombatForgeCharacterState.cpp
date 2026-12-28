// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeCharacterState.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "StateTree/CombatForgeEventHandler.h"
#include "StateTreeExecutionContext.h"

namespace
{
	int32 FindInsertionIndex(const TArray<const FCombatForgeEventHandler*>& Handlers, const FCombatForgeEventHandler& Handler)
	{
		for (int32 Index = 0; Index < Handlers.Num(); ++Index)
		{
			const FCombatForgeEventHandler* ExistingHandler = Handlers[Index];
			if (ExistingHandler == nullptr)
			{
				return Index;
			}

			if (Handler.Priority > ExistingHandler->Priority)
			{
				return Index;
			}
		}

		return INDEX_NONE;
	}
}

void FCombatForgeEventHandlerQueue::RegisterEventHandler(const FCombatForgeEventHandler& Handler)
{
	if (!Handler.EventTag.IsValid())
	{
		return;
	}

	TArray<const FCombatForgeEventHandler*>& Handlers = HandlersByEvent.FindOrAdd(Handler.EventTag);
	if (Handler.Priority == 0)
	{
		Handlers.Add(&Handler);
	}
	else
	{
		const int32 InsertionIndex = FindInsertionIndex(Handlers, Handler);
		if (InsertionIndex == INDEX_NONE)
		{
			Handlers.Add(&Handler);
		}
		else
		{
			Handlers.Insert(&Handler, InsertionIndex);
		}
	}
}

void FCombatForgeEventHandlerQueue::UnregisterEventHandler(const FCombatForgeEventHandler& Handler)
{
	if (!Handler.EventTag.IsValid())
	{
		return;
	}

	if (TArray<const FCombatForgeEventHandler*>* Handlers = HandlersByEvent.Find(Handler.EventTag))
	{
		Handlers->RemoveSingle(&Handler);

		if (Handlers->IsEmpty())
		{
			HandlersByEvent.Remove(Handler.EventTag);
		}
	}
}

void FCombatForgeEventHandlerQueue::Reset()
{
	HandlersByEvent.Reset();
}

bool FCombatForgeEventHandlerQueue::ProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event, bool& bConsumeEvent) const
{
	const TArray<const FCombatForgeEventHandler*>* Handlers = HandlersByEvent.Find(Event->Tag);
	if (Handlers == nullptr)
	{
		return false;
	}

	bool bHandled = false;
	bConsumeEvent = false;
	for (const FCombatForgeEventHandler* RegisteredHandler : *Handlers)
	{
		if (!RegisteredHandler->OnProcessEvent(Character, Event))
		{
			continue;
		}

		bHandled = true;
		if (RegisteredHandler->bConsumeEvent)
		{
			bConsumeEvent = true;
			return true;
		}
	}

	return bHandled;
}

void UCombatForgeCharacterState::UpdateMovementInput(const FVector2D& Axis, double ControlYaw)
{
	bHasMovementInput = !Axis.IsNearlyZero();
	MovementInput = bHasMovementInput ? FVector2D(Axis.Y, Axis.X).GetRotated(ControlYaw) : FVector2D::ZeroVector;
}

void UCombatForgeCharacterState::UpdateAnimState(FCombatForgeCharacterAnimState& AnimState)
{
	AnimState.Velocity = Velocity;
	AnimState.StrafeDirection = StrafeDirection;
	AnimState.StrafeSpeed = StrafeSpeed;
	AnimState.StrafeState = StrafeState;
	AnimState.PlanarSpeedCmPerSecond = HorizontalSpeed;
	AnimState.LocalVelocity = FVector2D(HorizontalVelocity).GetRotated(-FacingYaw);
	AnimState.Acceleration = Acceleration;
	AnimState.FacingYaw = FacingYaw;
	AnimState.bIsGrounded = bIsGrounded;
	AnimState.bIsFalling = bIsFalling;
	AnimState.ApprovedGait = ApprovedGait;
	AnimState.HorizontalSpeed = NormalizedHorizontalSpeed;
	AnimState.FloorDistance = FloorDistance;
	AnimState.bIsCloseToFloor = bIsCloseToFloor;
	AnimState.bIsMoving = bIsMoving;
	AnimState.bIsSprinting = bIsSprinting;
	AnimState.bIsCrouching = bIsCrouching;
	AnimState.bIsJumping = bIsJumping;
	AnimState.bIsInAir = bIsInAir;
	AnimState.bIsStrafing = bIsStrafing;
	AnimState.IdleAnimIndex = IdleAnimIndex;
	AnimState.bHasMovementInput = bHasMovementInput;
}

bool UCombatForgeCharacterState::AddStateTag(const FGameplayTag Tag)
{
	if (!Tag.IsValid())
	{
		return false;
	}

	int32& Count = StateTagCounts.FindOrAdd(Tag);
	++Count;
	// CF_LOG("AddStateTag %s, Count: %d", *Tag.ToString(), Count);
	if (Count == 1 && !StateTagSuppressionCounts.Contains(Tag))
	{
		StateTags.AddTag(Tag);
		return true;
	}

	return false;
}

bool UCombatForgeCharacterState::RemoveStateTag(const FGameplayTag Tag)
{
	int32* Count = StateTagCounts.Find(Tag);
	if (Count == nullptr)
	{
		return false;
	}

	--(*Count);
	// CF_LOG("RemoveStateTag %s, Count: %d", *Tag.ToString(), *Count);
	if (*Count <= 0)
	{
		StateTagCounts.Remove(Tag);
		StateTags.RemoveTag(Tag);
		return true;
	}

	return false;
}

bool UCombatForgeCharacterState::HasStateTag(const FGameplayTag Tag, const bool bExactMatch) const
{
	return bExactMatch ? StateTags.HasTagExact(Tag) : StateTags.HasTag(Tag);
}

void UCombatForgeCharacterState::AdvanceHitReactionVariant()
{
	NextHitReactionVariant = NextHitReactionVariant == ECombatForgeHitReactionVariant::V1
		? ECombatForgeHitReactionVariant::V2
		: ECombatForgeHitReactionVariant::V1;
}

bool UCombatForgeCharacterState::SuppressStateTag(const FGameplayTag Tag)
{
	if (!Tag.IsValid())
	{
		return false;
	}

	int32& SuppressionCount = StateTagSuppressionCounts.FindOrAdd(Tag);
	++SuppressionCount;
	if (SuppressionCount == 1)
	{
		const bool bWasActive = StateTags.HasTagExact(Tag);
		StateTags.RemoveTag(Tag);
		return bWasActive;
	}

	return false;
}

bool UCombatForgeCharacterState::UnsuppressStateTag(const FGameplayTag Tag)
{
	int32* SuppressionCount = StateTagSuppressionCounts.Find(Tag);
	if (SuppressionCount == nullptr)
	{
		return false;
	}

	--(*SuppressionCount);
	if (*SuppressionCount > 0)
	{
		return false;
	}

	StateTagSuppressionCounts.Remove(Tag);
	const int32* OwnerCount = StateTagCounts.Find(Tag);
	if (OwnerCount != nullptr && *OwnerCount > 0)
	{
		StateTags.AddTag(Tag);
		return true;
	}

	return false;
}
