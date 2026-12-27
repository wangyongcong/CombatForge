// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "StateTreeConditionBase.h"
#include "CombatForgeHasGameplayTags.generated.h"

class AActor;

UENUM(BlueprintType)
enum class ECombatForgeTagMatchType : uint8
{
	Any,
	All
};

USTRUCT()
struct FCombatForgeHasTagsInstanceData
{
	GENERATED_BODY()

	/** Actor implementing IAbilitySystemInterface whose Ability System Component is queried. */
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AActor> Character = nullptr;

	/** Whether any tag or every tag must be present on the actor's Ability System Component. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	ECombatForgeTagMatchType MatchType = ECombatForgeTagMatchType::Any;

	/** Tags tested against the actor's Ability System Component. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	FGameplayTagContainer Tags;
};

USTRUCT(meta = (DisplayName = "Has Gameplay Tags", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeHasGameplayTags : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FCombatForgeHasTagsInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
