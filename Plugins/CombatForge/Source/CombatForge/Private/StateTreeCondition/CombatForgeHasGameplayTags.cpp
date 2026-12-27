// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeHasGameplayTags.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "CombatForge.h"
#include "GameFramework/Actor.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeHasGameplayTags)

bool FCombatForgeHasGameplayTags::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr || InstanceData.Tags.IsEmpty())
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("No character"));
		return false;
	}

	const IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(InstanceData.Character);
	if (AbilitySystemInterface == nullptr)
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("No IAbilitySystemInterface"));
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = AbilitySystemInterface->GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		UE_LOG(LogCombatForge, Verbose, TEXT("No UAbilitySystemComponent"));
		return false;
	}

	return InstanceData.MatchType == ECombatForgeTagMatchType::All
		? AbilitySystemComponent->HasAllMatchingGameplayTags(InstanceData.Tags)
		: AbilitySystemComponent->HasAnyMatchingGameplayTags(InstanceData.Tags);
}
