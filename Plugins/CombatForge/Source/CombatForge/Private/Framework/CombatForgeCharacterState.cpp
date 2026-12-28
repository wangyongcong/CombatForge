// Copyright Epic Games, Inc. All Rights Reserved.

#include "Framework/CombatForgeCharacterState.h"

#include "CombatForge.h"
#include "Framework/CombatForgeCharacter.h"
#include "StateTree/CombatForgeEventHandler.h"
#include "StateTreeExecutionContext.h"

FDelegateHandle FCombatForgeEventHandlerQueue::RegisterEventHandler(FConstStructView HandlerData)
{
	const FCombatForgeEventHandler* Handler = HandlerData.GetPtr<FCombatForgeEventHandler>();
	if (!ensureMsgf(Handler, TEXT("CombatForge event handler has no valid type.")) || !Handler->EventTag.IsValid())
	{
		return {};
	}

	const FDelegateHandle Handle(FDelegateHandle::GenerateNewHandle);
	FHandlerList& List = HandlersByEvent.FindOrAdd(Handler->EventTag);
	const int32 Index = Handler->Priority == 0 ? INDEX_NONE : List.IndexOfByPredicate([this, Handler](FDelegateHandle Existing)
	{
		return Handler->Priority > Handlers.FindChecked(Existing).Get<FCombatForgeEventHandler>().Priority;
	});
	Handlers.Add(Handle, FConstSharedStruct::Make(HandlerData.GetScriptStruct(), HandlerData.GetMemory()));
	List.Insert(Handle, Index == INDEX_NONE ? List.Num() : Index);
	return Handle;
}

void FCombatForgeEventHandlerQueue::UnregisterEventHandler(FDelegateHandle Handle)
{
	FConstSharedStruct Removed;
	if (Handlers.RemoveAndCopyValue(Handle, Removed))
	{
		const FGameplayTag Tag = Removed.Get<FCombatForgeEventHandler>().EventTag;
		FHandlerList& List = HandlersByEvent.FindChecked(Tag);
		List.RemoveSingle(Handle);
		if (List.IsEmpty())
		{
			HandlersByEvent.Remove(Tag);
		}
	}
}

void FCombatForgeEventHandlerQueue::Reset()
{
	HandlersByEvent.Reset();
	Handlers.Reset();
}

bool FCombatForgeEventHandlerQueue::ProcessEvent(ACombatForgeCharacter* Character, const FStateTreeSharedEvent& Event, bool& bConsumeEvent) const
{
	const FHandlerList* List = HandlersByEvent.Find(Event->Tag);
	if (!List)
	{
		return false;
	}

	// Callbacks can change the queue. Freeze the order and pin only the handler being called.
	const FHandlerList Snapshot = *List;
	bool bHandled = false;
	bConsumeEvent = false;
	for (FDelegateHandle Handle : Snapshot)
	{
		const FConstSharedStruct* Entry = Handlers.Find(Handle);
		if (!Entry)
		{
			continue;
		}

		const FConstSharedStruct Pinned = *Entry;
		const FCombatForgeEventHandler& Handler = Pinned.Get<FCombatForgeEventHandler>();
		if (Handler.OnProcessEvent(Character, Event))
		{
			bHandled = true;
			if (Handler.bConsumeEvent)
			{
				bConsumeEvent = true;
				break;
			}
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
