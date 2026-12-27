// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Ability/CombatForgeGrabAbility.h"
#include "Ability/CombatForgeLibrary.h"
#include "ActiveMeleeTraceInfo.h"
#include "CombatForgeGrabThrowAbility.generated.h"

class ACombatForgeCharacter;
class UAnimMontage;
class UMeleeTraceComponent;

/**
 * Plays a grab montage that catches the grab target, holds it on a socket, strikes it, and throws it away.
 *
 * A Melee Trace notify on the grabbing hand, inside GrabSectionName, catches the grab target on contact.
 * GrabSectionName flows into MissSectionName unless a catch redirects it into HoldSectionName.
 * Gameplay Event notifies in the hold drive the rest:
 * - CombatForge.Event.GrabHit applies HoldHitSpec to the held target. Add one notify per strike.
 * - CombatForge.Event.Throw releases the held target and applies ThrowHitSpec.
 *
 * The held target receives CombatForge.Event.Grabbed when caught and CombatForge.Event.Thrown when released,
 * and carries CombatForge.State.Grabbed in between. The target is always released when the ability ends.
 */
UCLASS(Abstract)
class COMBATFORGE_API UCombatForgeGrabThrowAbility : public UCombatForgeGrabAbility
{
	GENERATED_BODY()

public:
	/** Character currently held by this ability. */
	UFUNCTION(BlueprintPure, Category = "CombatForge|Grab")
	ACombatForgeCharacter* GetHeldTarget() const { return HeldTarget; }

protected:
	virtual void OnAbilityStarted(ACombatForgeCharacter* Character,
		const FGameplayEventData* TriggerEventData) override;
	virtual void OnAbilityEnding(ACombatForgeCharacter* Character, bool bWasCancelled) override;

	/** Montage that reaches for, holds, and throws the target. Its grab section needs a Melee Trace notify. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Animation")
	TObjectPtr<UAnimMontage> GrabMontage;

	/** Montage section that reaches for the target. Only melee trace contact during this section catches. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Animation")
	FName GrabSectionName = TEXT("Default");

	/** Montage section played after the grab section once the target is caught. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Animation")
	FName HoldSectionName = TEXT("Hold");

	/** Montage section played after the grab section when nothing is caught. If missing, the ability ends there. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Animation")
	FName MissSectionName = TEXT("End");

	/** Socket on this character's mesh that the caught target's bound point snaps to while held. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	FName GrabSocketName = NAME_None;

	/**
	 * Socket or bone on the caught target's mesh that is pinned to GrabSocketName while held, such as the neck or a
	 * hand. If None, the target's root is pinned. Only the point's location is used; its rotation is ignored, so the
	 * hold rotation orients the target's root. The point is tracked every frame, so the target's own animation keeps
	 * it in place.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	FName TargetBoundName = NAME_None;

	/**
	 * If true, the held target follows the full socket transform and the hold offsets are in socket space.
	 * If false, the held target follows only the socket position; the hold offsets are in this character's actor
	 * space, so the target turns with this character but not with the socket.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	bool bUseSocketRotation = true;

	/**
	 * If true, the held target keeps the transform it had when caught, relative to the hold frame chosen by
	 * bUseSocketRotation, and TargetBoundName and the hold offsets are ignored. If false, the target's bound point
	 * snaps to the hold offsets.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	bool bKeepCaughtTransform = false;

	/**
	 * Location of the target's bound point relative to the hold frame chosen by bUseSocketRotation.
	 * Ignored when bKeepCaughtTransform is true.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	FVector HoldLocationOffset = FVector::ZeroVector;

	/**
	 * Rotation of the target's root relative to the hold frame chosen by bUseSocketRotation.
	 * Ignored when bKeepCaughtTransform is true.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hold")
	FRotator HoldRotationOffset = FRotator::ZeroRotator;

	/** Hit applied to the held target on each CombatForge.Event.GrabHit. It never triggers a hit reaction. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Hit")
	FCombatForgeHitSpec HoldHitSpec;

	/**
	 * Hit applied when the target is thrown. It never triggers a hit reaction; the target reacts to
	 * CombatForge.Event.Thrown instead. Knockback fields launch the target away from this character.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grab Throw")
	FCombatForgeHitSpec ThrowHitSpec;

private:
	UFUNCTION()
	void HandleMeleeTraceHit(UMeleeTraceComponent* ThisComponent, AActor* HitActor, const FVector& HitLocation,
		const FVector& HitNormal, FName HitBoneName, FGameplayTag HitTag, FMeleeTraceInstanceHandle TraceHandle);

	UFUNCTION()
	void HandleGrabHitEvent(FGameplayEventData Payload);

	UFUNCTION()
	void HandleThrowEvent(FGameplayEventData Payload);

	UFUNCTION()
	void HandleMontageFinished();

	UFUNCTION()
	void HandleMontageInterrupted();

	bool CanCatch(const ACombatForgeCharacter& Character, ACombatForgeCharacter& Target) const;
	void Catch(ACombatForgeCharacter& Character, ACombatForgeCharacter& Target);
	void Release(ACombatForgeCharacter& Character);
	void StrikeHeldTarget(const FCombatForgeHitSpec& HitSpec) const;
	void UnbindMeleeTrace();
	FTransform GetHoldFrame(const ACombatForgeCharacter& Character) const;
	void UpdateHeldTargetTransform() const;

	FDelegateHandle BoneTransformsFinalizedHandle;

	/** Transform of the held target's bound point (or root, when keeping the caught transform) in the hold frame. */
	FTransform HeldTargetOffset = FTransform::Identity;

	UPROPERTY(Transient)
	TObjectPtr<UMeleeTraceComponent> BoundMeleeTraceComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ACombatForgeCharacter> HeldTarget = nullptr;
};
