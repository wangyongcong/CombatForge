// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "CombatForgeGameplayMessages.generated.h"

class AActor;

namespace CombatForgeMessages
{
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayMessage_HealthChanged);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayMessage_PostureChanged);
}

USTRUCT(BlueprintType)
struct COMBATFORGE_API FMessageHealthChanged
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	TObjectPtr<AActor> Target = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float OldHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float NewHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float MaxHealth = 0.0f;
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FMessagePostureChanged
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	TObjectPtr<AActor> Target = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float OldPosture = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float NewPosture = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Message")
	float MaxPosture = 0.0f;
};
