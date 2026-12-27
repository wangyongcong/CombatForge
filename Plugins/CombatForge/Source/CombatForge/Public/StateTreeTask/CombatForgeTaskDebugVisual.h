// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CombatForgeTaskBase.h"
#include "StateTreeTaskBase.h"
#include "CombatForgeTaskDebugVisual.generated.h"

enum class EStateTreeRunStatus : uint8;

USTRUCT(meta = (DisplayName = "Debug Visual", Category = "CombatForge"))
struct COMBATFORGE_API FCombatForgeTaskDebugVisual : public FCombatForgeTaskBase
{
	GENERATED_BODY()

	FCombatForgeTaskDebugVisual();

	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	UPROPERTY(EditAnywhere, Category = "Debug")
	FVector WorldOffset = FVector(0.0f, 0.0f, 100.0f);

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0.0"))
	float LineLengthScale = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0.0"))
	float LineThickness = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0.0"))
	float ArrowHeadLength = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Debug")
	uint8 bDrawText : 1 = true;

	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ClampMin = "0.0"))
	float TextZOffset = 25.0f;

	UPROPERTY(EditAnywhere, Category = "Debug")
	FLinearColor ActiveColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, Category = "Debug")
	FLinearColor InactiveColor = FLinearColor::Red;
};
