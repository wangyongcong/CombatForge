// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskResolveInputAbility.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "Framework/CombatForgeCharacterState.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskResolveInputAbility)

FCombatForgeTaskResolveInputAbility::FCombatForgeTaskResolveInputAbility()
{
	bShouldCallTick = true;
	bShouldCallTickOnlyOnEvents = true;
	bShouldCopyBoundPropertiesOnTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FCombatForgeTaskResolveInputAbility::Tick(FStateTreeExecutionContext& Context,
	const float DeltaTime) const
{
	(void)DeltaTime;

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	ACombatForgeCharacter* Character = InstanceData.Character;
	if (Character == nullptr)
	{
		return EStateTreeRunStatus::Failed;
	}

	bool bActivatedAbility = false;
	ForEachCombatEvent(Context, Character, [this, &Context, Character, &bActivatedAbility](
		const FStateTreeSharedEvent& Event) -> EStateTreeLoopEvents
	{
		if (bActivatedAbility)
		{
			return EStateTreeLoopEvents::Next;
		}

		const FCombatForgeAbilityTagList* AbilityTagList = AbilityMappings.Find(Event->Tag);
		if (AbilityTagList == nullptr)
		{
			return EStateTreeLoopEvents::Next;
		}

		for (const FGameplayTag AbilityTag : AbilityTagList->AbilityTags)
		{
			if (!AbilityTag.IsValid() || !TryActivateAbility(Character, AbilityTag))
			{
				continue;
			}

			// Input recorded during the previous combo must not chain into a newly started one.
			Character->GetSharedCharacterState()->InputBuffer.Empty();

			bActivatedAbility = true;
			RequestAbilityTransition(Context);
			return EStateTreeLoopEvents::Consume;
		}

		return EStateTreeLoopEvents::Next;
	});

	return EStateTreeRunStatus::Running;
}

bool FCombatForgeTaskResolveInputAbility::TryActivateAbility(ACombatForgeCharacter* Character,
	const FGameplayTag AbilityTag) const
{
	UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return false;
	}

	FGameplayTagContainer AbilityTags;
	AbilityTags.AddTag(AbilityTag);
	return AbilitySystemComponent->TryActivateAbilitiesByTag(AbilityTags);
}

void FCombatForgeTaskResolveInputAbility::RequestAbilityTransition(FStateTreeExecutionContext& Context) const
{
	if (!TransitionTarget.StateHandle.IsValid())
	{
		return;
	}

	Context.RequestTransition(TransitionTarget.StateHandle, EStateTreeTransitionPriority::Normal,
		TransitionTarget.Fallback);
}
