// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Common/CombatForgeTypes.h"
#include "Curves/CurveFloat.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "CombatForgeUtility.generated.h"

class AActor;
class UMovementComponent;
struct FHitResult;

UENUM(BlueprintType)
enum class ECombatForgeMoveInterpolationMode : uint8
{
	Teleport,
	Linear,
	Decay,
	Curve
};

namespace CombatForgeUtility
{
	enum class MoveInterpolationResult : uint8
	{
		Running,
		Succeeded,
		Blocked
	};

	struct COMBATFORGE_API FMoveInterpolationParams
	{
		ECombatForgeMoveInterpolationMode Mode = ECombatForgeMoveInterpolationMode::Linear;
		float Duration = 0.25f;
		float DecayRate = 12.0f;
		float AcceptanceDistance = 1.0f;
		TObjectPtr<UCurveFloat> Curve = nullptr;
		bool bPreserveCurrentZ = false;

		bool operator==(const FMoveInterpolationParams& Other) const = default;
	};

	COMBATFORGE_API FVector EvaluateMoveInterpolationAtTime(
		const FMoveInterpolationParams& Params,
		const FVector& StartLocation,
		const FVector& TargetLocation,
		float ElapsedTime);

	COMBATFORGE_API MoveInterpolationResult EvaluateMoveInterpolationAtTime(
		UMovementComponent& MovementComponent,
		const FMoveInterpolationParams& Params,
		const FVector& StartLocation,
		const FVector& TargetLocation,
		float ElapsedTime,
		FHitResult& OutHit);

	inline bool IsFunctionImplementedInBlueprint(const UFunction* Func)
	{
		return Func && ensure(Func->GetOuter())
			&& Func->GetOuter()->IsA(UBlueprintGeneratedClass::StaticClass());
	}

	/**
	 * Classifies an incoming attack relative to the victim's facing.
	 * Uses the attacker's location when SourceActor is supplied, otherwise falls back to the hit normal.
	 */
	COMBATFORGE_API ECombatForgeDirection CalculateHitDirection(
		const AActor& Victim,
		const FVector& HitNormal,
		const AActor* SourceActor = nullptr);

	/**
	 * Classifies an incoming attack into the four cardinal hit-reaction directions.
	 * Uses the same source resolution as CalculateHitDirection, but never returns a diagonal.
	 */
	COMBATFORGE_API ECombatForgeDirection CalculateCardinalHitDirection(
		const AActor& Victim,
		const FVector& HitNormal,
		const AActor* SourceActor = nullptr);

	/**
	 * Classifies a guard impact from its contact point on the victim.
	 * Falls back to the attacker location and then the hit normal when the contact point has no
	 * usable horizontal offset from the victim.
	 */
	COMBATFORGE_API ECombatForgeDirection CalculateGuardHitDirection(
		const AActor& Victim,
		const FVector& HitLocation,
		const FVector& HitNormal,
		const AActor* SourceActor = nullptr);

	inline ECombatForgeDirection ResolveSectorDirection(const float AngleDegrees)
	{
		if (AngleDegrees >= -22.5f && AngleDegrees < 22.5f)
		{
			return ECombatForgeDirection::Front;
		}
		if (AngleDegrees >= 22.5f && AngleDegrees < 67.5f)
		{
			return ECombatForgeDirection::FrontRight;
		}
		if (AngleDegrees >= 67.5f && AngleDegrees < 112.5f)
		{
			return ECombatForgeDirection::Right;
		}
		if (AngleDegrees >= 112.5f && AngleDegrees < 157.5f)
		{
			return ECombatForgeDirection::BackRight;
		}
		if (AngleDegrees >= -67.5f && AngleDegrees < -22.5f)
		{
			return ECombatForgeDirection::FrontLeft;
		}
		if (AngleDegrees >= -112.5f && AngleDegrees < -67.5f)
		{
			return ECombatForgeDirection::Left;
		}
		if (AngleDegrees >= -157.5f && AngleDegrees < -112.5f)
		{
			return ECombatForgeDirection::BackLeft;
		}
		return ECombatForgeDirection::Back;
	}

	inline ECombatForgeDirection ResolveCardinalDirection(const float AngleDegrees)
	{
		if (AngleDegrees >= -45.0f && AngleDegrees < 45.0f)
		{
			return ECombatForgeDirection::Front;
		}
		if (AngleDegrees >= 45.0f && AngleDegrees < 135.0f)
		{
			return ECombatForgeDirection::Right;
		}
		if (AngleDegrees >= -135.0f && AngleDegrees < -45.0f)
		{
			return ECombatForgeDirection::Left;
		}
		return ECombatForgeDirection::Back;
	}
}
