// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatForgeWarpTarget.generated.h"

/** Where the warp point comes from when the ability publishes a target. */
UENUM(BlueprintType)
enum class ECombatForgeWarpTargetSource : uint8
{
	/** Warp toward the character's target, at any distance. Nothing is published when there is none. */
	LockedOnTarget UMETA(DisplayName = "Target Only"),

	/** Warp along the movement input, falling back to the actor's forward vector. Ignores any target. */
	MovementInput UMETA(DisplayName = "Movement Input Only"),

	/**
	 * Warp toward the target if there is one within reach when the window opens, and along the movement input
	 * otherwise. A window that translates treats a target it could not reach within MaxWarpDistance as no target, so
	 * the attack follows the stick instead of committing to a lunge that falls short. Facing is never gated this way.
	 */
	TargetOrMovementInput UMETA(DisplayName = "Target Or Movement Input")
};

/** How often the published point is recalculated while its warping window is open. */
UENUM(BlueprintType)
enum class ECombatForgeWarpUpdateMode : uint8
{
	/** Calculate once when the window opens and leave the point where it is. */
	OnWindowStart,

	/** Recalculate every frame, so the point follows a target that moves or is knocked back. */
	EveryFrame
};

/**
 * One named warp point published by a melee ability.
 *
 * The name must match the Warp Target Name of a motion warping notify in the montage. What the window does with
 * the point (rotation, translation, rates, easing, speed clamp) belongs to the notify; this struct only decides
 * where the point is and how often it moves.
 */
USTRUCT(BlueprintType)
struct COMBATFORGE_API FCombatForgeWarpTargetDef
{
	GENERATED_BODY()

	/**
	 * Warp target name shared with the motion warping notify that consumes this point. Give the rotation window and
	 * the translation window separate names, so each can be placed and timed on its own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp")
	FName WarpTargetName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp")
	ECombatForgeWarpTargetSource TargetSource = ECombatForgeWarpTargetSource::LockedOnTarget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp")
	ECombatForgeWarpUpdateMode UpdateMode = ECombatForgeWarpUpdateMode::EveryFrame;

	/**
	 * Gap left between the two capsules. The point sits at SelfCapsuleRadius + TargetCapsuleRadius + StandoffGap
	 * from the target, measured along the line back toward this character.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (ClampMin = "0.0", EditCondition = "TargetSource != ECombatForgeWarpTargetSource::MovementInput", EditConditionHides))
	float StandoffGap = 20.0f;

	/**
	 * Furthest the warp may carry the character horizontally, measured from where it stood when the window opened.
	 * Vertical travel is never counted, including when bWarpVertically is on. A target beyond this still gets warped
	 * toward, the attack just falls short.
	 *
	 * The cap only limits what the warp adds. It never holds the character back below the displacement authored in
	 * the window, so a cap of 100 against an animation that travels 160 still travels 160. Zero therefore means
	 * "never go further than the animation does", and negative is no cap at all.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (ClampMin = "-1.0", EditCondition = "TargetSource != ECombatForgeWarpTargetSource::MovementInput", EditConditionHides))
	float MaxWarpDistance = 0.0f;

	/**
	 * Furthest the warp may turn the character, measured from the facing it had when the window opened. A target
	 * further round than this is turned toward only up to this angle. 180 is no cap, zero pins the warp to the
	 * facing the character started the window with.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxWarpAngle = 120.0f;

	/**
	 * Distance used for the published point when there is no target to measure against. Clamped up to the length of
	 * the attack's own root motion, so a Facing rotation warp cannot overshoot the point and spin the character.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (ClampMin = "0.0", EditCondition = "TargetSource != ECombatForgeWarpTargetSource::LockedOnTarget", EditConditionHides))
	float NoTargetDistance = 300.0f;

	/**
	 * Fraction of the window after which the point stops being recalculated, leaving the attack committed so it can
	 * be read and dodged. One keeps tracking for the whole window.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "UpdateMode == ECombatForgeWarpUpdateMode::EveryFrame", EditConditionHides))
	float TrackingEndFraction = 1.0f;

	/** Optional bone on the target's mesh to aim at instead of its actor location. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (EditCondition = "TargetSource != ECombatForgeWarpTargetSource::MovementInput", EditConditionHides))
	FName TargetBoneName;

	/**
	 * Publishes the point at the target's foot height instead of this character's own height, for airborne attacks
	 * that have to come back down onto the target. The window's notify then needs bIgnoreZAxis off and
	 * bWarpToFeetLocation on, and the character must be in Flying movement mode for its vertical root motion to apply.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (EditCondition = "TargetSource != ECombatForgeWarpTargetSource::MovementInput", EditConditionHides))
	uint8 bWarpVertically : 1 = false;

	/** Keeps the published point at or ahead of the character, so a target already within standoff, or a clamped
	 * distance, never pulls it backward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion Warp",
		meta = (EditCondition = "TargetSource != ECombatForgeWarpTargetSource::MovementInput", EditConditionHides))
	uint8 bPreventBackwardWarp : 1 = true;
};

/**
 * What an ability remembers about one warping window while it is open.
 *
 * Both clamps are measured against the pose the character had when the window opened. Measuring them against the
 * current pose instead would let them creep: the character moves and turns toward the point, which moves the limit
 * with it, and the warp ends up exceeding the value by the end of the window.
 */
struct FCombatForgeWarpWindowState
{
	/** Character location when the window opened, and the origin the published point is measured from. */
	FVector StartLocation = FVector::ZeroVector;

	/** Character yaw when the window opened. */
	float StartYaw = 0.0f;

	/** Horizontal root motion distance within the window: the floor for MaxWarpDistance, and the reach used when
	 * there is no target to measure against. */
	float RootMotionDistance = 0.0f;

	/**
	 * Target this window committed to, chosen when the window opened. Deciding once is what keeps the window from
	 * re-aiming part way through, which would snap: a warp corrects over the time the window has left, so the later
	 * the point moves, the more violently the character is dragged onto it.
	 */
	TWeakObjectPtr<AActor> LatchedTarget;

	/** Whether the choice between target and movement input has been made for this window. */
	bool bSourceResolved = false;

	/** Whether that choice was a target, which tells a target that died apart from a window that never had one. */
	bool bTargetLatched = false;

	/** Whether the turn this window asks for has been checked for the near 180 degree ambiguity. */
	bool bTurnChecked = false;

	/** Whether MaxWarpAngle held the facing back from what the target asked for. */
	bool bAngleClamped = false;
};
