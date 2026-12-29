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

	/** Duration in unpaused, undilated seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Dilation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float Duration = 0.0f;

	/** Higher priority wins, then the smallest scale. Each request keeps its own deadline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Dilation")
	int32 Priority = 0;
};

struct FCombatForgeTimeDilationStack
{
	static constexpr float MinScale = 0.001f;

	int64 Add(const FCombatForgeTimeDilationRequest& Request, double Now)
	{
		Entries.Add({++LastHandle, Now + Request.Duration, FMath::Clamp(Request.TimeScale, MinScale, 1.f), Request.Priority});
		return LastHandle;
	}

	void Remove(int64 Handle)
	{
		Entries.RemoveAllSwap([Handle](const FEntry& Entry) { return Entry.Handle == Handle; }, EAllowShrinking::No);
	}

	void Reset() { Entries.Reset(); }

	bool Resolve(double Now, float& Scale, int32& Priority)
	{
		Entries.RemoveAllSwap([Now](const FEntry& Entry) { return Entry.EndTime <= Now; }, EAllowShrinking::No);
		Scale = 1.f;
		Priority = Entries.IsEmpty() ? 0 : MIN_int32;
		for (const FEntry& Entry : Entries)
		{
			if (Entry.Priority > Priority || (Entry.Priority == Priority && Entry.Scale < Scale))
			{
				Priority = Entry.Priority;
				Scale = Entry.Scale;
			}
		}
		return !Entries.IsEmpty();
	}

private:
	struct FEntry
	{
		int64 Handle;
		double EndTime;
		float Scale;
		int32 Priority;
	};

	TArray<FEntry, TInlineAllocator<4>> Entries;
	int64 LastHandle = 0;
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

	/** Shake duration in unpaused, undilated seconds. */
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

	/** Freeze duration in unpaused, undilated seconds. An active hit stop slowdown resumes afterwards. */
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
