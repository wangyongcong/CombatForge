// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "CombatForgeDeveloperSettings.generated.h"

UCLASS(config = EditorPerProjectUserSettings, meta = (DisplayName = "Combat Forge"))
class COMBATFORGE_API UCombatForgeDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override;
	virtual FName GetCategoryName() const override;

#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual FText GetSectionDescription() const override;
#endif

	UPROPERTY(config, EditAnywhere, Category = "AI Debug")
	bool bShowAIMovementGoal = false;

	UPROPERTY(config, EditAnywhere, Category = "Trace Target Debug")
	bool bShowTraceTarget = false;

	UPROPERTY(config, EditAnywhere, Category = "Trace Target Debug", meta = (ClampMin = "0.0"))
	float TraceTargetDebugDuration = 0.0f;

	UPROPERTY(config, EditAnywhere, Category = "Trace Target Debug", meta = (ClampMin = "0.0"))
	float TraceTargetDebugPyramidSize = 10.0f;

	UPROPERTY(config, EditAnywhere, Category = "Trace Target Debug", meta = (ClampMin = "0.0"))
	float TraceTargetDebugPyramidTopOffset = 50.0f;
};
