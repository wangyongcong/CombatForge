// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatForgeTypes.generated.h"

class UAnimSequence;

UENUM(BlueprintType)
enum class ECombatForgeTeamId : uint8
{
	Player = 0,
	Enemy = 1,
	FriendlyNpc = 2,
	NeutralNpc = 3,
	NoTeam = 255 UMETA(Hidden),
};

UENUM(BlueprintType)
enum class ECombatForgeDirection : uint8
{
	Front UMETA(DisplayName = "Front"),
	Back UMETA(DisplayName = "Back"),
	Left UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right"),
	FrontLeft UMETA(DisplayName = "Front Left"),
	FrontRight UMETA(DisplayName = "Front Right"),
	BackLeft UMETA(DisplayName = "Back Left"),
	BackRight UMETA(DisplayName = "Back Right")
};

USTRUCT(BlueprintType)
struct FCombatForgeRandomAnimEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequence> Sequence = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	int32 MinLoopCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	int32 MaxLoopCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float BlendTime = 0.2f;
};
