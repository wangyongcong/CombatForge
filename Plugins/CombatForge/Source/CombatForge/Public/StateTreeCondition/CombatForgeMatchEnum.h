// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "StateTreeAnyEnum.h"
#include "StateTreeConditionBase.h"
#include "CombatForgeMatchEnum.generated.h"

USTRUCT()
struct FCombatForgeMatchEnumInstanceData
{
	GENERATED_BODY()

	/** Runtime enum value tested by this condition. */
	UPROPERTY(EditAnywhere, Category = "Input", meta = (AllowAnyBinding))
	FStateTreeAnyEnum Value;

	/** Enum values that pass this condition when at least one matches Value. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	TArray<FStateTreeAnyEnum> Values;
};

USTRUCT(meta = (DisplayName = "Match Enum", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeMatchEnum : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeMatchEnumInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

	/** Invert the enum match result. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
	virtual void OnBindingChanged(const FGuid& ID, FStateTreeDataView InstanceData,
		const FPropertyBindingPath& SourcePath, const FPropertyBindingPath& TargetPath,
		const IStateTreeBindingLookup& BindingLookup) override;
	virtual void PostEditInstanceDataChangeChainProperty(const FPropertyChangedChainEvent& PropertyChangedEvent,
		FStateTreeDataView InstanceDataView) override;
#endif
};
