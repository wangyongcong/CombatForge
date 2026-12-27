// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeTask/CombatForgeTaskEndAbility.h"

#include "AbilitySystemComponent.h"
#include "Framework/CombatForgeCharacter.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeTaskEndAbility)

FCombatForgeTaskEndAbility::FCombatForgeTaskEndAbility()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnExitState = false;
}

void FCombatForgeTaskEndAbility::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (ACombatForgeCharacter* Character = InstanceData.Character)
	{
		if (AbilityTag.IsValid())
		{
			if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
			{
				FGameplayTagContainer AbilityTags;
				AbilityTags.AddTag(AbilityTag);
				AbilitySystemComponent->CancelAbilities(&AbilityTags, nullptr, nullptr);
			}
		}
	}
	FCombatForgeTaskBase::ExitState(Context, Transition);
}
