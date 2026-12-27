// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeMatchEnum.h"

#include "StateTreeExecutionContext.h"
#include "UObject/EnumProperty.h"
#include "UObject/UnrealType.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeMatchEnum)

#if WITH_EDITOR
#define LOCTEXT_NAMESPACE "CombatForgeMatchEnum"

namespace
{
void SynchronizeCandidateEnumTypes(FCombatForgeMatchEnumInstanceData& InstanceData)
{
	for (FStateTreeAnyEnum& Candidate : InstanceData.Values)
	{
		if (Candidate.Enum != InstanceData.Value.Enum)
		{
			Candidate.Initialize(InstanceData.Value.Enum);
		}
	}
}
}

FText FCombatForgeMatchEnum::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	FText ValueText = BindingLookup.GetBindingSourceDisplayName(
		FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, Value)), Formatting);
	if (ValueText.IsEmpty())
	{
		ValueText = InstanceData->Value.Enum
			? InstanceData->Value.Enum->GetDisplayNameTextByValue(InstanceData->Value.Value)
			: LOCTEXT("None", "None");
	}

	TArray<FText> CandidateTexts;
	CandidateTexts.Reserve(InstanceData->Values.Num());
	for (const FStateTreeAnyEnum& Candidate : InstanceData->Values)
	{
		CandidateTexts.Add(Candidate.Enum
			? Candidate.Enum->GetDisplayNameTextByValue(Candidate.Value)
			: LOCTEXT("None", "None"));
	}

	const FText CandidatesText = CandidateTexts.IsEmpty()
		? LOCTEXT("EmptySet", "(none)")
		: FText::Join(LOCTEXT("ListSeparator", ", "), CandidateTexts);
	const FText MatchText = bInvert
		? LOCTEXT("NotAnyOf", "is not any of")
		: LOCTEXT("AnyOf", "is any of");

	return FText::FormatNamed(LOCTEXT("Description", "{Value} {Match} [{Candidates}]"),
		TEXT("Value"), ValueText,
		TEXT("Match"), MatchText,
		TEXT("Candidates"), CandidatesText);
}
#endif

bool FCombatForgeMatchEnum::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const bool bMatched = InstanceData.Values.Contains(InstanceData.Value);
	return bMatched ^ bInvert;
}

#if WITH_EDITOR
void FCombatForgeMatchEnum::OnBindingChanged(const FGuid& ID, FStateTreeDataView InstanceData,
	const FPropertyBindingPath& SourcePath, const FPropertyBindingPath& TargetPath,
	const IStateTreeBindingLookup& BindingLookup)
{
	if (!TargetPath.GetStructID().IsValid() || TargetPath.IsPathEmpty()
		|| TargetPath.GetSegments().Last().GetName() != GET_MEMBER_NAME_CHECKED(FInstanceDataType, Value))
	{
		return;
	}

	FInstanceDataType& Instance = InstanceData.GetMutable<FInstanceDataType>();
	UEnum* NewEnum = nullptr;
	if (const FProperty* LeafProperty = BindingLookup.GetPropertyPathLeafProperty(SourcePath))
	{
		if (const FByteProperty* ByteProperty = CastField<FByteProperty>(LeafProperty))
		{
			NewEnum = ByteProperty->GetIntPropertyEnum();
		}
		else if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(LeafProperty))
		{
			NewEnum = EnumProperty->GetEnum();
		}
	}

	if (Instance.Value.Enum != NewEnum)
	{
		Instance.Value.Initialize(NewEnum);
	}

	SynchronizeCandidateEnumTypes(Instance);
}

void FCombatForgeMatchEnum::PostEditInstanceDataChangeChainProperty(
	const FPropertyChangedChainEvent& PropertyChangedEvent, FStateTreeDataView InstanceDataView)
{
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(FInstanceDataType, Values))
	{
		FInstanceDataType& InstanceData = InstanceDataView.GetMutable<FInstanceDataType>();
		SynchronizeCandidateEnumTypes(InstanceData);
	}
}
#undef LOCTEXT_NAMESPACE
#endif
