// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "StateTreeConditionBase.h"
#include "CombatForgeCompareGameplayTag.generated.h"

USTRUCT()
struct FCombatForgeCompareGameplayTagInstanceData
{
	GENERATED_BODY()

	/** Runtime gameplay tag being tested. */
	UPROPERTY(EditAnywhere, Category = "Input", meta = (AllowAnyBinding))
	FGameplayTag Value;

	/** Gameplay tag Value is compared against. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayTag ExpectedTag;
};

USTRUCT(meta = (DisplayName = "Compare Gameplay Tag", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeCompareGameplayTag : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeCompareGameplayTagInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

	/** Require Value and ExpectedTag to be identical instead of allowing Value to match a child of ExpectedTag. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bExactMatch = false;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
