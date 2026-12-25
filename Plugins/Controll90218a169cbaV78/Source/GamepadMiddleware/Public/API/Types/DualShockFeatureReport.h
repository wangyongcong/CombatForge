// Copyright (c) 2026 Rafael Valoto. All rights reserved.
// Created for: GamepadMiddleware - Seamless PC and Console integration for controllers in Unreal Engine.
// Planned Release Year: 2026

#pragma once

#include "CoreMinimal.h"
#include "DualShockFeatureReport.generated.h"

/**
 * @brief Represents the feature report for DualShock gamepad devices using the Sony gamepad interface.
 *
 * This structure is derived from the IFeatureReport interface and is designed to encapsulate
 * device-specific feature reports (input status, configurations, or other data) that can be
 * utilized in the context of DualShock controllers. The functionality is exposed for use
 * in both C++ and Blueprint contexts.
 *
 * @note The struct leverages the Unreal Engine macros and type system, providing seamless
 * integration with Blueprint scripting environments.
 */
USTRUCT(BlueprintType)
struct FDualShockFeatureReport
{
	GENERATED_BODY()
};
