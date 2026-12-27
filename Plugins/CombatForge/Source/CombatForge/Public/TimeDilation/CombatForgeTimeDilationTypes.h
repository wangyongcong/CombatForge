// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatForgeTimeDilationTypes.generated.h"

/** Actors affected by an attack-authored hit stop. */
UENUM(BlueprintType)
enum class ECombatForgeHitStopScope : uint8
{
	Participants UMETA(DisplayName = "Source and Target"),
	SourceOnly UMETA(DisplayName = "Source Only"),
	TargetOnly UMETA(DisplayName = "Target Only"),
	Global UMETA(DisplayName = "Global")
};

/** The confirmed result required before an attack-authored hit stop is played. */
UENUM(BlueprintType)
enum class ECombatForgeHitStopTrigger : uint8
{
	/** Useful for impacts which intentionally do not change CombatForge attributes. */
	ConfirmedHit UMETA(DisplayName = "Confirmed Hit"),

	/** Requires health, shield, or posture to be reduced by the hit. */
	DamageOrPosture UMETA(DisplayName = "Damage or Posture"),

	/** Requires health itself to be reduced; shield-only hits do not qualify. */
	HealthDamage UMETA(DisplayName = "Health Damage Only")
};

USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeTimeDilationRequest
{
	GENERATED_BODY()

	/** Absolute time scale. A small positive value is used at runtime instead of zero so restoration can always run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Dilation", meta = (ClampMin = "0.001", UIMin = "0.001", UIMax = "1.0"))
	float TimeScale = 1.0f;

	/** Duration in real, undilated seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Dilation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float Duration = 0.0f;

	/** Higher-priority requests replace lower-priority requests already in progress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Dilation")
	int32 Priority = 0;
};

/** Target-mesh shake played for a confirmed authored impact. It never moves the actor or collision capsule. */
USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeVisualShakeRequest
{
	GENERATED_BODY()

	/** Maximum local-space mesh displacement in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Shake", meta = (ClampMin = "0.0", Units = "cm"))
	float Amplitude = 4.0f;

	/** Number of shake oscillations per real-time second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Shake", meta = (ClampMin = "0.0", Units = "Hz"))
	float Frequency = 32.0f;

	/** Shake duration in real, undilated seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Shake", meta = (ClampMin = "0.0", Units = "s"))
	float Duration = 0.12f;

	/** Higher-priority shakes replace lower-priority shakes already in progress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Shake")
	int32 Priority = 20;
};

/** Full stop of both hit participants that keeps a short impact shake readable. */
USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeVisualFreezeRequest
{
	GENERATED_BODY()

	/** Freeze duration in real, undilated seconds. An active hit stop slowdown resumes afterwards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Freeze", meta = (ClampMin = "0.0", Units = "s"))
	float Duration = 0.12f;

	/** Higher-priority freezes replace lower-priority freezes already in progress. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Freeze")
	int32 Priority = 20;
};

/**
 * Mesh shakes and freeze played on both participants of an emphasized impact.
 * The owner is the character whose ability authored the impact; the target is the other participant.
 */
USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeImpactVisuals
{
	GENERATED_BODY()

	/** Shakes only the target's visual mesh; its actor and collision capsule stay in place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals")
	bool bUseTargetShake = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals", meta = (EditCondition = "bUseTargetShake"))
	FCombatForgeVisualShakeRequest TargetShake;

	/** Shakes only the owner's visual mesh; its actor and collision capsule stay in place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals")
	bool bUseOwnerShake = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals", meta = (EditCondition = "bUseOwnerShake"))
	FCombatForgeVisualShakeRequest OwnerShake;

	/** Fully stops the owner and the target so a short impact shake stays readable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals")
	bool bUseFreeze = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact Visuals", meta = (EditCondition = "bUseFreeze"))
	FCombatForgeVisualFreezeRequest Freeze;

	bool IsEnabled() const
	{
		return bUseTargetShake || bUseOwnerShake || bUseFreeze;
	}
};
