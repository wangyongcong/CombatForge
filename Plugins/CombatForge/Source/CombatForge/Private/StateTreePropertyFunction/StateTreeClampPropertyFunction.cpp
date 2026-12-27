// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreePropertyFunction/StateTreeClampPropertyFunction.h"

#include "Math/UnrealMathUtility.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeNodeDescriptionHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(StateTreeClampPropertyFunction)

#define LOCTEXT_NAMESPACE "StateTree"

void FStateTreeClampPropertyFunction::Execute(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.Result = FMath::Clamp(InstanceData.Input, InstanceData.Min, InstanceData.Max);
}

#if WITH_EDITOR
FText FStateTreeClampPropertyFunction::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType& InstanceData = InstanceDataView.Get<FInstanceDataType>();

	FText InputValueText = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, Input)), Formatting);
	if (InputValueText.IsEmpty())
	{
		InputValueText = UE::StateTree::DescHelpers::GetText(InstanceData.Input, Formatting);
	}

	FText MinValueText = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, Min)), Formatting);
	if (MinValueText.IsEmpty())
	{
		MinValueText = UE::StateTree::DescHelpers::GetText(InstanceData.Min, Formatting);
	}

	FText MaxValueText = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, Max)), Formatting);
	if (MaxValueText.IsEmpty())
	{
		MaxValueText = UE::StateTree::DescHelpers::GetText(InstanceData.Max, Formatting);
	}

	const FText IntervalText = UE::StateTree::DescHelpers::GetIntervalText(MinValueText, MaxValueText, Formatting);
	const FText Format = Formatting == EStateTreeNodeFormatting::RichText
		? LOCTEXT("ClampRich", "<s>Clamp</>({Input}<s>,</> {Interval})")
		: LOCTEXT("Clamp", "Clamp({Input}, {Interval})");

	return FText::FormatNamed(Format,
		TEXT("Input"), InputValueText,
		TEXT("Interval"), IntervalText);
}
#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
