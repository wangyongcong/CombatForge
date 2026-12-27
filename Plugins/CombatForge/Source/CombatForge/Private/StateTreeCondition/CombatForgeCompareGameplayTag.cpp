// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeCompareGameplayTag.h"

#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeCompareGameplayTag)

#if WITH_EDITOR
#define LOCTEXT_NAMESPACE "CombatForgeCompareGameplayTag"

FText FCombatForgeCompareGameplayTag::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	FText ValueText = BindingLookup.GetBindingSourceDisplayName(
		FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, Value)), Formatting);
	if (ValueText.IsEmpty())
	{
		ValueText = InstanceData->Value.IsValid()
			? FText::FromString(InstanceData->Value.ToString())
			: LOCTEXT("None", "None");
	}

	const FText ExpectedTagText = InstanceData->ExpectedTag.IsValid()
		? FText::FromString(InstanceData->ExpectedTag.ToString())
		: LOCTEXT("None", "None");
	const FText ComparisonText = bExactMatch
		? LOCTEXT("ExactlyMatches", "exactly matches")
		: LOCTEXT("Matches", "matches");

	return FText::FormatNamed(LOCTEXT("Description", "{Value} {Comparison} {ExpectedTag}"),
		TEXT("Value"), ValueText,
		TEXT("Comparison"), ComparisonText,
		TEXT("ExpectedTag"), ExpectedTagText);
}

#undef LOCTEXT_NAMESPACE
#endif

bool FCombatForgeCompareGameplayTag::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	return bExactMatch
		? InstanceData.Value.MatchesTagExact(InstanceData.ExpectedTag)
		: InstanceData.Value.MatchesTag(InstanceData.ExpectedTag);
}
