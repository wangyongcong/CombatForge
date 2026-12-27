// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeTypes.h"
#include "AttributeSet.h"
#include "StateTreeConditionBase.h"
#include "CombatForgeCompareFloatAttribute.generated.h"

class ACombatForgeCharacter;

UENUM(BlueprintType)
enum class ECombatForgeAttributeComparisonSource : uint8
{
	Constant,
	Attribute
};

USTRUCT()
struct FCombatForgeCompareFloatAttributeInstanceData
{
	GENERATED_BODY()

	/** Character whose Ability System Component supplies the attribute value. */
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<ACombatForgeCharacter> Character = nullptr;

	/** Float gameplay attribute read from the character's Ability System Component. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayAttribute Attribute;

	/** Select whether the left attribute is compared against a constant or another attribute. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	ECombatForgeAttributeComparisonSource ComparisonSource = ECombatForgeAttributeComparisonSource::Constant;

	/** Constant compared against the current gameplay attribute value. */
	UPROPERTY(EditAnywhere, Category = "Parameter",
		meta = (EditCondition = "ComparisonSource == ECombatForgeAttributeComparisonSource::Constant", EditConditionHides))
	double Value = 0.0;

	/** Gameplay attribute used as the right-hand comparison value. */
	UPROPERTY(EditAnywhere, Category = "Parameter",
		meta = (EditCondition = "ComparisonSource == ECombatForgeAttributeComparisonSource::Attribute", EditConditionHides))
	FGameplayAttribute ComparedAttribute;

	/** Multiplier applied to the right-hand gameplay attribute before comparison. */
	UPROPERTY(EditAnywhere, Category = "Parameter",
		meta = (EditCondition = "ComparisonSource == ECombatForgeAttributeComparisonSource::Attribute", EditConditionHides))
	double ComparedAttributeMultiplier = 1.0;
};

USTRUCT(meta = (DisplayName = "Compare Float Attribute", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeCompareFloatAttribute : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeCompareFloatAttributeInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif

	/** Invert the float comparison result. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;

	/** Comparison applied between the current attribute value and the selected right-hand value. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (InvalidEnumValues = "IsTrue"))
	UE::StateTree::EComparisonOperator Operator = UE::StateTree::EComparisonOperator::Equal;
};
