// Copyright Epic Games, Inc. All Rights Reserved.

#include "StateTreeCondition/CombatForgeCompareFloatAttribute.h"

#include "AbilitySystemComponent.h"
#include "Conditions/StateTreeConditionHelpers.h"
#include "Framework/CombatForgeCharacter.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeNodeDescriptionHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(CombatForgeCompareFloatAttribute)

#if WITH_EDITOR
#define LOCTEXT_NAMESPACE "CombatForgeCompareFloatAttribute"

FText FCombatForgeCompareFloatAttribute::GetDescription(const FGuid&, FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup&, EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	const FText AttributeText = InstanceData->Attribute.IsValid()
		? FText::FromString(InstanceData->Attribute.GetName())
		: LOCTEXT("None", "None");

	FText ComparedValueText;
	if (InstanceData->ComparisonSource == ECombatForgeAttributeComparisonSource::Attribute)
	{
		const FText ComparedAttributeText = InstanceData->ComparedAttribute.IsValid()
			? FText::FromString(InstanceData->ComparedAttribute.GetName())
			: LOCTEXT("None", "None");
		ComparedValueText = InstanceData->ComparedAttributeMultiplier == 1.0
			? ComparedAttributeText
			: FText::FormatNamed(LOCTEXT("ScaledAttribute", "{Attribute} * {Multiplier}"),
				TEXT("Attribute"), ComparedAttributeText,
				TEXT("Multiplier"), FText::AsNumber(InstanceData->ComparedAttributeMultiplier));
	}
	else
	{
		ComparedValueText = FText::AsNumber(InstanceData->Value);
	}

	const FText Description = FText::FormatNamed(LOCTEXT("Description", "{Attribute} {Operator} {Value}"),
		TEXT("Attribute"), AttributeText,
		TEXT("Operator"), UE::StateTree::DescHelpers::GetOperatorText(Operator, Formatting),
		TEXT("Value"), ComparedValueText);

	return bInvert
		? FText::FormatNamed(LOCTEXT("InvertedDescription", "NOT ({Description})"),
			TEXT("Description"), Description)
		: Description;
}

#undef LOCTEXT_NAMESPACE
#endif

bool FCombatForgeCompareFloatAttribute::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character == nullptr || !InstanceData.Attribute.IsValid())
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = InstanceData.Character->GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return false;
	}

	const double AttributeValue = AbilitySystemComponent->GetNumericAttribute(InstanceData.Attribute);
	double ComparedValue = InstanceData.Value;
	if (InstanceData.ComparisonSource == ECombatForgeAttributeComparisonSource::Attribute)
	{
		if (!InstanceData.ComparedAttribute.IsValid())
		{
			return false;
		}

		ComparedValue = AbilitySystemComponent->GetNumericAttribute(InstanceData.ComparedAttribute)
			* InstanceData.ComparedAttributeMultiplier;
	}

	return UE::StateTree::Conditions::CompareNumbers(AttributeValue, ComparedValue, Operator) ^ bInvert;
}
